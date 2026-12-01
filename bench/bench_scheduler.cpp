#include "miniflow/graph.h"
#include "miniflow/scheduler.h"

#include <chrono>
#include <cstdio>
#include <string>
#include<thread>
using Clock=std::chrono::steady_clock;
static double ms_since(Clock::time_point start){
    auto end=Clock::now();
    return std::chrono::duration<double,std::milli>(end-start).count();
}
int main(){
    const std::size_t N=10000;
    MiniVector<JobSpec> specs;
    specs.reserve(N);
    for(std::size_t i=0;i<N;i++){
          JobSpec spec;
        spec.id = "j" + std::to_string(i);
        spec.duration_ms = 1;
        spec.line = i + 1;
        specs.push_back(std::move(spec));
    }
    Graph graph;
    MiniVector<ParseError> errors;

    if (!graph.build(specs, errors)) {
        std::fprintf(stderr, "graph build failed\n");
        return 1;
    }

    std::printf("%8s %12s %12s\n", "workers", "wall_ms", "makespan_ms");

    for (std::size_t workers : {1, 4, 8}) {
        RunOptions options;
        options.workers = workers;
        options.dry_run = false;

        Scheduler scheduler(graph, options, [](int ms) {
            std::this_thread::sleep_for(std::chrono::milliseconds(ms));
        });

        MiniVector<RunResult> results;
        auto start = Clock::now();

        if (!scheduler.run(results, errors)) {
            std::fprintf(stderr, "run failed\n");
            return 1;
        }

        double wall = ms_since(start);

        long long makespan = 0;
        for (std::size_t i = 0; i < results.size(); ++i) {
            if (results[i].end_ms > makespan) {
                makespan = results[i].end_ms;
            }
        }

        std::printf("%8zu %12.3f %12lld\n",
                    workers, wall, makespan);
    }

    return 0;
}