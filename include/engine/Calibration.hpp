#pragma once
#include "core/Types.hpp"
#include <string>
namespace cp {
// Hold the controller still with sticks released for a few seconds. Measures stick
// center offsets, stick noise (to suggest deadzones) and gyro bias.
class Calibration {
public:
    struct Result {
        float left_center_x=0.f,left_center_y=0.f;
        float right_center_x=0.f,right_center_y=0.f;
        float left_noise=0.f,right_noise=0.f;
        float gyro_bias_x=0.f,gyro_bias_y=0.f,gyro_bias_z=0.f;
        float recommended_left_deadzone=0.05f;
        float recommended_right_deadzone=0.08f;
    };
    void start(float duration_seconds=3.0f);
    void feed(const ControllerState& raw);
    void tick(float dt);
    bool isActive()const{return active_;}
    bool justFinished(){bool f=finished_;finished_=false;return f;}
    bool succeeded()const{return have_result_;}
    const Result& result()const{return result_;}
    bool save(const std::string& path)const;
    bool load(const std::string& path);
    static void apply(const Result& r,ControllerState& s);
    static constexpr int kMinSamples=30;
    static constexpr float kStickReject=0.3f; // samples further out than this mean the stick was touched
private:
    float duration_=3.0f, elapsed_=0.f;
    bool active_=false, finished_=false, have_result_=false;
    double sum[10]{}, sq[10]{};
    int samples_=0, rejected_=0;
    Result result_;
};
}
