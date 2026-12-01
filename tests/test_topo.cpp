#include "miniflow/graph.h"

#include <cassert>
#include <cstdio>
#include <string>

static JobSpec make_job(const char* id, int duration, std::size_t line) {
    JobSpec spec;
    spec.id = id;
    spec.duration_ms = duration;
    spec.line = line;
    return spec;
}

static std::size_t position(const MiniVector<std::size_t>& order,
                            const Graph& graph,
                            const std::string& id) {
    for (std::size_t i = 0; i < order.size(); ++i) {
        if (graph.job(order[i]).spec.id == id) {
            return i;
        }
    }
    return order.size();
}

int main() {
    // 正常 DAG：parse -> lex -> link
    {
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
        MiniVector<ParseError> errors;

        assert(graph.build(specs, errors));
        assert(errors.empty());

        MiniVector<std::size_t> order;
        assert(graph.topo(order, errors));
        assert(order.size() == 3);

        std::size_t p = position(order, graph, "parse");
        std::size_t l = position(order, graph, "lex");
        std::size_t k = position(order, graph, "link");

        assert(p < l);
        assert(l < k);
    }

    // 环：a -> b -> a
    {
        MiniVector<JobSpec> specs;

        JobSpec a = make_job("a", 10, 1);
        a.deps.push_back("b");

        JobSpec b = make_job("b", 10, 2);
        b.deps.push_back("a");

        specs.push_back(std::move(a));
        specs.push_back(std::move(b));

        Graph graph;
        MiniVector<ParseError> errors;

        assert(graph.build(specs, errors));
        assert(errors.empty());

        MiniVector<std::size_t> order;
        assert(!graph.topo(order, errors));
        assert(!errors.empty());
    }

    std::puts("topo OK");
}