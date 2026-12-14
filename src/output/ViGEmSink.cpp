#include "output/ViGEmSink.hpp"
#include "core/Types.hpp"
#include "core/Log.hpp"
#ifdef CP_WITH_VIGEM
#include <windows.h>
#include <ViGEm/Client.h>
#include <atomic>
namespace cp {
namespace { struct RumbleState{std::atomic<uint8_t> large{0},small{0};}; }
struct ViGEmSink::Impl{
    PVIGEM_CLIENT client=nullptr;
    PVIGEM_TARGET target=nullptr;
    int player=-1;
    RumbleState rumble;
};
// Called on a ViGEm thread whenever the game changes rumble
static VOID CALLBACK onX360Notification(PVIGEM_CLIENT,PVIGEM_TARGET,UCHAR large,UCHAR small,UCHAR,LPVOID user){
    auto* r=static_cast<RumbleState*>(user);
    r->large.store(large); r->small.store(small);
}
ViGEmSink::ViGEmSink():impl_(new Impl){}
ViGEmSink::~ViGEmSink(){close();delete impl_;}
static SHORT toShort(float v){v=clampf(v,-1.f,1.f);return v<0?(SHORT)(v*32768.f):(SHORT)(v*32767.f);}
static BYTE toByte(float v){return (BYTE)(clampf(v,0.f,1.f)*255.f+0.5f);}
bool ViGEmSink::open(){
    impl_->client=vigem_alloc();
    if(!impl_->client){logError("ViGEm: out of memory");return false;}
    VIGEM_ERROR e=vigem_connect(impl_->client);
    if(!VIGEM_SUCCESS(e)){
        if(e==VIGEM_ERROR_BUS_NOT_FOUND)
            logError("ViGEmBus driver not found. Install it from https://github.com/nefarius/ViGEmBus/releases and reboot.");
        else logError("ViGEm: connect failed (0x%08X)",(unsigned)e);
        vigem_free(impl_->client); impl_->client=nullptr;
        return false;
    }
    impl_->target=vigem_target_x360_alloc();
    e=vigem_target_add(impl_->client,impl_->target);
    if(!VIGEM_SUCCESS(e)){logError("ViGEm: adding virtual pad failed (0x%08X)",(unsigned)e);close();return false;}
    ULONG idx=0;
    if(VIGEM_SUCCESS(vigem_target_x360_get_user_index(impl_->client,impl_->target,&idx)))impl_->player=(int)idx;
    vigem_target_x360_register_notification(impl_->client,impl_->target,
        (PFN_VIGEM_X360_NOTIFICATION)onX360Notification,&impl_->rumble);
    logInfo("ViGEm: virtual Xbox 360 pad ready (player %d)",impl_->player+1);
    return true;
}
void ViGEmSink::close(){
    if(impl_->target){
        vigem_target_x360_unregister_notification(impl_->target);
        vigem_target_remove(impl_->client,impl_->target);
        vigem_target_free(impl_->target);
        impl_->target=nullptr;
    }
    if(impl_->client){vigem_disconnect(impl_->client);vigem_free(impl_->client);impl_->client=nullptr;}
}
bool ViGEmSink::submit(const ControllerState& s){
    if(!impl_->target)return false;
    XUSB_REPORT r{};
    r.sThumbLX=toShort(s.left.x);  r.sThumbLY=toShort(s.left.y);
    r.sThumbRX=toShort(s.right.x); r.sThumbRY=toShort(s.right.y);
    r.bLeftTrigger=toByte(s.l2);   r.bRightTrigger=toByte(s.r2);
    USHORT b=0;
    if(s.dpad_up)b|=XUSB_GAMEPAD_DPAD_UP;
    if(s.dpad_down)b|=XUSB_GAMEPAD_DPAD_DOWN;
    if(s.dpad_left)b|=XUSB_GAMEPAD_DPAD_LEFT;
    if(s.dpad_right)b|=XUSB_GAMEPAD_DPAD_RIGHT;
    if(s.options)b|=XUSB_GAMEPAD_START;
    if(s.create)b|=XUSB_GAMEPAD_BACK;
    if(s.l3)b|=XUSB_GAMEPAD_LEFT_THUMB;
    if(s.r3)b|=XUSB_GAMEPAD_RIGHT_THUMB;
    if(s.l1)b|=XUSB_GAMEPAD_LEFT_SHOULDER;
    if(s.r1)b|=XUSB_GAMEPAD_RIGHT_SHOULDER;
    if(s.ps)b|=XUSB_GAMEPAD_GUIDE;
    if(s.cross)b|=XUSB_GAMEPAD_A;
    if(s.circle)b|=XUSB_GAMEPAD_B;
    if(s.square)b|=XUSB_GAMEPAD_X;
    if(s.triangle)b|=XUSB_GAMEPAD_Y;
    r.wButtons=b;
    return VIGEM_SUCCESS(vigem_target_x360_update(impl_->client,impl_->target,r));
}
std::string ViGEmSink::name()const{return "ViGEm virtual Xbox 360";}
int ViGEmSink::playerIndex()const{return impl_->player;}
bool ViGEmSink::rumble(uint8_t& large,uint8_t& small)const{
    if(!impl_->target)return false;
    large=impl_->rumble.large.load(); small=impl_->rumble.small.load();
    return true;
}
}
#else
namespace cp {
struct ViGEmSink::Impl{};
ViGEmSink::ViGEmSink():impl_(new Impl){}
ViGEmSink::~ViGEmSink(){delete impl_;}
bool ViGEmSink::open(){logError("Built without CP_WITH_VIGEM: no output device");return false;}
void ViGEmSink::close(){}
bool ViGEmSink::submit(const ControllerState&){return false;}
std::string ViGEmSink::name()const{return "ViGEm (disabled)";}
int ViGEmSink::playerIndex()const{return -1;}
bool ViGEmSink::rumble(uint8_t&,uint8_t&)const{return false;}
}
#endif
