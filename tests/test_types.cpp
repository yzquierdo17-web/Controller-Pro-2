#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include "core/Types.hpp"
using namespace cp;
using Catch::Approx;
TEST_CASE("clampf","[types]"){
    REQUIRE(clampf(0.5f,-1.f,1.f)==Approx(0.5f));
    REQUIRE(clampf(2.0f,-1.f,1.f)==Approx(1.0f));
    REQUIRE(clampf(-3.0f,-1.f,1.f)==Approx(-1.0f));
}
TEST_CASE("signf","[types]"){
    REQUIRE(signf(0.5f)==1.f);
    REQUIRE(signf(-0.5f)==-1.f);
    REQUIRE(signf(0.0f)==0.f);
}
TEST_CASE("applyRadialDeadzone","[types]"){
    SECTION("inside"){Stick s=applyRadialDeadzone({0.05f,0.05f},0.1f);REQUIRE(s.x==Approx(0.f));}
    SECTION("zero"){Stick s=applyRadialDeadzone({0.f,0.f},0.1f);REQUIRE(s.x==Approx(0.f));}
    SECTION("outside"){Stick s=applyRadialDeadzone({0.5f,0.f},0.1f);REQUIRE(s.x==Approx(0.4444f).margin(1e-3f));}
    SECTION("diag"){Stick s=applyRadialDeadzone({0.5f,0.5f},0.1f);REQUIRE(s.x==Approx(s.y).margin(1e-5f));}
    SECTION("full"){Stick s=applyRadialDeadzone({1.f,0.f},0.1f);REQUIRE(s.x==Approx(1.f).margin(1e-4f));}
}
TEST_CASE("applyResponseCurve","[types]"){
    REQUIRE(applyResponseCurve({0.5f,0.f},1.f).x==Approx(0.5f));
    REQUIRE(applyResponseCurve({0.5f,0.f},2.f).x==Approx(0.25f));
    REQUIRE(applyResponseCurve({1.f,0.f},2.f).x==Approx(1.f));
    Stick d=applyResponseCurve({-0.3f,0.4f},2.f);   // magnitude 0.5 -> 0.25, direction kept
    REQUIRE(magnitude(d)==Approx(0.25f));
    REQUIRE(d.x/d.y==Approx(-0.75f));
}
TEST_CASE("applyAntiDeadzone","[types]"){
    REQUIRE(applyAntiDeadzone({0.f,0.f},0.2f).x==Approx(0.f));
    REQUIRE(applyAntiDeadzone({0.01f,0.f},0.2f).x==Approx(0.208f));
    REQUIRE(applyAntiDeadzone({1.f,0.f},0.2f).x==Approx(1.f));
    REQUIRE(applyAntiDeadzone({0.5f,0.f},0.f).x==Approx(0.5f));
}
TEST_CASE("clampStick","[types]"){
    Stick s=clampStick({1.f,1.f});
    REQUIRE(magnitude(s)==Approx(1.f));
    REQUIRE(clampStick({0.3f,0.2f}).x==Approx(0.3f));
}
