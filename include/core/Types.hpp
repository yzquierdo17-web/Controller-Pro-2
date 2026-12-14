#pragma once
#include <cstdint>
#include <cmath>
namespace cp {
struct Stick { float x = 0.f; float y = 0.f; };
struct ControllerState {
    Stick left{}, right{};
    float l2 = 0.f, r2 = 0.f;
    bool l1=false, r1=false, l3=false, r3=false;
    bool cross=false, circle=false, square=false, triangle=false;
    bool dpad_up=false, dpad_down=false, dpad_left=false, dpad_right=false;
    bool options=false, create=false, ps=false, touchpad=false, mute=false;
    float gyro_x=0.f, gyro_y=0.f, gyro_z=0.f;   // deg/s: pitch, yaw, roll
    float accel_x=0.f, accel_y=0.f, accel_z=0.f; // g
    bool has_gyro=false;
    uint64_t timestamp_us=0;
};
// Physical-controller feedback (lightbar, rumble, adaptive triggers)
struct Feedback {
    uint8_t led_r=0, led_g=120, led_b=255;
    uint8_t rumble_left=0, rumble_right=0;   // left = large/low, right = small/high
    uint8_t trigger_resistance=0;            // 0 = off
    bool operator==(const Feedback&) const = default;
};
inline float clampf(float v,float lo,float hi){return v<lo?lo:(v>hi?hi:v);}
inline float signf(float v){return v<0.f?-1.f:(v>0.f?1.f:0.f);}
inline float lerp(float a,float b,float t){return a+(b-a)*t;}
inline float magnitude(Stick s){return std::sqrt(s.x*s.x+s.y*s.y);}
// Radial deadzone, rescaled so the edge of the deadzone maps to 0 and full tilt stays 1.
inline Stick applyRadialDeadzone(Stick s,float dz){
    float mag=magnitude(s);
    if(mag<=dz||mag<1e-6f)return{0.f,0.f};
    float sc=clampf((mag-dz)/(1.f-dz),0.f,1.f);
    return{s.x/mag*sc,s.y/mag*sc};
}
// Radial response curve: exponent 1 = linear, >1 = finer control near center.
inline Stick applyResponseCurve(Stick s,float exponent){
    float mag=magnitude(s);
    if(mag<1e-6f||exponent==1.f)return s;
    float m=std::pow(clampf(mag,0.f,1.f),exponent);
    return{s.x/mag*m,s.y/mag*m};
}
// Anti-deadzone: any non-zero input starts at `ad`, so it clears the game's own deadzone.
inline Stick applyAntiDeadzone(Stick s,float ad){
    float mag=magnitude(s);
    if(ad<=0.f||mag<1e-6f)return s;
    float m=ad+(1.f-ad)*clampf(mag,0.f,1.f);
    return{s.x/mag*m,s.y/mag*m};
}
inline Stick clampStick(Stick s){
    float mag=magnitude(s);
    if(mag>1.f)return{s.x/mag,s.y/mag};
    return s;
}
}
