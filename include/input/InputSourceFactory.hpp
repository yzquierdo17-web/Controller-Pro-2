#pragma once
#include "IControllerSource.hpp"
#include <memory>
namespace cp {
class InputSourceFactory {
public:
    // Returns an already-opened source, DualSense over HID first, then any SDL pad.
    // exclude_player_index skips our own virtual Xbox 360 pad.
    static std::unique_ptr<IControllerSource> createBest(int exclude_player_index=-1);
    static std::unique_ptr<IControllerSource> createDualSense();
    static std::unique_ptr<IControllerSource> createSdl(int exclude_player_index=-1);
};
}
