#pragma once
#include <string>
#include <cstdint>
namespace cp {
struct Config {
    // Sticks
    float left_deadzone=0.05f;
    float right_deadzone=0.08f;
    float response_curve=1.0f;   // exponent, 1 = linear
    float anti_deadzone=0.0f;    // 0..0.5
    float smoothing=0.0f;        // 0 = none, up to 0.95
    float output_scale=1.0f;
    // Gyro to right stick
    bool  gyro_enabled=false;
    bool  gyro_while_l2=true;    // only while L2 is held
    float gyro_sensitivity=1.0f; // stick deflection per 100 deg/s
    bool  gyro_invert_x=false;
    bool  gyro_invert_y=false;
    // DualSense feedback
    int   lightbar_r=0, lightbar_g=120, lightbar_b=255;
    int   trigger_resistance=0;  // 0..255, 0 = off
    bool  forward_rumble=true;
    // Loop
    int   poll_hz=250;

    // Reads key=value lines on top of `base`, so a profile only needs the keys it changes.
    static Config loadFromFile(const std::string& path,const Config& base,bool* found=nullptr);
    static Config loadFromFile(const std::string& path);
    bool saveToFile(const std::string& path) const;
    void sanitize();
};
}
