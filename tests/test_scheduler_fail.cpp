#include "miniflow/graph.h"
#include "miniflow/scheduler.h"

#include <cassert>
#include <chrono>
#include <cstdio>
#include <stdexcept>
#include <thread>
#include <utility>

static JobSpec make_job(const char* id, int duration, std::size_t line) {
    JobSpec spec;
    spec.id = id;
    spec.duration_ms = duration;
    spec.line = line;
    return spec;
}

int main() {
    MiniVector<JobSpec> specs;

    JobSpec a = make_job("a", 999, 1);

    JobSpec b = make_job("b", 10, 2);
    b.deps.push_back("a");

    JobSpec c = make_job("c", 10, 3);
    c.deps.push_back("b");

    JobSpec d = make_job("d", 10, 4);

    specs.push_back(std::move(a));
    specs.push_back(std::move(b));
    specs.push_back(std::move(c));
    specs.push_back(std::move(d));

    Graph graph;
    MiniVector<ParseError> build_errors;
    assert(graph.build(specs, build_errors));
    assert(build_errors.empty());

    Scheduler::SleepFn flaky = [](int ms) {
        if (ms == 999) {
            throw std::runtime_error("boom");
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(ms));
    };

    RunOptions options;
    options.workers = 2;

    Scheduler scheduler(graph, options, flaky);

    MiniVector<RunResult> results;
    MiniVector<ParseError> errors;

    assert(scheduler.run(results, errors));
    assert(errors.empty());
    assert(results.size() == 4);

    assert(results[0].state == JobState::failed);
    assert(results[1].state == JobState::skipped);
    assert(results[2].state == JobState::skipped);
    assert(results[3].state == JobState::ok);

    std::puts("failure scheduler OK");
}