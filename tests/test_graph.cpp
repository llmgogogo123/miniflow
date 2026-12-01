#include "miniflow/graph.h"

#include <cassert>
#include <cstdio>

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

    JobSpec codegen = make_job("codegen", 100, 2);
    codegen.deps.push_back("parse");

    JobSpec lex = make_job("lex", 80, 3);
    lex.deps.push_back("parse");

    JobSpec link = make_job("link", 50, 4);
    link.deps.push_back("codegen");
    link.deps.push_back("lex");

    specs.push_back(std::move(parse));
    specs.push_back(std::move(codegen));
    specs.push_back(std::move(lex));
    specs.push_back(std::move(link));

    Graph graph;
    MiniVector<ParseError> errors;

    bool ok = graph.build(specs, errors);

    assert(ok);
    assert(errors.empty());
    assert(graph.size() == 4);

    assert(graph.indegree(0) == 0);
    assert(graph.indegree(1) == 1);
    assert(graph.indegree(2) == 1);
    assert(graph.indegree(3) == 2);

    assert(graph.next(0).size() == 2);
    assert(graph.next(1).size() == 1);
    assert(graph.next(2).size() == 1);
    assert(graph.next(3).size() == 0);

    std::puts("graph OK");
}