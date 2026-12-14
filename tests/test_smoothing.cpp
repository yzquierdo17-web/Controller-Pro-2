#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include "engine/Smoothing.hpp"
using namespace cp;
using Catch::Approx;
TEST_CASE("StickSmoother converges","[smoothing]"){
    StickSmoother sm(0.35f);
    Stick out{};
    for(int i=0;i<200;++i)out=sm.process({1.f,0.f});
    REQUIRE(out.x==Approx(1.f).margin(1e-3f));
}
TEST_CASE("StickSmoother monotonic","[smoothing]"){
    StickSmoother sm(0.5f);
    float prev=0.f;
    for(int i=0;i<20;++i){
        Stick out=sm.process({1.f,0.f});
        REQUIRE(out.x>=prev); prev=out.x;
    }
}
TEST_CASE("StickSmoother zero is passthrough","[smoothing]"){
    StickSmoother sm(0.f);
    Stick out=sm.process({0.7f,-0.3f});
    REQUIRE(out.x==Approx(0.7f));
    REQUIRE(out.y==Approx(-0.3f));
}
TEST_CASE("StickSmoother clamps amount","[smoothing]"){
    StickSmoother sm(5.f);
    REQUIRE(sm.amount()==Approx(0.95f));
}
