#pragma once
#include"miniflow/job.h"
#include"miniflow/mini_unordered_map.h"
class Graph{
    private:
    MiniVector<Job> jobs_;
    MiniUnorderedMap<std::string,std::size_t> index_;
    MiniVector<MiniVector<std::size_t>> next_;
    MiniVector<std::size_t> indegree_;
    public:
    bool build(const MiniVector<JobSpec>& specs,MiniVector<ParseError>& errors);
    std::size_t size() const {
        return jobs_.size();
    }
    const Job& job(std::size_t i) const{
        return jobs_[i];
    }
    const MiniVector<std::size_t>& next(std::size_t i) const{
        return next_[i];
    }
    std::size_t indegree(std::size_t i) const{
        return indegree_[i];
    }
    bool topo(MiniVector<std::size_t>& order,MiniVector<ParseError>& erroes) const;
};