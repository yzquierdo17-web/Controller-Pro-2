#include "engine/StickEngine.hpp"
#include "scripting/LuaScript.hpp"
namespace cp {
StickEngine::StickEngine(const Config& cfg):cfg_(cfg),smoother_(cfg.smoothing){reconfigure(cfg);}
void StickEngine::reconfigure(const Config& cfg){
    cfg_=cfg;
    cfg_.sanitize();
    smoother_.setAmount(cfg_.smoothing);
}
void StickEngine::reset(){smoother_.reset();}
Stick StickEngine::gyroToStick(const ControllerState& s,const Config& c){
    if(!c.gyro_enabled||!s.has_gyro)return{};
    if(c.gyro_while_l2&&s.l2<0.5f)return{};
    const float k=c.gyro_sensitivity/100.f;   // deflection per deg/s
    // Yaw turns the camera left/right, pitch tilts it up/down
    Stick g{-s.gyro_y*k, s.gyro_x*k};
    if(c.gyro_invert_x)g.x=-g.x;
    if(c.gyro_invert_y)g.y=-g.y;
    return g;
}
ControllerState StickEngine::process(const ControllerState& in,float dt){
    if(!enabled_.load())return in;
    ControllerState s=in;
    if(cal_active_)Calibration::apply(cal_,s);

    ControllerState out=s;
    out.left=applyRadialDeadzone(s.left,cfg_.left_deadzone);

    Stick r=applyRadialDeadzone(s.right,cfg_.right_deadzone);
    r=applyResponseCurve(r,cfg_.response_curve);
    Stick g=gyroToStick(s,cfg_);
    r.x+=g.x; r.y+=g.y;
    r=smoother_.process(r);
    r.x*=cfg_.output_scale; r.y*=cfg_.output_scale;
    r=clampStick(r);
    r=applyAntiDeadzone(r,cfg_.anti_deadzone);
    out.right=clampStick(r);

    if(script_)script_->tick(dt,s,out);
    return out;
}
}
