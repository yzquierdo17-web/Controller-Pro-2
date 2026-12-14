#include "core/Config.hpp"
#include "core/Log.hpp"
#include "core/Types.hpp"
#include <fstream>
#include <algorithm>
namespace cp {
static std::string trim(const std::string& s){
    auto a=s.find_first_not_of(" \t\r\n");
    auto b=s.find_last_not_of(" \t\r\n");
    return a==std::string::npos?"":s.substr(a,b-a+1);
}
static bool parseBool(const std::string& v){
    return v=="1"||v=="true"||v=="on"||v=="yes";
}
Config Config::loadFromFile(const std::string& path,const Config& base,bool* found){
    Config c=base;
    std::ifstream f(path);
    if(found)*found=static_cast<bool>(f);
    if(!f)return c;
    std::string line; int lineno=0;
    while(std::getline(f,line)){
        ++lineno;
        if(auto h=line.find_first_of("#;");h!=std::string::npos)line.erase(h);
        auto eq=line.find('='); if(eq==std::string::npos)continue;
        std::string k=trim(line.substr(0,eq)), v=trim(line.substr(eq+1));
        if(k.empty()||v.empty())continue;
        try{
            if(k=="left_deadzone")c.left_deadzone=std::stof(v);
            else if(k=="right_deadzone"||k=="input_deadzone")c.right_deadzone=std::stof(v);
            else if(k=="response_curve")c.response_curve=std::stof(v);
            else if(k=="anti_deadzone")c.anti_deadzone=std::stof(v);
            else if(k=="smoothing"||k=="output_smoothing")c.smoothing=std::stof(v);
            else if(k=="output_scale")c.output_scale=std::stof(v);
            else if(k=="gyro_enabled")c.gyro_enabled=parseBool(v);
            else if(k=="gyro_while_l2")c.gyro_while_l2=parseBool(v);
            else if(k=="gyro_sensitivity")c.gyro_sensitivity=std::stof(v);
            else if(k=="gyro_invert_x")c.gyro_invert_x=parseBool(v);
            else if(k=="gyro_invert_y")c.gyro_invert_y=parseBool(v);
            else if(k=="lightbar_r")c.lightbar_r=std::stoi(v);
            else if(k=="lightbar_g")c.lightbar_g=std::stoi(v);
            else if(k=="lightbar_b")c.lightbar_b=std::stoi(v);
            else if(k=="trigger_resistance")c.trigger_resistance=std::stoi(v);
            else if(k=="forward_rumble")c.forward_rumble=parseBool(v);
            else if(k=="poll_hz")c.poll_hz=std::stoi(v);
            else logWarn("%s:%d unknown key '%s'",path.c_str(),lineno,k.c_str());
        }catch(...){
            logWarn("%s:%d bad value for '%s'",path.c_str(),lineno,k.c_str());
        }
    }
    c.sanitize();
    return c;
}
Config Config::loadFromFile(const std::string& path){return loadFromFile(path,Config{});}
void Config::sanitize(){
    left_deadzone=clampf(left_deadzone,0.f,0.5f);
    right_deadzone=clampf(right_deadzone,0.f,0.5f);
    response_curve=clampf(response_curve,0.2f,4.f);
    anti_deadzone=clampf(anti_deadzone,0.f,0.5f);
    smoothing=clampf(smoothing,0.f,0.95f);
    output_scale=clampf(output_scale,0.1f,2.f);
    gyro_sensitivity=clampf(gyro_sensitivity,0.f,10.f);
    lightbar_r=std::clamp(lightbar_r,0,255);
    lightbar_g=std::clamp(lightbar_g,0,255);
    lightbar_b=std::clamp(lightbar_b,0,255);
    trigger_resistance=std::clamp(trigger_resistance,0,255);
    poll_hz=std::clamp(poll_hz,60,1000);
}
bool Config::saveToFile(const std::string& path) const{
    std::ofstream f(path);
    if(!f){logWarn("Cannot write %s",path.c_str());return false;}
    auto b=[](bool v){return v?"true":"false";};
    f<<"# Controller Pro settings (saved from the overlay)\n"
     <<"left_deadzone="<<left_deadzone<<"\n"
     <<"right_deadzone="<<right_deadzone<<"\n"
     <<"response_curve="<<response_curve<<"\n"
     <<"anti_deadzone="<<anti_deadzone<<"\n"
     <<"smoothing="<<smoothing<<"\n"
     <<"output_scale="<<output_scale<<"\n"
     <<"gyro_enabled="<<b(gyro_enabled)<<"\n"
     <<"gyro_while_l2="<<b(gyro_while_l2)<<"\n"
     <<"gyro_sensitivity="<<gyro_sensitivity<<"\n"
     <<"gyro_invert_x="<<b(gyro_invert_x)<<"\n"
     <<"gyro_invert_y="<<b(gyro_invert_y)<<"\n"
     <<"lightbar_r="<<lightbar_r<<"\n"
     <<"lightbar_g="<<lightbar_g<<"\n"
     <<"lightbar_b="<<lightbar_b<<"\n"
     <<"trigger_resistance="<<trigger_resistance<<"\n"
     <<"forward_rumble="<<b(forward_rumble)<<"\n"
     <<"poll_hz="<<poll_hz<<"\n";
    logInfo("Saved settings to %s",path.c_str());
    return true;
}
}
