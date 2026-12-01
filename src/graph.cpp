#include"miniflow/graph.h"
#include<string>
#include<utility>
bool Graph::build(const MiniVector<JobSpec>&specs,MiniVector<ParseError>& errors){
    jobs_.clear();
    index_.clear();
    next_.clear();
    indegree_.clear();
    for(std::size_t i=0;i<specs.size();i++){
        const JobSpec& spec=specs[i];
        if(index_.contains(spec.id)){
            errors.push_back(ParseError{spec.line,"duplicate id:"+spec.id});
            continue;
        }
    std::size_t index=jobs_.size();
    Job job;
    job.spec=spec;
    jobs_.push_back(std::move(job));
    index_[spec.id]=index;
    next_.push_back(MiniVector<std::size_t>());
    indegree_.push_back(0);
    }
    for(std::size_t i=0;i<jobs_.size();i++){
        const JobSpec& spec=jobs_[i].spec;
        for(std::size_t k=0;k<spec.deps.size();k++){
            const std::string& dep=spec.deps[k];
            if(!index_.contains(dep)){
                errors.push_back(ParseError{spec.line,"unknown dependency:"+dep});
            continue;
            }
            std::size_t dep_index=index_[dep];
            next_[dep_index].push_back(i);
            indegree_[i]+=1;
        }
    }
    return errors.empty();
}

bool Graph::topo(MiniVector<std::size_t>& order,MiniVector<ParseError>& errors) const{
    order.clear();
    MiniVector<std::size_t> indeg=indegree_;
    MiniVector<std::size_t> ready;
    for(std::size_t i=0;i<indeg.size();i++){
        if(indeg[i]==0){
            ready.push_back(i);
        }
    }
    std::size_t head=0;
    while(head<ready.size()){
        std::size_t u=ready[head];
        head++;
        order.push_back(u);
        const MiniVector<std::size_t>& outs=next_[u];
        for(std::size_t k=0;k<outs.size();k++){
            std::size_t v=outs[k];
            indeg[v]--;
            if(indeg[v]==0){
                ready.push_back(v);
            }
        }
    }
    if(order.size()!=jobs_.size()){
        std::string id;
        std::size_t line=0;
        for(std::size_t i=0;i<indeg.size();i++){
            if(indeg[i]>0){
                id=jobs_[i].spec.id;
                line=jobs_[i].spec.line;
                break;
            }
        }
        errors.push_back(ParseError{line,"cycle detected at:"+id});
        return false;
    }
    return true;
}