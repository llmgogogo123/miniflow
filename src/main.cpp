#include"miniflow/graph.h"
#include"miniflow/parser.h"
#include"miniflow/scheduler.h"

#include <cstdio>
#include<fstream>
#include<iterator>
#include<string>
#include<chrono>
#include<thread>

static bool read_file(const std::string& path,std::string& out){
    std::ifstream in(path,std::ios::binary);
        if(!in){
            return false;
        }
    out.assign(std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>());
    return true;
}

static void print_errors(const MiniVector<ParseError>& errors){
    for(std::size_t i=0;i<errors.size();i++){
        std::fprintf(stderr,"line %zu:%s\n",errors[i].line,errors[i].message.c_str());
    }
}

static void usage(){
     std::fprintf(stderr,
        "usage:\n"
        "  miniflow check <file>\n"
        "  miniflow run <file> [--workers N] [--dry-run] [--priority] [--timeout MS]\n");
}

static int cmd_check(const std::string& path){
    std::string text;
    if(!read_file(path,text)){
        std::fprintf(stderr,"error : connot open %s\n",path.c_str());
        return 1;
    }
  
ParseResult parsed=parse_jobs(text);
    if(!parsed.ok()){
        print_errors(parsed.errors);
        return 1;
    }

    Graph graph;
    MiniVector<ParseError> errors;
    if(!graph.build(parsed.jobs,errors)){
        print_errors(errors);
        return 1;
    }

    MiniVector<std::size_t> order;
    if(!graph.topo(order,errors)){
        print_errors(errors);
        return 1;
    }

    std::size_t edges=0;
    for(std::size_t i=0;i<graph.size();i++){
        edges+=graph.next(i).size();
    }
    std::printf("jobs=%zu edges=%zu\n",graph.size(),edges);

    std::printf("topo:");
    for(std::size_t i=0;i<order.size();i++){
        std::printf(" %s",graph.job(order[i]).spec.id.c_str());
    }
    std::printf("\n");
    return 0;
}

static const char* state_name(JobState state) {
    switch (state) {
        case JobState::pending:  return "pending";
        case JobState::running:  return "running";
        case JobState::ok:       return "ok";
        case JobState::failed:   return "failed";
        case JobState::skipped:  return "skipped";
        case JobState::timeout:  return "timeout";
    }
    return "unknown";
}

static int cmd_run(const std::string& path,std::size_t workers,
    bool dry_run,bool priority,bool json,long long timeout_ms){
    std::string text;
    if(!read_file(path,text)){
        std::fprintf(stderr,"error : connot open %s\n",path.c_str());
        return 1;
    }

ParseResult parsed=parse_jobs(text);
if(!parsed.ok()){
    print_errors(parsed.errors);
    return 1;
}

Graph graph;
MiniVector<ParseError> errors;
if(!graph.build(parsed.jobs,errors)){
    print_errors(errors);
    return 1;
}

RunOptions options;
options.workers=workers;
options.dry_run=dry_run;
options.priority=priority;
options.timeout_ms=timeout_ms;

Scheduler::SleepFn real_sleep=[](int ms){
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
};
Scheduler scheduler(graph,options,real_sleep);
MiniVector<RunResult> results;
if(!scheduler.run(results,errors)){
    print_errors(errors);
    return 1;
}

int failed=0;
long long makespan=0;

if(json){
    std::printf("{\"jobs\":[");
}
for(std::size_t i=0;i<results.size();i++){
    const RunResult& r=results[i];
    if(json){
          if (i > 0) std::printf(",");
        std::printf(
            "{\"id\":\"%s\",\"worker\":%zu,"
            "\"start_ms\":%lld,\"end_ms\":%lld,\"state\":\"%s\"}",
            graph.job(r.job_index).spec.id.c_str(),
            r.worker,
            static_cast<long long>(r.start_ms),
            static_cast<long long>(r.end_ms),
            state_name(r.state));
    }else{
    std::printf("%-8s worker=%zu start=%lld end=%lld %s\n",
    graph.job(r.job_index).spec.id.c_str(),
r.worker,
static_cast<long long>(r.start_ms),
static_cast<long long>(r.end_ms),
state_name(r.state));
    }

if(r.state==JobState::failed||
r.state==JobState::skipped||
r.state==JobState::timeout){
    failed++;
}
if(r.end_ms>makespan){
    makespan=r.end_ms;
}
}
if(json){
    std::printf("],\"makespan_ms\":%lld}\n",makespan);
}else{
std::printf("makespan=%lld ms\n",makespan);
}
return failed==0 ? 0:2;
}

int main(int argc,char** argv) {
    if(argc<3){
        usage();
        return 1;
    }
    const std::string cmd=argv[1];
    const std::string path=argv[2];
    std::size_t workers=1;
    long long timeout_ms=0;
    bool dry_run=false;
    bool priority=false;
    bool json=false;
    for(int i=3;i<argc;i++){
        const std::string arg=argv[i];
        if(arg=="--workers"&&i+1<argc){
            workers=static_cast<std::size_t>(std::stoul(argv[++i]));
            if(workers==0) workers=1;
        }else if(arg=="--dry-run"){
            dry_run=true;
        }else if(arg=="--priority"){
            priority=true;
        }else if(arg=="--json"){
            json=true;
        }else if(arg=="--timeout"&&i+1<argc){
            timeout_ms=std::stoll(argv[++i]);
            if(timeout_ms<0) timeout_ms=0;
        }
        else{
            std::fprintf(stderr,"error: unknown option: %s\n",arg.c_str());
            usage();
            return 1;
        }
    }
    if(cmd=="check"){
        return cmd_check(path);
    }
    if(cmd=="run"){
        return cmd_run(path,workers,dry_run,priority,json,timeout_ms);
    }
    std::fprintf(stderr,"error: unknown command: %s\n",cmd.c_str());
    usage();
    return 1;
}
