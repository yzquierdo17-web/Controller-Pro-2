#pragma once
#include "app/TuningState.hpp"
#include <functional>
#include <thread>
#include <atomic>
namespace cp {
// Always-on-top ImGui tuning window. Everything Win32/D3D lives on the overlay's own
// thread, because a window's messages must be pumped by the thread that created it.
// The main thread only flips flags in TuningState (overlay_visible, click_through).
class Overlay {
public:
    using UiCallback=std::function<void(TuningState&)>;
    Overlay();
    ~Overlay();
    bool start(int x,int y,int w,int h,TuningState* state,UiCallback cb);
    void stop();
    bool running()const{return running_.load();}
private:
    void threadMain(int x,int y,int w,int h);
    struct Impl; Impl* impl_;
    TuningState* state_=nullptr;
    UiCallback ui_;
    std::atomic<bool> running_{false};
    std::atomic<int> init_result_{0}; // 0 pending, 1 ok, -1 failed
    std::thread thread_;
};
}
