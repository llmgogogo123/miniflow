#include"miniflow/parser.h"
#include<iostream>
#include<string_view>
#include<cctype>
#include<limits>
#include<cstddef>
#include<utility>

std::string_view trim(std::string_view raw){
    while(!raw.empty()&&std::isspace(static_cast<unsigned char>(raw.front()))){
        raw.remove_prefix(1);
    }
    while(!raw.empty()&&std::isspace(static_cast<unsigned char>(raw.back()))){
        raw.remove_suffix(1);
    }
  return raw;
}

MiniVector<std::string_view> split_ws(std::string_view line){
    std::size_t i=0;
        MiniVector<std::string_view> fields;
    while(i<line.size()){
    while(i<line.size()&&std::isspace(static_cast<unsigned char>(line[i]))){
        i++;
    }
    if(i>=line.size()){
        break;
    }
    std::size_t start=i;
    while(i<line.size()&&!std::isspace(static_cast<unsigned char> (line[i]))){
        i++;
    }

    fields.push_back(line.substr(start,i-start));
}
    return fields;
}

bool parse_int(std::string_view s,int& out){
    if(s.empty()){
        return false;
    }
    std::size_t i=0;
    bool negative=false;
    if(s[i]=='-'){
        negative= true;
        i++;
    }
    if(i==s.size()){
        return false;
    }
    constexpr long long KIntMax=static_cast<long long>(std::numeric_limits<int>::max());
    constexpr long long KIntMin=KIntMax+1;
    const long long limit=negative ? KIntMin:KIntMax;
    long long value=0;
    for( ;i<s.size();i++){
        char c=s[i];
        int digit=c-'0';
        if(digit<0||digit>9){
            return false;
        }
        if(value>(limit-digit)/10){
            return false;
        }
        else{
            value=value*10+digit;
        }
       
    }
     if(negative){
            value=-value;
        }
         out=static_cast<int>(value);
    return true;
}

void handle_line(std::string_view raw,std::size_t line_no,ParseResult& result){
    std::string_view line=trim(raw);
    if(line.empty()){
        return;
    }
    if(line.front()=='#'){
        return;
    }
    MiniVector<std::string_view> fields=split_ws(line);
   if(fields.size()!=3){
    result.errors.push_back(ParseError{line_no,"expected 3 fields"});
    return;
   }
   int duration=0;
   if(!parse_int(fields[1],duration)){
    result.errors.push_back(ParseError{line_no,"invalid duration"});
    return;
   }
   if(duration<0){
    result.errors.push_back(ParseError{line_no,"duration must be >= 0"});
    return ;
   }
   JobSpec spec;
   spec.id=std::string( fields[0]);
   spec.duration_ms=duration;
    if(fields[2]!="-"){
    std::size_t start=0;
    std::string_view s=fields[2];
    for(std::size_t i=0;i<=s.size();i++){
        if(i==s.size()||s[i]==','){
            std::string_view token=trim(s.substr(start,i-start));
        
        if(token.empty()){
            result.errors.push_back(ParseError{line_no,"empty dependency"});
            return;
        }
    
        spec.deps.push_back(std::string(token));
        start=i+1;
    }
}
}
 result.jobs.push_back(std::move(spec));
}

ParseResult parse_jobs(std::string_view text){
   std::size_t pos=0;
   std::size_t line_no=0;
    ParseResult result;
    while(pos<text.size()){
        line_no++;
        std::size_t start=pos;
        while(pos<text.size()&&text[pos]!='\n'){
            pos++;
        }
        std::string_view line=text.substr(start,pos-start);
        if(!line.empty()&&line.back()=='\r'){
            line.remove_suffix(1);
        }
        handle_line(line,line_no,result);
        if(pos<text.size()){
            pos++;
        }
    
   
    }
    return result;
}
