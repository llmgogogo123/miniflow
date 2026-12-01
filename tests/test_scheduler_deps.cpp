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

    JobSpec parse = make_job("parse", 30, 1);

    JobSpec lex = make_job("lex", 20, 2);
    lex.deps.push_back("parse");

    JobSpec codegen = make_job("codegen", 20, 3);
    codegen.deps.push_back("parse");

    JobSpec link = make_job("link", 10, 4);
    link.deps.push_back("lex");
    link.deps.push_back("codegen");

    JobSpec test = make_job("test", 10, 5);
    test.deps.push_back("link");

    specs.push_back(std::move(parse));
    specs.push_back(std::move(lex));
    specs.push_back(std::move(codegen));
    specs.push_back(std::move(link));
    specs.push_back(std::move(test));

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
    assert(results.size() == 5);

    // 结果按 job_index 排序，和 specs 顺序一致
    const RunResult& r_parse   = results[0];
    const RunResult& r_lex     = results[1];
    const RunResult& r_codegen = results[2];
    const RunResult& r_link    = results[3];
    const RunResult& r_test    = results[4];

    assert(r_parse.state == JobState::ok);
    assert(r_lex.state == JobState::ok);
    assert(r_codegen.state == JobState::ok);
    assert(r_link.state == JobState::ok);
    assert(r_test.state == JobState::ok);

    assert(r_lex.start_ms >= r_parse.end_ms);
    assert(r_codegen.start_ms >= r_parse.end_ms);

    assert(r_link.start_ms >= r_lex.end_ms);
    assert(r_link.start_ms >= r_codegen.end_ms);

    assert(r_test.start_ms >= r_link.end_ms);

    std::puts("dependency scheduler OK");
}