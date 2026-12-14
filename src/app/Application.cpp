#include "app/Application.hpp"
#include "app/Hotkeys.hpp"
#include "app/Overlay.hpp"
#include "input/InputSourceFactory.hpp"
#include "core/Log.hpp"
#include <windows.h>
#include <timeapi.h>
#include <imgui.h>
#include <SDL.h>
#include <chrono>
#include <thread>
#include <algorithm>
#include <filesystem>
#include <array>
namespace cp {

// ───────────── overlay UI (runs on the overlay thread) ─────────────
static void drawPlot(const char* label,const RingBuffer<float,480>& buf){
    std::array<float,480> s;
    buf.snapshot(s);
    ImGui::PushID(label);
    ImGui::PlotLines(label,s.data(),(int)s.size(),0,nullptr,-1.f,1.f,ImVec2(0,50));
    ImGui::PopID();
}
static void drawUi(TuningState& t){
    Config c; std::string input,profile;
    { std::lock_guard<std::mutex> lk(t.mu); c=t.cfg; input=t.input_name; profile=t.active_profile; }

    ImGui::Text("Input:   %s",t.connected.load()?input.c_str():"waiting for controller...");
    ImGui::Text("Profile: %s",profile.c_str());
    ImGui::Text("Engine:  %s   loop: %.0f Hz",t.engine_enabled.load()?"ON":"OFF (passthrough)",t.loop_hz.load());
    if(t.calibrating.load())ImGui::TextColored(ImVec4(1,0.8f,0.2f,1),"Calibrating: hands off the sticks...");
    ImGui::Separator();

    bool dirty=false;
    if(ImGui::CollapsingHeader("Sticks",ImGuiTreeNodeFlags_DefaultOpen)){
        dirty|=ImGui::SliderFloat("Left deadzone",&c.left_deadzone,0.f,0.3f,"%.3f");
        dirty|=ImGui::SliderFloat("Right deadzone",&c.right_deadzone,0.f,0.3f,"%.3f");
        dirty|=ImGui::SliderFloat("Response curve",&c.response_curve,0.5f,3.f,"%.2f");
        ImGui::SetItemTooltip("1 = linear, higher = finer aim near center");
        dirty|=ImGui::SliderFloat("Anti-deadzone",&c.anti_deadzone,0.f,0.4f,"%.3f");
        ImGui::SetItemTooltip("Set to the game's own deadzone so small movements register");
        dirty|=ImGui::SliderFloat("Smoothing",&c.smoothing,0.f,0.9f,"%.2f");
        ImGui::SetItemTooltip("0 = none. Adds a little input lag.");
        dirty|=ImGui::SliderFloat("Output scale",&c.output_scale,0.5f,1.5f,"%.2f");
    }
    if(ImGui::CollapsingHeader("Gyro aiming")){
        dirty|=ImGui::Checkbox("Enable gyro",&c.gyro_enabled);
        dirty|=ImGui::Checkbox("Only while L2 held",&c.gyro_while_l2);
        dirty|=ImGui::SliderFloat("Sensitivity",&c.gyro_sensitivity,0.f,5.f,"%.2f");
        dirty|=ImGui::Checkbox("Invert X",&c.gyro_invert_x); ImGui::SameLine();
        dirty|=ImGui::Checkbox("Invert Y",&c.gyro_invert_y);
    }
    if(ImGui::CollapsingHeader("Controller feedback")){
        float col[3]={c.lightbar_r/255.f,c.lightbar_g/255.f,c.lightbar_b/255.f};
        if(ImGui::ColorEdit3("Lightbar",col)){
            c.lightbar_r=(int)(col[0]*255+0.5f); c.lightbar_g=(int)(col[1]*255+0.5f); c.lightbar_b=(int)(col[2]*255+0.5f);
            dirty=true;
        }
        dirty|=ImGui::SliderInt("Trigger resistance",&c.trigger_resistance,0,255);
        dirty|=ImGui::Checkbox("Pass game rumble to controller",&c.forward_rumble);
    }
    if(ImGui::CollapsingHeader("Loop")){
        dirty|=ImGui::SliderInt("Poll rate (Hz)",&c.poll_hz,60,1000);
    }
    if(dirty){
        std::lock_guard<std::mutex> lk(t.mu);
        t.cfg=c;
        t.changes_pending.store(true);
    }
    if(ImGui::CollapsingHeader("Right stick traces (~2 s)",ImGuiTreeNodeFlags_DefaultOpen)){
        drawPlot("in x",t.trace_in_x);
        drawPlot("out x",t.trace_out_x);
        drawPlot("in y",t.trace_in_y);
        drawPlot("out y",t.trace_out_y);
        ImGui::Text("in (%.3f, %.3f)  out (%.3f, %.3f)",t.in_rx.load(),t.in_ry.load(),t.out_rx.load(),t.out_ry.load());
    }
    ImGui::Separator();
    if(ImGui::Button("Save (F7)"))t.save_requested.store(true);
    ImGui::SameLine();
    if(ImGui::Button("Revert (F8)"))t.revert_requested.store(true);
    ImGui::SameLine();
    if(ImGui::Button("Calibrate (F6)"))t.calibrate_requested.store(true);
    ImGui::TextDisabled("F4 hide  F5 click-through  Ins on/off");
}

// ───────────── app ─────────────
Application::Application(std::string config_path,std::unique_ptr<IOutputSink> sink)
    :config_path_(std::move(config_path)),sink_(std::move(sink)),engine_(Config{}){}

void Application::pushConfigToUi(){
    std::lock_guard<std::mutex> lk(tuning_.mu);
    tuning_.cfg=cfg_;
    tuning_.active_profile=active_profile_;
}
void Application::activate(const Config& c,const std::string& name,const std::string& path){
    cfg_=c;
    active_profile_=name;
    active_path_=path;
    engine_.reconfigure(cfg_);
    pushConfigToUi();
}
void Application::reloadFiles(){
    bool found=false;
    base_cfg_=Config::loadFromFile(config_path_,Config{},&found);
    if(!found)logWarn("%s not found, using built-in defaults",config_path_.c_str());
    profiles_.load(profiles_dir_,base_cfg_);
    if(auto* p=profiles_.find(foreground_))
        activate(p->cfg,ProfileManager::lower(foreground_),p->path);
    else
        activate(base_cfg_,"default",config_path_);
}
void Application::tryConnect(){
    src_=InputSourceFactory::createBest(sink_->playerIndex());
    if(!src_)return;
    {
        std::lock_guard<std::mutex> lk(tuning_.mu);
        tuning_.input_name=src_->name();
    }
    tuning_.connected.store(true);
    engine_.reset();
    logInfo("Input: %s",src_->name().c_str());
}

int Application::run(){
    if(!sink_->open()){
        logError("Could not create the virtual controller (%s). Exiting.",sink_->name().c_str());
        return 2;
    }
    timeBeginPeriod(1); // 1 ms sleep resolution; without it Windows sleeps ~15.6 ms and caps the loop near 64 Hz
    self_exe_=ProfileManager::lower(ProfileManager::selfProcessName());

    reloadFiles();
    if(lua_.loadFile(script_path_))engine_.setScript(&lua_);
    if(calibration_.load(calibration_path_)&&calibration_.succeeded())
        engine_.setCalibration(calibration_.result());

    tuning_.engine_enabled.store(engine_.isEnabled());
    Overlay overlay;
    if(!overlay.start(40,40,400,820,&tuning_,drawUi))logWarn("Overlay unavailable; hotkeys still work");

    tryConnect();
    if(!src_)logInfo("No controller yet. Plug one in or connect over Bluetooth.");

    Hotkeys hk;
    hk.bind(VK_INSERT,[&]{
        engine_.setEnabled(!engine_.isEnabled());
        tuning_.engine_enabled.store(engine_.isEnabled());
        logInfo("Engine %s",engine_.isEnabled()?"ON":"OFF (passthrough)");
    });
    hk.bind(VK_F2,[&]{ if(lua_.loadFile(script_path_))engine_.setScript(&lua_); });
    hk.bind(VK_F3,[&]{ reloadFiles(); logInfo("Config and profiles reloaded"); });
    hk.bind(VK_F4,[&]{ tuning_.overlay_visible.store(!tuning_.overlay_visible.load()); });
    hk.bind(VK_F5,[&]{ tuning_.click_through.store(!tuning_.click_through.load()); });
    hk.bind(VK_F6,[&]{ tuning_.calibrate_requested.store(true); });
    hk.bind(VK_F7,[&]{ tuning_.save_requested.store(true); });
    hk.bind(VK_F8,[&]{ tuning_.revert_requested.store(true); });

    using clock=std::chrono::steady_clock;
    auto period=[&]{return std::chrono::microseconds(1000000/std::max(1,cfg_.poll_hz));};
    auto next=clock::now()+period();
    auto last=clock::now();
    auto next_profile_check=clock::now();
    auto next_file_check=clock::now()+std::chrono::seconds(1);
    auto next_connect_try=clock::now()+std::chrono::seconds(1);
    auto unhealthy_since=clock::time_point{};
    auto rate_window=clock::now(); int rate_count=0;
    std::error_code ec;
    auto script_mtime=std::filesystem::last_write_time(script_path_,ec);

    while(running_.load()){
        hk.poll();
        auto now=clock::now();

        // ── requests from the overlay / hotkeys ──
        if(tuning_.changes_pending.exchange(false)){
            std::lock_guard<std::mutex> lk(tuning_.mu);
            cfg_=tuning_.cfg;
            engine_.reconfigure(cfg_);
        }
        if(tuning_.save_requested.exchange(false)){
            cfg_.saveToFile(active_path_);
            if(active_profile_=="default")reloadFiles(); // profiles inherit from default.ini
        }
        if(tuning_.revert_requested.exchange(false)){
            reloadFiles();
            logInfo("Reverted to saved settings");
        }
        if(tuning_.calibrate_requested.exchange(false)&&src_&&!calibration_.isActive()){
            calibration_.start(3.0f);
            tuning_.calibrating.store(true);
        }

        // ── per-game profile switching ──
        if(now>=next_profile_check){
            std::string proc=ProfileManager::lower(ProfileManager::foregroundProcessName());
            // Ignore our own overlay/console so clicking the overlay doesn't flip profiles
            if(!proc.empty()&&proc!=self_exe_&&proc!=foreground_){
                foreground_=proc;
                const auto* p=profiles_.find(proc);
                std::string want=p?proc:"default";
                if(want!=active_profile_){
                    if(p)activate(p->cfg,proc,p->path); else activate(base_cfg_,"default",config_path_);
                    logInfo("Profile -> %s",active_profile_.c_str());
                }
            }
            next_profile_check=now+std::chrono::milliseconds(500);
        }

        // ── Lua hot reload ──
        if(now>=next_file_check){
            auto m=std::filesystem::last_write_time(script_path_,ec);
            if(!ec&&m!=script_mtime){
                script_mtime=m;
                if(lua_.loadFile(script_path_))engine_.setScript(&lua_);
            }
            next_file_check=now+std::chrono::seconds(1);
        }

        // ── controller connect / reconnect ──
        if(src_&&!src_->isHealthy()){
            if(unhealthy_since==clock::time_point{})unhealthy_since=now;
            if(now-unhealthy_since>std::chrono::milliseconds(500)){
                logWarn("Controller disconnected");
                src_.reset();
                tuning_.connected.store(false);
                ControllerState neutral{};
                sink_->submit(neutral); // don't leave the virtual pad stuck mid-input
                if(calibration_.isActive()){calibration_.tick(1e9f);calibration_.justFinished();tuning_.calibrating.store(false);}
            }
        }else unhealthy_since=clock::time_point{};
        if(!src_&&now>=next_connect_try){
            SDL_PumpEvents();
            tryConnect();
            next_connect_try=now+std::chrono::seconds(1);
        }

        // ── the actual work ──
        if(src_){
            SDL_PumpEvents();
            ControllerState in{};
            if(src_->poll(in)){
                float dt=std::chrono::duration<float>(now-last).count();
                last=now; dt=std::clamp(dt,0.f,0.05f);

                if(calibration_.isActive()){
                    calibration_.feed(in);
                    calibration_.tick(dt);
                    sink_->submit(in); // raw passthrough while measuring
                    if(calibration_.justFinished()){
                        tuning_.calibrating.store(false);
                        if(calibration_.succeeded()){
                            const auto& r=calibration_.result();
                            calibration_.save(calibration_path_);
                            engine_.setCalibration(r);
                            cfg_.left_deadzone=r.recommended_left_deadzone;
                            cfg_.right_deadzone=r.recommended_right_deadzone;
                            engine_.reconfigure(cfg_);
                            pushConfigToUi();
                            logInfo("Calibration applied. Press F7 to keep the new deadzones.");
                        }
                    }
                }else{
                    ControllerState out=engine_.process(in,dt);
                    sink_->submit(out);
                    tuning_.in_rx.store(in.right.x);   tuning_.in_ry.store(in.right.y);
                    tuning_.out_rx.store(out.right.x); tuning_.out_ry.store(out.right.y);
                    tuning_.trace_in_x.push(in.right.x);   tuning_.trace_in_y.push(in.right.y);
                    tuning_.trace_out_x.push(out.right.x); tuning_.trace_out_y.push(out.right.y);
                }

                Feedback fb;
                if(engine_.isEnabled()){
                    fb.led_r=(uint8_t)cfg_.lightbar_r; fb.led_g=(uint8_t)cfg_.lightbar_g; fb.led_b=(uint8_t)cfg_.lightbar_b;
                }else{
                    fb.led_r=fb.led_g=fb.led_b=40; // dim white = passthrough
                }
                if(calibration_.isActive()){fb.led_r=255;fb.led_g=160;fb.led_b=0;}
                fb.trigger_resistance=(uint8_t)cfg_.trigger_resistance;
                uint8_t large=0,small=0;
                if(cfg_.forward_rumble&&sink_->rumble(large,small)){fb.rumble_left=large;fb.rumble_right=small;}
                src_->setFeedback(fb);
            }
        }

        // ── loop rate ──
        ++rate_count;
        if(now-rate_window>=std::chrono::seconds(1)){
            tuning_.loop_hz.store((float)rate_count/std::chrono::duration<float>(now-rate_window).count());
            rate_count=0; rate_window=now;
        }
        if(next>clock::now())std::this_thread::sleep_until(next);
        next+=period();
        if(next<clock::now())next=clock::now()+period();
    }

    overlay.stop();
    if(src_){Feedback off;off.led_r=0;off.led_g=0;off.led_b=60;src_->setFeedback(off);src_->close();}
    sink_->close();
    timeEndPeriod(1);
    return 0;
}
}
