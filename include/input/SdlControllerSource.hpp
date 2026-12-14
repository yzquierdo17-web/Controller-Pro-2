#pragma once
#include "IControllerSource.hpp"
namespace cp {
// Any SDL-supported pad (Xbox, Switch Pro, 8BitDo, GameSir, ...).
class SdlControllerSource:public IControllerSource {
public:
    // exclude_player_index: XInput slot of our own virtual pad, so we never read our own output
    explicit SdlControllerSource(int exclude_player_index=-1);
    ~SdlControllerSource()override;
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
