#include "input/InputSourceFactory.hpp"
#include "input/DualSenseSource.hpp"
#include "input/SdlControllerSource.hpp"
#include "core/Log.hpp"
namespace cp {
std::unique_ptr<IControllerSource> InputSourceFactory::createDualSense(){
    auto s=std::make_unique<DualSenseSource>();
    if(s->open())return s;
    return nullptr;
}
std::unique_ptr<IControllerSource> InputSourceFactory::createSdl(int exclude){
    auto s=std::make_unique<SdlControllerSource>(exclude);
    if(s->open())return s;
    return nullptr;
}
std::unique_ptr<IControllerSource> InputSourceFactory::createBest(int exclude){
    if(auto d=createDualSense())return d;
    if(auto s=createSdl(exclude))return s;
    return nullptr;
}
}
