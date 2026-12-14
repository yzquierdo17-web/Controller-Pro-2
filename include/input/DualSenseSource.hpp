#pragma once
#include "IControllerSource.hpp"
#include <cstdint>
#include <cstddef>
namespace cp {
// Reads a DualSense / DualSense Edge directly over HID (USB or Bluetooth) for gyro,
// touchpad and mute, and writes lightbar, rumble and adaptive-trigger reports.
class DualSenseSource:public IControllerSource {
public:
    DualSenseSource();
    ~DualSenseSource()override;
    bool open()override;
    void close()override;
    bool poll(ControllerState& out)override;
    std::string name()const override;
    bool isHealthy()const override;
    void setFeedback(const Feedback& fb)override;
private:
    struct Impl; Impl* impl_;
};
}
