#pragma once
#include "core/Types.hpp"
namespace cp {
// One-pole low-pass on a stick. amount 0 = passthrough, 0.95 = very heavy.
class StickSmoother {
public:
    explicit StickSmoother(float amount=0.f);
    void setAmount(float a){amount_=clampf(a,0.f,0.95f);}
    float amount()const{return amount_;}
    Stick process(const Stick& target);
    void reset(const Stick& s={});
private:
    float amount_; Stick prev_{};
};
}
