#pragma once
#include "core/Types.hpp"
#include <string>
namespace cp {
class IControllerSource {
public:
    virtual ~IControllerSource()=default;
    virtual bool open()=0;
    virtual void close()=0;
    // Fills `out` with the latest state. Returns false if the device is gone.
    virtual bool poll(ControllerState& out)=0;
    virtual std::string name()const=0;
    virtual bool isHealthy()const{return true;}
    // Lightbar, rumble, adaptive triggers. Sources without them ignore it.
    virtual void setFeedback(const Feedback&){}
};
}
