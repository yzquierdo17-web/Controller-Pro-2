#include "profiles/ProfileManager.hpp"
#include "core/Log.hpp"
#include <filesystem>
#include <algorithm>
#include <cctype>
#ifdef _WIN32
#include <windows.h>
#endif
namespace cp {
std::string ProfileManager::lower(std::string s){
    std::transform(s.begin(),s.end(),s.begin(),[](unsigned char c){return (char)std::tolower(c);});
    return s;
}
static std::string baseName(const std::string& p){
    auto i=p.find_last_of("\\/");
    return i==std::string::npos?p:p.substr(i+1);
}
std::string ProfileManager::foregroundProcessName(){
#ifdef _WIN32
    HWND hwnd=GetForegroundWindow(); if(!hwnd)return "";
    DWORD pid=0; GetWindowThreadProcessId(hwnd,&pid); if(!pid)return "";
    HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!h)return "";
    char buf[MAX_PATH]={0}; DWORD sz=MAX_PATH;
    std::string result;
    if(QueryFullProcessImageNameA(h,0,buf,&sz))result=baseName(buf);
    CloseHandle(h);
    return result;
#else
    return "";
#endif
}
std::string ProfileManager::selfProcessName(){
#ifdef _WIN32
    char buf[MAX_PATH]={0};
    GetModuleFileNameA(nullptr,buf,MAX_PATH);
    return baseName(buf);
#else
    return "";
#endif
}
void ProfileManager::load(const std::string& dir,const Config& base){
    namespace fs=std::filesystem;
    map_.clear();
    std::error_code ec;
    if(!fs::is_directory(dir,ec))return;
    for(auto& e:fs::directory_iterator(dir,ec)){
        if(!e.is_regular_file()||lower(e.path().extension().string())!=".ini")continue;
        std::string key=lower(e.path().stem().string());
        if(key.size()<4||key.substr(key.size()-4)!=".exe")key+=".exe";
        map_[key]=Profile{e.path().string(),Config::loadFromFile(e.path().string(),base)};
    }
    logInfo("Profiles: %zu loaded from %s",map_.size(),dir.c_str());
}
const ProfileManager::Profile* ProfileManager::find(const std::string& proc)const{
    if(proc.empty())return nullptr;
    auto it=map_.find(lower(proc));
    return it==map_.end()?nullptr:&it->second;
}
}
