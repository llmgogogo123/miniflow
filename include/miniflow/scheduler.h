#include<cstddef>
#include"graph.h"
#include<functional>
#include"job.h"

struct RunResult
{
    std::size_t job_index=0;
    JobState state =JobState::pending;
    std::size_t worker=0;
    long long start_ms=0;
    long long end_ms=0;
};

struct RunOptions{
    std::size_t workers=1;
    bool dry_run=false;
    bool priority=false;
    long long timeout_ms=0;
};

class Scheduler{
    public:
    using SleepFn=std::function<void(int)>;
    Scheduler(const Graph& graph,RunOptions options,SleepFn sleep_fn);
    bool run(MiniVector<RunResult>& results,MiniVector<ParseError>& errors) const;
    private:
    const Graph& graph_;
    RunOptions options_;
    SleepFn sleep_fn_;
};
