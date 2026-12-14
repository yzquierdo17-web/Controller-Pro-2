#include "input/SdlControllerSource.hpp"
#include "core/Log.hpp"
#include <SDL.h>
#include <string>
namespace cp {
struct SdlControllerSource::Impl{
    SDL_GameController* gc=nullptr;
    std::string name;
    int exclude=-1;
    bool gyro=false;
    Feedback last_fb{};
    bool fb_sent=false;
    Uint64 last_rumble_ms=0;
};
SdlControllerSource::SdlControllerSource(int exclude):impl_(new Impl){impl_->exclude=exclude;}
SdlControllerSource::~SdlControllerSource(){close();delete impl_;}
bool SdlControllerSource::open(){
    if(SDL_WasInit(SDL_INIT_GAMECONTROLLER)==0&&SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER)!=0)return false;
    SDL_GameControllerUpdate();
    for(int i=0;i<SDL_NumJoysticks();++i){
        if(!SDL_IsGameController(i))continue;
        if(impl_->exclude>=0&&SDL_JoystickGetDevicePlayerIndex(i)==impl_->exclude)continue; // our ViGEm pad
        impl_->gc=SDL_GameControllerOpen(i);
        if(!impl_->gc)continue;
        const char* n=SDL_GameControllerName(impl_->gc);
        impl_->name=n?n:"Game controller";
        impl_->gyro=SDL_GameControllerHasSensor(impl_->gc,SDL_SENSOR_GYRO)&&
                    SDL_GameControllerSetSensorEnabled(impl_->gc,SDL_SENSOR_GYRO,SDL_TRUE)==0;
        logInfo("SDL controller: %s%s",impl_->name.c_str(),impl_->gyro?" (gyro)":"");
        return true;
    }
    return false;
}
void SdlControllerSource::close(){
    if(impl_->gc){SDL_GameControllerClose(impl_->gc);impl_->gc=nullptr;}
}
static float normAxis(Sint16 v){return v<0?v/32768.0f:v/32767.0f;}
bool SdlControllerSource::poll(ControllerState& out){
    if(!impl_->gc)return false;
    SDL_GameControllerUpdate();
    auto g=impl_->gc;
    if(!SDL_GameControllerGetAttached(g))return false;
    auto ax=[&](SDL_GameControllerAxis a){return normAxis(SDL_GameControllerGetAxis(g,a));};
    auto bt=[&](SDL_GameControllerButton b){return SDL_GameControllerGetButton(g,b)!=0;};
    ControllerState s{};
    s.left.x=ax(SDL_CONTROLLER_AXIS_LEFTX);   s.left.y=-ax(SDL_CONTROLLER_AXIS_LEFTY);
    s.right.x=ax(SDL_CONTROLLER_AXIS_RIGHTX); s.right.y=-ax(SDL_CONTROLLER_AXIS_RIGHTY);
    s.l2=clampf(ax(SDL_CONTROLLER_AXIS_TRIGGERLEFT),0.f,1.f);
    s.r2=clampf(ax(SDL_CONTROLLER_AXIS_TRIGGERRIGHT),0.f,1.f);
    s.l1=bt(SDL_CONTROLLER_BUTTON_LEFTSHOULDER); s.r1=bt(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
    s.l3=bt(SDL_CONTROLLER_BUTTON_LEFTSTICK);    s.r3=bt(SDL_CONTROLLER_BUTTON_RIGHTSTICK);
    s.cross=bt(SDL_CONTROLLER_BUTTON_A);  s.circle=bt(SDL_CONTROLLER_BUTTON_B);
    s.square=bt(SDL_CONTROLLER_BUTTON_X); s.triangle=bt(SDL_CONTROLLER_BUTTON_Y);
    s.dpad_up=bt(SDL_CONTROLLER_BUTTON_DPAD_UP);     s.dpad_down=bt(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
    s.dpad_left=bt(SDL_CONTROLLER_BUTTON_DPAD_LEFT); s.dpad_right=bt(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
    s.options=bt(SDL_CONTROLLER_BUTTON_START); s.create=bt(SDL_CONTROLLER_BUTTON_BACK);
    s.ps=bt(SDL_CONTROLLER_BUTTON_GUIDE);      s.touchpad=bt(SDL_CONTROLLER_BUTTON_TOUCHPAD);
    s.mute=bt(SDL_CONTROLLER_BUTTON_MISC1);
    if(impl_->gyro){
        float d[3]{};
        if(SDL_GameControllerGetSensorData(g,SDL_SENSOR_GYRO,d,3)==0){
            const float r2d=57.29578f; // SDL gives rad/s
            s.gyro_x=d[0]*r2d; s.gyro_y=d[1]*r2d; s.gyro_z=d[2]*r2d;
            s.has_gyro=true;
        }
    }
    s.timestamp_us=SDL_GetTicks64()*1000ULL;
    out=s;
    return true;
}
void SdlControllerSource::setFeedback(const Feedback& fb){
    if(!impl_->gc)return;
    Uint64 now=SDL_GetTicks64();
    bool rumbling=fb.rumble_left||fb.rumble_right;
    bool changed=!impl_->fb_sent||!(fb==impl_->last_fb);
    // SDL rumble times out, so keep refreshing it while it's on
    if(changed||(rumbling&&now-impl_->last_rumble_ms>500)){
        SDL_GameControllerRumble(impl_->gc,(Uint16)(fb.rumble_left*257),(Uint16)(fb.rumble_right*257),1000);
        impl_->last_rumble_ms=now;
    }
    if(changed&&SDL_GameControllerHasLED(impl_->gc))SDL_GameControllerSetLED(impl_->gc,fb.led_r,fb.led_g,fb.led_b);
    impl_->last_fb=fb; impl_->fb_sent=true;
}
bool SdlControllerSource::isHealthy()const{
    return impl_->gc&&SDL_GameControllerGetAttached(impl_->gc)==SDL_TRUE;
}
std::string SdlControllerSource::name()const{return impl_->name;}
}
