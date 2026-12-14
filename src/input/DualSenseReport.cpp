#include "input/DualSenseReport.hpp"
namespace cp::dualsense {
namespace {
inline float normStick(uint8_t v){return clampf((v-127.5f)/127.5f,-1.f,1.f);}
inline int16_t le16(const uint8_t* p){return (int16_t)(p[0]|(p[1]<<8));}
void decodeDpad(uint8_t hat,ControllerState& s){
    // 0=N 1=NE 2=E 3=SE 4=S 5=SW 6=W 7=NW 8=released
    s.dpad_up   =hat==0||hat==1||hat==7;
    s.dpad_right=hat==1||hat==2||hat==3;
    s.dpad_down =hat==3||hat==4||hat==5;
    s.dpad_left =hat==5||hat==6||hat==7;
}
}

uint32_t crc32(const uint8_t* data,std::size_t len,uint32_t crc){
    for(std::size_t i=0;i<len;++i){
        crc^=data[i];
        for(int k=0;k<8;++k)crc=(crc>>1)^(0xEDB88320u&(0u-(crc&1u)));
    }
    return crc;
}

// Full report body (same layout over USB 0x01 and Bluetooth 0x31, BT is shifted by one byte)
static void parseFull(const uint8_t* d,ControllerState& s){
    s.left.x=normStick(d[0]);  s.left.y=-normStick(d[1]);
    s.right.x=normStick(d[2]); s.right.y=-normStick(d[3]);
    s.l2=d[4]/255.f; s.r2=d[5]/255.f;
    uint8_t b0=d[7],b1=d[8],b2=d[9];
    decodeDpad(b0&0x0F,s);
    s.square=b0&0x10; s.cross=b0&0x20; s.circle=b0&0x40; s.triangle=b0&0x80;
    s.l1=b1&0x01; s.r1=b1&0x02; s.create=b1&0x10; s.options=b1&0x20;
    s.l3=b1&0x40; s.r3=b1&0x80;
    s.ps=b2&0x01; s.touchpad=b2&0x02; s.mute=b2&0x04;
    const float gyro_scale=2000.f/32768.f;   // +/-2000 deg/s full scale
    const float accel_scale=4.f/32768.f;     // +/-4 g
    s.gyro_x=le16(&d[15])*gyro_scale; s.gyro_y=le16(&d[17])*gyro_scale; s.gyro_z=le16(&d[19])*gyro_scale;
    s.accel_x=le16(&d[21])*accel_scale; s.accel_y=le16(&d[23])*accel_scale; s.accel_z=le16(&d[25])*accel_scale;
    s.has_gyro=true;
}
// Bluetooth "simple" report before the full mode is enabled: no gyro
static void parseSimple(const uint8_t* d,ControllerState& s){
    s.left.x=normStick(d[0]);  s.left.y=-normStick(d[1]);
    s.right.x=normStick(d[2]); s.right.y=-normStick(d[3]);
    uint8_t b0=d[4],b1=d[5],b2=d[6];
    decodeDpad(b0&0x0F,s);
    s.square=b0&0x10; s.cross=b0&0x20; s.circle=b0&0x40; s.triangle=b0&0x80;
    s.l1=b1&0x01; s.r1=b1&0x02; s.create=b1&0x10; s.options=b1&0x20;
    s.l3=b1&0x40; s.r3=b1&0x80;
    s.ps=b2&0x01; s.touchpad=b2&0x02;
    s.l2=d[7]/255.f; s.r2=d[8]/255.f;
    s.has_gyro=false;
}
bool parseInputReport(const uint8_t* buf,int n,ControllerState& s){
    if(n>=64&&buf[0]==0x01){parseFull(buf+1,s);return true;}   // USB
    if(n>=78&&buf[0]==0x31){parseFull(buf+2,s);return true;}   // Bluetooth full
    if(n>=10&&buf[0]==0x01){parseSimple(buf+1,s);return true;} // Bluetooth simple
    return false;
}

}
