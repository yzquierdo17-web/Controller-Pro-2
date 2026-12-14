#pragma once
#include "core/Types.hpp"
#include <sol/sol.hpp>
#include <string>
namespace cp {
// User remapping script. A script defines on_tick(dt, input, output); `input` is the
// calibrated raw state, `output` is what will be sent and can be changed in place.
class LuaScript {
public:
    LuaScript();
    ~LuaScript();
    bool loadFile(const std::string& path);
    bool loadString(const std::string& code);
    void tick(float dt,const ControllerState& in,ControllerState& out);
    bool hasTick()const{return has_tick_;}
private:
    void reset();
    void refreshHooks();
    sol::state lua_;
    bool has_tick_=false;
};
}
