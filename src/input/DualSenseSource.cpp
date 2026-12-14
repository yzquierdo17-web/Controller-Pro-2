#include "input/DualSenseSource.hpp"
#include "input/DualSenseReport.hpp"
#include "core/Log.hpp"
#include <SDL_hidapi.h>
#include <SDL_timer.h>
#include <cstring>
#include <cstdio>
namespace cp {
namespace {
constexpr uint16_t kSony=0x054C;
bool isDualSense(uint16_t pid){return pid==0x0CE6||pid==0x0DF2;} // DualSense, DualSense Edge
}
using dualsense::crc32;
using dualsense::parseInputReport;

struct DualSenseSource::Impl{
    SDL_hid_device* dev=nullptr;
    ControllerState last{};
    uint16_t product_id=0;
    bool bluetooth=false;
    bool failed=false;
    uint8_t seq=0;
    Feedback last_fb{};
    bool fb_sent=false;

    bool doOpen(){
        SDL_hid_device_info* list=SDL_hid_enumerate(kSony,0);
        if(!list)return false;
        for(auto* cur=list;cur;cur=cur->next){
            if(!isDualSense(cur->product_id))continue;
            dev=SDL_hid_open_path(cur->path,0);
            if(dev){product_id=cur->product_id;break;}
        }
        SDL_hid_free_enumeration(list);
        if(!dev)return false;
        // Reading the calibration feature report switches Bluetooth into full (0x31) reports
        uint8_t feat[41]={0x05};
        SDL_hid_get_feature_report(dev,feat,sizeof(feat));
        failed=false; fb_sent=false;
        return true;
    }
    void doClose(){if(dev){SDL_hid_close(dev);dev=nullptr;}}

    void writeFeedback(const Feedback& f){
        if(!dev)return;
        uint8_t buf[78]={0};
        int len; uint8_t* c;  // c = start of the common output block
        if(bluetooth){
            buf[0]=0x31; buf[1]=(uint8_t)(seq<<4); buf[2]=0x10;
            seq=(seq+1)&0x0F;
            c=buf+3; len=78;
        }else{
            buf[0]=0x02; c=buf+1; len=48;
        }
        c[0]=0x01|0x02|0x04|0x08;      // valid_flag0: rumble, haptics select, right + left trigger
        c[1]=0x04;                     // valid_flag1: lightbar
        c[2]=f.rumble_right;           // small / high-frequency motor
        c[3]=f.rumble_left;            // large / low-frequency motor
        uint8_t* rt=c+10; uint8_t* lt=c+21;   // trigger effect blocks, 11 bytes each
        if(f.trigger_resistance){
            rt[0]=lt[0]=0x01;          // continuous resistance
            rt[1]=lt[1]=0x00;          // from the start of travel
            rt[2]=lt[2]=f.trigger_resistance;
        }else{
            rt[0]=lt[0]=0x05;          // off
        }
        c[44]=f.led_r; c[45]=f.led_g; c[46]=f.led_b;
        if(bluetooth){
            uint8_t seed=0xA2;
            uint32_t crc=crc32(&seed,1);
            crc=~crc32(buf,74,crc);
            buf[74]=crc&0xFF; buf[75]=(crc>>8)&0xFF; buf[76]=(crc>>16)&0xFF; buf[77]=(crc>>24)&0xFF;
        }
        if(SDL_hid_write(dev,buf,len)<0)logWarn("DualSense: feedback write failed");
    }
};

DualSenseSource::DualSenseSource():impl_(new Impl){}
DualSenseSource::~DualSenseSource(){close();delete impl_;}
bool DualSenseSource::open(){
    if(SDL_hid_init()<0){logError("SDL_hid_init failed");return false;}
    if(!impl_->doOpen())return false;
    // Read one report to learn whether this is USB or Bluetooth
    uint8_t buf[80];
    for(int i=0;i<50;++i){
        int n=SDL_hid_read_timeout(impl_->dev,buf,sizeof(buf),20);
        if(n>0){impl_->bluetooth=(buf[0]==0x31)||(n<64);break;}
    }
    logInfo("DualSense%s opened over %s",impl_->product_id==0x0DF2?" Edge":"",impl_->bluetooth?"Bluetooth":"USB");
    return true;
}
void DualSenseSource::close(){impl_->doClose();}
bool DualSenseSource::poll(ControllerState& out){
    if(!impl_->dev||impl_->failed)return false;
    uint8_t buf[80];
    // Drain everything queued so we always use the newest report
    for(;;){
        int n=SDL_hid_read_timeout(impl_->dev,buf,sizeof(buf),0);
        if(n<0){logWarn("DualSense read error (unplugged?)");impl_->failed=true;return false;}
        if(n==0)break;
        ControllerState s{};
        if(parseInputReport(buf,n,s)){
            if(buf[0]==0x31)impl_->bluetooth=true;
            impl_->last=s;
        }
    }
    out=impl_->last;
    out.timestamp_us=SDL_GetTicks64()*1000ULL;
    return true;
}
void DualSenseSource::setFeedback(const Feedback& fb){
    if(impl_->fb_sent&&fb==impl_->last_fb)return;
    impl_->writeFeedback(fb);
    impl_->last_fb=fb; impl_->fb_sent=true;
}
bool DualSenseSource::isHealthy()const{return impl_->dev!=nullptr&&!impl_->failed;}
std::string DualSenseSource::name()const{
    char b[64];
    std::snprintf(b,sizeof(b),"DualSense%s (%s)",impl_->product_id==0x0DF2?" Edge":"",impl_->bluetooth?"Bluetooth":"USB");
    return b;
}
}
