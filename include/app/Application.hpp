#pragma once
#include "core/Config.hpp"
#include "input/IControllerSource.hpp"
#include "output/IOutputSink.hpp"
#include "engine/StickEngine.hpp"
#include "engine/Calibration.hpp"
#include "scripting/LuaScript.hpp"
#include "profiles/ProfileManager.hpp"
#include "app/TuningState.hpp"
#include <memory>
#include <atomic>
#include <string>
namespace cp {
class Application {
public:
    Application(std::string config_path,std::unique_ptr<IOutputSink> sink);
    int run();
    void requestStop(){running_.store(false);}
private:
    void reloadFiles();
    void activate(const Config& c,const std::string& profile_name,const std::string& profile_path);
    void pushConfigToUi();
    void tryConnect();

    std::string config_path_;
    std::string script_path_="scripts/main.lua";
    std::string calibration_path_="config/calibration.json";
    std::string profiles_dir_="profiles";

    Config base_cfg_;               // config/default.ini
    Config cfg_;                    // what's running now (profile + live overlay edits)
    std::string active_profile_="default";
    std::string active_path_;       // where F7 / Save writes
    std::string foreground_;
    std::string self_exe_;

    std::unique_ptr<IControllerSource> src_;
    std::unique_ptr<IOutputSink> sink_;
    StickEngine engine_;
    LuaScript lua_;
    ProfileManager profiles_;
    Calibration calibration_;
    TuningState tuning_;
    std::atomic<bool> running_{true};
};
}
