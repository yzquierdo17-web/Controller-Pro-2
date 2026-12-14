#pragma once
#include "core/Types.hpp"
#include "core/Config.hpp"
#include "engine/Smoothing.hpp"
#include "engine/Calibration.hpp"
#include <atomic>
namespace cp {
class LuaScript;
// Raw controller state in, processed state out:
// calibration -> deadzones -> response curve -> gyro -> smoothing -> scale -> anti-deadzone -> Lua
class StickEngine {
public:
    explicit StickEngine(const Config& cfg);
    void reconfigure(const Config& cfg);
    const Config& config()const{return cfg_;}
    ControllerState process(const ControllerState& in,float dt_seconds);
    void reset();
    void setScript(LuaScript* s){script_=s;}
    void setEnabled(bool e){enabled_.store(e);}
    bool isEnabled()const{return enabled_.load();}
    void setCalibration(const Calibration::Result& r){cal_=r;cal_active_=true;}
    void clearCalibration(){cal_active_=false;}
    // Gyro (deg/s) to right-stick deflection, exposed for tests
    static Stick gyroToStick(const ControllerState& s,const Config& c);
private:
    Config cfg_;
    StickSmoother smoother_;
    LuaScript* script_=nullptr;
    std::atomic<bool> enabled_{true};
    Calibration::Result cal_{};
    bool cal_active_=false;
};
}
