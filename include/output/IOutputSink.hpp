#pragma once
#include "core/Types.hpp"
#include <string>
namespace cp {
class IOutputSink {
public:
    virtual ~IOutputSink()=default;
    virtual bool open()=0;
    virtual void close()=0;
    virtual bool submit(const ControllerState& state)=0;
    virtual std::string name()const=0;
    // XInput slot the game sees, or -1 if unknown
    virtual int playerIndex()const{return -1;}
    // Rumble the game asked for (0..255 each). Returns false if not supported.
    virtual bool rumble(uint8_t& large,uint8_t& small)const{(void)large;(void)small;return false;}
};
}
