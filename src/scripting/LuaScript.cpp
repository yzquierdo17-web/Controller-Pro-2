#include "scripting/LuaScript.hpp"
#include "core/Log.hpp"
#include <chrono>
namespace cp {

#define CP_BUTTONS(X) X(l1) X(r1) X(l3) X(r3) X(cross) X(circle) X(square) X(triangle) \
    X(dpad_up) X(dpad_down) X(dpad_left) X(dpad_right) X(options) X(create) X(ps) X(touchpad) X(mute)

static void toTable(sol::table& t,const ControllerState& s){
    t["left_x"]=s.left.x;   t["left_y"]=s.left.y;
    t["right_x"]=s.right.x; t["right_y"]=s.right.y;
    t["l2"]=s.l2; t["r2"]=s.r2;
    t["gyro_x"]=s.gyro_x; t["gyro_y"]=s.gyro_y; t["gyro_z"]=s.gyro_z;
#define X(b) t[#b]=s.b;
    CP_BUTTONS(X)
#undef X
}
static void fromTable(const sol::table& t,ControllerState& s){
    s.left.x=clampf(t.get_or("left_x",s.left.x),-1.f,1.f);
    s.left.y=clampf(t.get_or("left_y",s.left.y),-1.f,1.f);
    s.right.x=clampf(t.get_or("right_x",s.right.x),-1.f,1.f);
    s.right.y=clampf(t.get_or("right_y",s.right.y),-1.f,1.f);
    s.l2=clampf(t.get_or("l2",s.l2),0.f,1.f);
    s.r2=clampf(t.get_or("r2",s.r2),0.f,1.f);
#define X(b) s.b=t.get_or(#b,s.b);
    CP_BUTTONS(X)
#undef X
}

LuaScript::LuaScript(){reset();}
LuaScript::~LuaScript()=default;

void LuaScript::reset(){
    lua_=sol::state{};
    // No io/os/package: scripts only remap, they don't touch files or run programs.
    lua_.open_libraries(sol::lib::base,sol::lib::math,sol::lib::table,sol::lib::string);
    lua_["dofile"]=sol::lua_nil; lua_["loadfile"]=sol::lua_nil;
    lua_.set_function("clamp",[](float v,float lo,float hi){return clampf(v,lo,hi);});
    lua_.set_function("lerp",[](float a,float b,float t){return lerp(a,b,t);});
    lua_.set_function("sign",[](float v){return signf(v);});
    lua_.set_function("log",[](const std::string& s){logInfo("[Lua] %s",s.c_str());});
    lua_.set_function("clock",[]{
        using namespace std::chrono;
        return duration<double>(steady_clock::now().time_since_epoch()).count();
    });
    has_tick_=false;
}
void LuaScript::refreshHooks(){
    sol::object f=lua_["on_tick"];
    has_tick_=f.get_type()==sol::type::function;
}
bool LuaScript::loadFile(const std::string& path){
    reset(); // fresh state, so removed functions and old globals don't linger
    auto r=lua_.safe_script_file(path,sol::script_pass_on_error);
    if(!r.valid()){sol::error e=r;logWarn("[Lua] %s",e.what());return false;}
    refreshHooks();
    logInfo("[Lua] loaded %s%s",path.c_str(),has_tick_?"":" (no on_tick)");
    return true;
}
bool LuaScript::loadString(const std::string& code){
    reset();
    auto r=lua_.safe_script(code,sol::script_pass_on_error);
    if(!r.valid()){sol::error e=r;logWarn("[Lua] %s",e.what());return false;}
    refreshHooks();
    return true;
}
void LuaScript::tick(float dt,const ControllerState& in,ControllerState& out){
    if(!has_tick_)return;
    sol::table input=lua_.create_table();
    sol::table output=lua_.create_table();
    toTable(input,in);
    toTable(output,out);
    sol::protected_function fn=lua_["on_tick"];
    auto result=fn(dt,input,output);
    if(!result.valid()){
        sol::error e=result;
        logWarn("[Lua on_tick] %s -- script disabled until reload (F2)",e.what());
        has_tick_=false; // don't spam the log 250 times a second
        return;
    }
    fromTable(output,out);
}
}
