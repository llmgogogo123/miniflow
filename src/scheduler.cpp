#include"miniflow/scheduler.h"
#include<chrono>
#include<utility>
#include<algorithm>
#include<condition_variable>
#include<cstddef>
#include<mutex>
#include<thread>
#include<vector>
#include<queue>

#include<deque>
namespace{
    using Clock=std::chrono::steady_clock;
    long long elapsed_ms(Clock::time_point start){
        return std::chrono::duration_cast<std::chrono::milliseconds>(
            Clock::now()-start
        ).count();
    }
    struct ReadyEntry{
        std::size_t index;
        std::size_t seq;
    };
    struct ReadyCompare{
        const Graph& graph;
        bool priority;
        bool operator()(const ReadyEntry&a,const ReadyEntry& b) const{
            if(priority){
                const int da=graph.job(a.index).spec.duration_ms;
                const int db=graph.job(b.index).spec.duration_ms;

                if(da!=db){
                    return da>db;
                }
            }
            return a.seq>b.seq;
        }
    };
}

    Scheduler::Scheduler(const Graph& graph,RunOptions options,SleepFn sleep_fn)
: graph_(graph),options_(options),sleep_fn_(std::move(sleep_fn)){}
    
    bool Scheduler::run(MiniVector<RunResult>& results,
    MiniVector<ParseError>& errors) const {
        results.clear();
        
         MiniVector<std::size_t> order;

        if(!graph_.topo(order,errors)){
            return false;
        }

        const std::size_t n=graph_.size();
        if(n==0){
            return true;
        }

        std::size_t worker_count=options_.workers;
        if(worker_count==0){
            worker_count=1;
        }
        if(worker_count>n){
            worker_count=n;
        }

        std::mutex mutex;
        std::condition_variable cv;

        std::priority_queue<
        ReadyEntry,
        std::vector<ReadyEntry>,
        ReadyCompare> ready(ReadyCompare{graph_,options_.priority});
        std::size_t next_seq=0;
        std::vector<int> pending(n,0);
        std::vector<JobState> state(n,JobState::pending);
        std::vector<RunResult> completed;
        completed.reserve(n);

        for(std::size_t i=0;i<n;i++){
            pending[i]=static_cast<int>(graph_.indegree(i));
        

        if(pending[i]==0){
            ready.push(ReadyEntry{i,next_seq++});
        }
        }
    

        const Clock::time_point start_time=Clock::now();

        bool all_done=false;
        std::size_t completed_count=0;

        std::function<void(std::size_t,std::size_t,long long)> skip_descendants;
        skip_descendants=[&](std::size_t failed_index,std::size_t worker_id,long long skip_ms){
            const MiniVector<std::size_t>& next=graph_.next(failed_index);
            for(std::size_t k=0;k<next.size();k++){
                const std::size_t next_index=next[k];
                if(state[next_index]!=JobState::pending){
                    continue;
                }
                state[next_index]=JobState::skipped;
                completed.push_back(RunResult{
                    next_index,
                    JobState::skipped,
                    worker_id,
                    skip_ms,
                    skip_ms
                });
                completed_count++;
                skip_descendants(next_index,worker_id,skip_ms);
            }
        };

        auto time_out=[&](long long now_ms){
            return options_.timeout_ms>0&&now_ms>=options_.timeout_ms;
        };

        auto worker=[&](std::size_t worker_id){
            while(1){
                
                std::size_t index=0;
                {
                    std::unique_lock<std::mutex> lock(mutex);
                    cv.wait(lock,[&]{
                        return all_done||!ready.empty();
                    });
                    if(all_done){
                        return;
                    }
                   const ReadyEntry entry=ready.top();
                   ready.pop();
                   index=entry.index;
                    state[index]=JobState::running;
                }
                 const JobSpec& spec=graph_.job(index).spec;
                 const long long start_ms=elapsed_ms(start_time);

                 {
                    std::lock_guard<std::mutex> lock(mutex);

                    if(time_out(start_ms)){
                        state[index]=JobState::timeout;
                        completed.push_back(RunResult{
                            index,
                            JobState::timeout,
                            worker_id,
                            start_ms,
                            start_ms
                        });
                        completed_count++;
                        skip_descendants(index,worker_id,start_ms);

                        if(completed_count==n){
                            all_done=true;
                            cv.notify_all();
                        }
                        continue;
                    }
                 }

                 bool failed=false;

                 try{
                 if(!options_.dry_run){
                    sleep_fn_(spec.duration_ms);
                 }
                }catch(...){
                    failed=true;
                }
                 const long long end_ms = elapsed_ms(start_time);

                 {
                     std::lock_guard<std::mutex> lock(mutex);

                     if (time_out(end_ms)) {
                         state[index] = JobState::timeout;

                         completed.push_back(RunResult{
                             index,
                             JobState::timeout,
                             worker_id,
                             start_ms,
                             end_ms
                         });

                         ++completed_count;
                         skip_descendants(index, worker_id, end_ms);
                     } else if (failed) {
                         state[index] = JobState::failed;

                         completed.push_back(RunResult{
                             index,
                             JobState::failed,
                             worker_id,
                             start_ms,
                             end_ms
                         });

                         ++completed_count;
                         skip_descendants(index, worker_id, end_ms);
                     } else {
                         state[index] = JobState::ok;

                         completed.push_back(RunResult{
                             index,
                             JobState::ok,
                             worker_id,
                             start_ms,
                             end_ms
                         });

                         ++completed_count;

                         const MiniVector<std::size_t>& next =
                             graph_.next(index);

                         for (std::size_t k = 0; k < next.size(); ++k) {
                             const std::size_t next_index = next[k];

                             if (state[next_index] != JobState::pending) {
                                 continue;
                             }

                             --pending[next_index];

                             if (pending[next_index] == 0) {
                                 ready.push(ReadyEntry{next_index,next_seq});
                                 cv.notify_one();
                             }
                         }
                     }

                     if (completed_count == n) {
                         all_done = true;
                         cv.notify_all();
                     }
                 }
            }
        };

        std::vector<std::thread> threads;
        threads.reserve(worker_count);

        for(std::size_t i=0;i<worker_count;i++){
            threads.emplace_back(worker,i);
        }

        {
            std::unique_lock<std::mutex> lock(mutex);
            cv.wait(lock,[&]{
                return all_done;
            });
        }
        
        for(std::thread& t : threads){
            t.join();
        }

        std::sort(completed.begin(),completed.end(),
    [](const RunResult& a,const RunResult& b){
        return a.job_index<b.job_index;
    });

        for(RunResult& r : completed){
            results.push_back(std::move(r));
        }
        return true;
    }
   

