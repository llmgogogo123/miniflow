#include "miniflow/graph.h"
#include "miniflow/scheduler.h"

#include <cassert>
#include <chrono>
#include <cstdio>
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

    for (int i = 0; i < 8; ++i) {
        char id[16];
        std::snprintf(id, sizeof(id), "job%d", i);
        specs.push_back(make_job(id, 5, static_cast<std::size_t>(i + 1)));
    }

    Graph graph;
    MiniVector<ParseError> build_errors;
    assert(graph.build(specs, build_errors));
    assert(build_errors.empty());

    Scheduler::SleepFn real_sleep = [](int ms) {
        std::this_thread::sleep_for(std::chrono::milliseconds(ms));
    };

    RunOptions options;
    options.workers = 4;

    Scheduler scheduler(graph, options, real_sleep);

    MiniVector<RunResult> results;
    MiniVector<ParseError> errors;

    assert(scheduler.run(results, errors));
    assert(errors.empty());
    assert(results.size() == 8);

    for (std::size_t i = 0; i < results.size(); ++i) {
        assert(results[i].job_index == i);
        assert(results[i].state == JobState::ok);
        assert(results[i].worker < 4);
        assert(results[i].end_ms >= results[i].start_ms);
    }

    std::puts("parallel scheduler OK");
}