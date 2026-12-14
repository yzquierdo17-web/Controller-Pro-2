#include "app/Hotkeys.hpp"
#include <windows.h>
namespace cp {
void Hotkeys::poll(){
    for(auto& e:entries_){
        bool down=(GetAsyncKeyState(e.vk)&0x8000)!=0;
        if(down&&!e.was_down)e.cb();
        e.was_down=down;
    }
}
}
