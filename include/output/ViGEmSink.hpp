#pragma once
#include "IOutputSink.hpp"
namespace cp {
// Virtual Xbox 360 controller through the ViGEmBus driver.
class ViGEmSink:public IOutputSink {
public:
    ViGEmSink();
    ~ViGEmSink()override;
    bool open()override;
    void close()override;
    bool submit(const ControllerState& state)override;
    std::string name()const override;
    int playerIndex()const override;
    bool rumble(uint8_t& large,uint8_t& small)const override;
private:
    struct Impl; Impl* impl_;
};
}
