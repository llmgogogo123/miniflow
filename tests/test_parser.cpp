#include "miniflow/parser.h"
#include<iostream>
#include<cassert>
int main() {
   ParseResult r = parse_jobs(
    "parse 120 -\n"
    "lex 80 parse\n"
    "link 50 codegen,lex\n"
    "bad 10 a,,b\n"
    "bad 10 a,\n"
    "bad 10 ,a\n"
);
assert(r.jobs[1].deps[0] == "parse");

assert(r.jobs[2].deps[0] == "codegen");
assert(r.jobs[2].deps[1] == "lex");
std::cout<<"jobs="<<r.jobs.size()<<'\n';
for(std::size_t i=0;i<r.jobs.size();i++){
    std::cout<<"["<<i<<"]"<<" id="<<r.jobs[i].id<<" duration_ms="<<r.jobs[i].duration_ms
    <<" deps="<<r.jobs[i].deps.size()<<'\n';
}
for (std::size_t i = 0; i < r.errors.size(); ++i) {
    const ParseError& e = r.errors[i];
    std::cout << "line " << e.line << ": " << e.message << '\n';
}
return r.ok() ? 0:1;
}