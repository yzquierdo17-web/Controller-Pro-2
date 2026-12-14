#pragma once
#include <cstdio>
#include <cstdarg>
#include <ctime>
#include <mutex>
namespace cp {
enum class LogLevel{Info,Warn,Error};
inline std::mutex& logMutex(){static std::mutex m;return m;}
inline void logImpl(LogLevel lvl,const char* fmt,va_list ap){
    std::lock_guard<std::mutex> lk(logMutex());
    const char* tag=lvl==LogLevel::Info?"INFO":(lvl==LogLevel::Warn?"WARN":"ERR ");
    std::time_t t=std::time(nullptr); std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm,&t);
#else
    localtime_r(&t,&tm);
#endif
    std::fprintf(stderr,"[%02d:%02d:%02d] [%s] ",tm.tm_hour,tm.tm_min,tm.tm_sec,tag);
    std::vfprintf(stderr,fmt,ap); std::fputc('\n',stderr);
}
inline void logInfo(const char* fmt,...){va_list a;va_start(a,fmt);logImpl(LogLevel::Info,fmt,a);va_end(a);}
inline void logWarn(const char* fmt,...){va_list a;va_start(a,fmt);logImpl(LogLevel::Warn,fmt,a);va_end(a);}
inline void logError(const char* fmt,...){va_list a;va_start(a,fmt);logImpl(LogLevel::Error,fmt,a);va_end(a);}
}
