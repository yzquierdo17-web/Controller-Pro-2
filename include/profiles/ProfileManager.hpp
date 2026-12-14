#pragma once
#include "core/Config.hpp"
#include <string>
#include <unordered_map>
namespace cp {
// profiles/<game>.ini applies while <game>.exe is the foreground window.
// Each profile only needs the keys it changes; the rest come from config/default.ini.
class ProfileManager {
public:
    struct Profile { std::string path; Config cfg; };
    void load(const std::string& dir,const Config& base);
    const Profile* find(const std::string& process_name)const;
    std::size_t size()const{return map_.size();}
    static std::string foregroundProcessName();
    static std::string selfProcessName();
    static std::string lower(std::string s);
private:
    std::unordered_map<std::string,Profile> map_;  // key: lowercase "game.exe"
};
}
