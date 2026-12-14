#pragma once
#include <functional>
#include <vector>
namespace cp {
// Global hotkeys (work while a game is focused). Fires once per key press.
class Hotkeys {
public:
    void bind(int vk,std::function<void()> cb){entries_.push_back({vk,std::move(cb),true});}
    void poll();
private:
    struct Entry{int vk;std::function<void()> cb;bool was_down;};
    std::vector<Entry> entries_;
};
}
