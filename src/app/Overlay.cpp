#include "app/Overlay.hpp"
#include "core/Log.hpp"
#include <windows.h>
#include <d3d11.h>
#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include <chrono>

// Must be declared at global scope (it's defined by imgui_impl_win32.cpp)
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND,UINT,WPARAM,LPARAM);

namespace cp {
struct Overlay::Impl{
    HWND hwnd=nullptr;
    ID3D11Device* device=nullptr;
    ID3D11DeviceContext* ctx=nullptr;
    IDXGISwapChain* swap=nullptr;
    ID3D11RenderTargetView* rtv=nullptr;
    int w=0,h=0;
    bool visible=true, click_through=false;

    void createRtv(){
        ID3D11Texture2D* back=nullptr;
        if(SUCCEEDED(swap->GetBuffer(0,IID_PPV_ARGS(&back)))&&back){
            device->CreateRenderTargetView(back,nullptr,&rtv);
            back->Release();
        }
    }
    void releaseRtv(){if(rtv){rtv->Release();rtv=nullptr;}}
    void releaseAll(){
        releaseRtv();
        if(swap){swap->Release();swap=nullptr;}
        if(ctx){ctx->Release();ctx=nullptr;}
        if(device){device->Release();device=nullptr;}
        if(hwnd){DestroyWindow(hwnd);hwnd=nullptr;}
    }
};
static LRESULT CALLBACK WndProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    if(ImGui_ImplWin32_WndProcHandler(hwnd,msg,wp,lp))return 1;
    switch(msg){
        case WM_SYSCOMMAND: if((wp&0xfff0)==SC_KEYMENU)return 0; break; // no Alt menu beep
        case WM_CLOSE: ShowWindow(hwnd,SW_HIDE); return 0;              // hide, don't destroy
    }
    return DefWindowProcA(hwnd,msg,wp,lp);
}
Overlay::Overlay():impl_(new Impl){}
Overlay::~Overlay(){stop();delete impl_;}

bool Overlay::start(int x,int y,int w,int h,TuningState* state,UiCallback cb){
    if(running_.load())return true;
    state_=state; ui_=std::move(cb);
    init_result_.store(0);
    running_.store(true);
    thread_=std::thread([=,this]{threadMain(x,y,w,h);});
    while(init_result_.load()==0)std::this_thread::sleep_for(std::chrono::milliseconds(5));
    if(init_result_.load()<0){
        if(thread_.joinable())thread_.join();
        running_.store(false);
        return false;
    }
    return true;
}
void Overlay::stop(){
    if(!running_.exchange(false))return;
    if(thread_.joinable())thread_.join();
}

void Overlay::threadMain(int x,int y,int w,int h){
    impl_->w=w; impl_->h=h;
    WNDCLASSEXA wc{};
    wc.cbSize=sizeof(wc);
    wc.style=CS_HREDRAW|CS_VREDRAW;
    wc.lpfnWndProc=WndProc;
    wc.hInstance=GetModuleHandleA(nullptr);
    wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
    wc.lpszClassName="ControllerProOverlay";
    RegisterClassExA(&wc);
    impl_->click_through=state_->click_through.load();
    DWORD ex=WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_LAYERED;
    if(impl_->click_through)ex|=WS_EX_TRANSPARENT;
    impl_->hwnd=CreateWindowExA(ex,wc.lpszClassName,"Controller Pro",WS_POPUP,
        x,y,w,h,nullptr,nullptr,wc.hInstance,nullptr);
    if(!impl_->hwnd){logError("Overlay: CreateWindow failed");init_result_.store(-1);return;}
    // Pure black is the transparent color key; ImGui never draws pure black
    SetLayeredWindowAttributes(impl_->hwnd,RGB(0,0,0),0,LWA_COLORKEY);

    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount=2;
    sd.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow=impl_->hwnd;
    sd.SampleDesc.Count=1;
    sd.Windowed=TRUE;
    sd.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
    D3D_FEATURE_LEVEL fl;
    if(FAILED(D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,nullptr,0,
            D3D11_SDK_VERSION,&sd,&impl_->swap,&impl_->device,&fl,&impl_->ctx))){
        logError("Overlay: D3D11 init failed");
        impl_->releaseAll();
        init_result_.store(-1);
        return;
    }
    impl_->createRtv();

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io=ImGui::GetIO();
    io.IniFilename=nullptr;
    ImGui::StyleColorsDark();
    ImGui::GetStyle().WindowRounding=6.f;
    ImGui_ImplWin32_Init(impl_->hwnd);
    ImGui_ImplDX11_Init(impl_->device,impl_->ctx);

    impl_->visible=state_->overlay_visible.load();
    ShowWindow(impl_->hwnd,impl_->visible?SW_SHOWNOACTIVATE:SW_HIDE);
    init_result_.store(1);

    while(running_.load()){
        MSG msg;
        while(PeekMessageA(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageA(&msg);}

        // Apply flag changes requested by the main thread
        bool want_visible=state_->overlay_visible.load();
        if(want_visible!=impl_->visible){
            impl_->visible=want_visible;
            ShowWindow(impl_->hwnd,want_visible?SW_SHOWNOACTIVATE:SW_HIDE);
        }
        bool want_ct=state_->click_through.load();
        if(want_ct!=impl_->click_through){
            impl_->click_through=want_ct;
            LONG_PTR exs=GetWindowLongPtrA(impl_->hwnd,GWL_EXSTYLE);
            exs=want_ct?(exs|WS_EX_TRANSPARENT):(exs&~WS_EX_TRANSPARENT);
            SetWindowLongPtrA(impl_->hwnd,GWL_EXSTYLE,exs);
        }
        if(!impl_->visible){Sleep(50);continue;}

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(0,0),ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2((float)impl_->w,(float)impl_->h),ImGuiCond_Always);
        ImGui::Begin("Controller Pro",nullptr,
            ImGuiWindowFlags_NoCollapse|ImGuiWindowFlags_NoResize|
            ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings);
        if(ui_)ui_(*state_);
        ImGui::End();
        ImGui::Render();

        const float clear[4]={0.f,0.f,0.f,1.f};
        impl_->ctx->OMSetRenderTargets(1,&impl_->rtv,nullptr);
        impl_->ctx->ClearRenderTargetView(impl_->rtv,clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        impl_->swap->Present(1,0);
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    impl_->releaseAll();
    UnregisterClassA(wc.lpszClassName,wc.hInstance);
}
}
