#include "miniflow/graph.h"
#include "miniflow/scheduler.h"

#include <cassert>
#include <cstdio>
#include <utility>

static JobSpec make_job(const char* id, int ms, std::size_t line) {
    JobSpec spec;
    spec.id = id;
    spec.duration_ms = ms;
    spec.line = line;
    return spec;
}

int main() {
    MiniVector<JobSpec> specs;
    specs.push_back(make_job("a", 30, 1));
    specs.push_back(make_job("b", 10, 2));
    specs.push_back(make_job("c", 20, 3));

    Graph graph;
    MiniVector<ParseError> build_errors;
    assert(graph.build(specs, build_errors));
    assert(build_errors.empty());

    auto run_once = [&](bool priority) {
        MiniVector<int> order;

        Scheduler::SleepFn fake = [&](int ms) {
            order.push_back(ms);
        };

        RunOptions options;
        options.workers = 1;
        options.priority = priority;

        Scheduler scheduler(graph, options, fake);

        MiniVector<RunResult> results;
        MiniVector<ParseError> errors;

        assert(scheduler.run(results, errors));
        assert(errors.empty());
        assert(results.size() == 3);

        for (std::size_t i = 0; i < results.size(); ++i) {
            assert(results[i].state == JobState::ok);
        }

        return order;
    };

    MiniVector<int> fifo = run_once(false);
    assert(fifo.size() == 3);
    assert(fifo[0] == 30);
    assert(fifo[1] == 10);
    assert(fifo[2] == 20);

    MiniVector<int> shortest = run_once(true);
    assert(shortest.size() == 3);
    assert(shortest[0] == 10);
    assert(shortest[1] == 20);
    assert(shortest[2] == 30);

    std::puts("priority scheduler OK");
}