#define SDL_MAIN_HANDLED
#include "app/Application.hpp"
#include "output/ViGEmSink.hpp"
#include "core/Log.hpp"
#include <SDL.h>
#include <windows.h>
#include <filesystem>
#include <memory>
#include <string>

static cp::Application* g_app=nullptr;
static BOOL WINAPI onConsoleCtrl(DWORD){
    if(g_app)g_app->requestStop();
    return TRUE;
}
int main(int argc,char** argv){
    // Run from the repo root, or double-click the exe in a release folder
    namespace fs=std::filesystem;
    std::error_code ec;
    if(!fs::exists("config",ec)){
        char buf[MAX_PATH]={0};
        GetModuleFileNameA(nullptr,buf,MAX_PATH);
        fs::current_path(fs::path(buf).parent_path(),ec);
    }
    std::string cfg_path=(argc>1)?argv[1]:"config/default.ini";

    SDL_SetMainReady();
    // We read the DualSense ourselves over HID; don't let SDL grab it too
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS5,"0");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"1");
    if(SDL_Init(SDL_INIT_GAMECONTROLLER|SDL_INIT_SENSOR)!=0){
        cp::logError("SDL_Init failed: %s",SDL_GetError());
        return 1;
    }
    int rc;
    {
        cp::Application app(cfg_path,std::make_unique<cp::ViGEmSink>());
        g_app=&app;
        SetConsoleCtrlHandler(onConsoleCtrl,TRUE);
        rc=app.run();
        g_app=nullptr;
    }
    SDL_Quit();
    return rc;
}
