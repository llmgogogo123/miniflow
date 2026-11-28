#pragma once
#include<cstddef>
#include<string>
#include<cstdint>
#include"miniflow/mini_vector.h"
enum class JobState{
    pending,
    running,
    ok,
    failed,
    skipped,
    timeout,
};
struct JobSpec{
    std::string id;
    int duration_ms=0;
    MiniVector<std::string> deps;
    std::size_t line=0;
};
struct Job{
    JobSpec spec;
    JobState state=JobState::pending;
    std::size_t pending=0;
    int worker=-1;
    std::int64_t start_ms=0;
    std::int64_t end_ms=0;
};
struct ParseError{
    std::size_t line=0;
    std::string message;
};
struct ParseResult{
    MiniVector<JobSpec> jobs;
    MiniVector<ParseError> errors;
    bool ok() const {
        return errors.empty();
    }
};
