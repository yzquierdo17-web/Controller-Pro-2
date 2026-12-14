#include "engine/Calibration.hpp"
#include "core/Log.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <cmath>
#include <algorithm>
namespace cp {
enum { LX, LY, RX, RY, GX, GY, GZ, N_CH };
void Calibration::start(float duration){
    duration_=duration; elapsed_=0.f;
    active_=true; finished_=false;
    std::fill(std::begin(sum),std::end(sum),0.0);
    std::fill(std::begin(sq),std::end(sq),0.0);
    samples_=0; rejected_=0;
    logInfo("Calibration started (%.1fs): put the controller down and let go of the sticks",duration_);
}
void Calibration::feed(const ControllerState& raw){
    if(!active_)return;
    if(std::fabs(raw.left.x)>kStickReject||std::fabs(raw.left.y)>kStickReject||
       std::fabs(raw.right.x)>kStickReject||std::fabs(raw.right.y)>kStickReject){++rejected_;return;}
    const double v[N_CH]={raw.left.x,raw.left.y,raw.right.x,raw.right.y,raw.gyro_x,raw.gyro_y,raw.gyro_z};
    for(int i=0;i<N_CH;++i){sum[i]+=v[i];sq[i]+=v[i]*v[i];}
    ++samples_;
}
void Calibration::tick(float dt){
    if(!active_)return;
    elapsed_+=dt;
    if(elapsed_<duration_)return;
    active_=false; finished_=true;
    if(samples_<kMinSamples){
        logWarn("Calibration failed: only %d still samples (%d rejected). Let go of the sticks and try again.",samples_,rejected_);
        return; // keep any previous result
    }
    double mean[N_CH],sd[N_CH];
    for(int i=0;i<N_CH;++i){
        mean[i]=sum[i]/samples_;
        double var=sq[i]/samples_-mean[i]*mean[i];
        sd[i]=std::sqrt(std::max(0.0,var));
    }
    Result r;
    r.left_center_x=(float)mean[LX];  r.left_center_y=(float)mean[LY];
    r.right_center_x=(float)mean[RX]; r.right_center_y=(float)mean[RY];
    r.gyro_bias_x=(float)mean[GX]; r.gyro_bias_y=(float)mean[GY]; r.gyro_bias_z=(float)mean[GZ];
    r.left_noise=(float)std::max(sd[LX],sd[LY]);
    r.right_noise=(float)std::max(sd[RX],sd[RY]);
    // 4 sigma of noise plus a small margin, within sane bounds
    r.recommended_left_deadzone=std::clamp(r.left_noise*4.f+0.02f,0.02f,0.25f);
    r.recommended_right_deadzone=std::clamp(r.right_noise*4.f+0.02f,0.02f,0.25f);
    result_=r; have_result_=true;
    logInfo("Calibration done (%d samples): right center (%.3f, %.3f), suggested deadzones L %.3f / R %.3f",
        samples_,r.right_center_x,r.right_center_y,r.recommended_left_deadzone,r.recommended_right_deadzone);
}
bool Calibration::save(const std::string& path)const{
    if(!have_result_)return false;
    const Result& r=result_;
    nlohmann::json j={
        {"left_center_x",r.left_center_x},{"left_center_y",r.left_center_y},
        {"right_center_x",r.right_center_x},{"right_center_y",r.right_center_y},
        {"left_noise",r.left_noise},{"right_noise",r.right_noise},
        {"gyro_bias_x",r.gyro_bias_x},{"gyro_bias_y",r.gyro_bias_y},{"gyro_bias_z",r.gyro_bias_z},
        {"recommended_left_deadzone",r.recommended_left_deadzone},
        {"recommended_right_deadzone",r.recommended_right_deadzone}
    };
    std::ofstream f(path); if(!f){logWarn("Cannot write %s",path.c_str());return false;}
    f<<j.dump(2);
    logInfo("Calibration saved to %s",path.c_str());
    return true;
}
bool Calibration::load(const std::string& path){
    std::ifstream f(path); if(!f)return false;
    try{
        nlohmann::json j=nlohmann::json::parse(f);
        Result r;
        r.left_center_x=j.value("left_center_x",0.f);   r.left_center_y=j.value("left_center_y",0.f);
        r.right_center_x=j.value("right_center_x",0.f); r.right_center_y=j.value("right_center_y",0.f);
        r.left_noise=j.value("left_noise",0.f);         r.right_noise=j.value("right_noise",0.f);
        r.gyro_bias_x=j.value("gyro_bias_x",0.f); r.gyro_bias_y=j.value("gyro_bias_y",0.f); r.gyro_bias_z=j.value("gyro_bias_z",0.f);
        r.recommended_left_deadzone=j.value("recommended_left_deadzone",0.05f);
        r.recommended_right_deadzone=j.value("recommended_right_deadzone",0.08f);
        result_=r; have_result_=true;
        logInfo("Calibration loaded from %s",path.c_str());
        return true;
    }catch(std::exception& e){logWarn("Calibration load failed: %s",e.what());return false;}
}
void Calibration::apply(const Result& r,ControllerState& s){
    s.left.x=clampf(s.left.x-r.left_center_x,-1.f,1.f);
    s.left.y=clampf(s.left.y-r.left_center_y,-1.f,1.f);
    s.right.x=clampf(s.right.x-r.right_center_x,-1.f,1.f);
    s.right.y=clampf(s.right.y-r.right_center_y,-1.f,1.f);
    s.gyro_x-=r.gyro_bias_x; s.gyro_y-=r.gyro_bias_y; s.gyro_z-=r.gyro_bias_z;
}
}
