#include "engine/Smoothing.hpp"
namespace cp {
StickSmoother::StickSmoother(float a):amount_(clampf(a,0.f,0.95f)){}
void StickSmoother::reset(const Stick& s){prev_=s;}
Stick StickSmoother::process(const Stick& target){
    if(amount_<=0.f){prev_=target;return target;}
    prev_.x=prev_.x*amount_+target.x*(1.f-amount_);
    prev_.y=prev_.y*amount_+target.y*(1.f-amount_);
    return prev_;
}
}
