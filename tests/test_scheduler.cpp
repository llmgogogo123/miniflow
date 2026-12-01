#include "miniflow/graph.h"
#include "miniflow/scheduler.h"

#include <cassert>
#include <cstdio>
#include <utility>
#include <vector>

static JobSpec make_job(const char* id, int duration, std::size_t line) {
    JobSpec spec;
    spec.id = id;
    spec.duration_ms = duration;
    spec.line = line;
    return spec;
}

int main() {
    MiniVector<JobSpec> specs;

    JobSpec parse = make_job("parse", 120, 1);

    JobSpec lex = make_job("lex", 80, 2);
    lex.deps.push_back("parse");

    JobSpec link = make_job("link", 50, 3);
    link.deps.push_back("lex");

    specs.push_back(std::move(parse));
    specs.push_back(std::move(lex));
    specs.push_back(std::move(link));

    Graph graph;
    MiniVector<ParseError> build_errors;
    assert(graph.build(specs, build_errors));
    assert(build_errors.empty());

    std::vector<int> slept;

    Scheduler::SleepFn fake_sleep = [&](int ms) {
        slept.push_back(ms);
    };

    Scheduler scheduler(graph, RunOptions{}, fake_sleep);

    MiniVector<RunResult> results;
    MiniVector<ParseError> errors;

    assert(scheduler.run(results, errors));
    assert(errors.empty());

    assert(results.size() == 3);
    assert(slept.size() == 3);

    assert(slept[0] == 120);
    assert(slept[1] == 80);
    assert(slept[2] == 50);

    assert(results[0].state == JobState::ok);
    assert(results[1].state == JobState::ok);
    assert(results[2].state == JobState::ok);

    assert(results[0].worker == 0);
    assert(results[1].worker == 0);
    assert(results[2].worker == 0);

    std::puts("scheduler OK");
}