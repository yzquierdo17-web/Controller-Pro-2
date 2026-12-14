#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include "engine/StickEngine.hpp"
using namespace cp;
using Catch::Approx;
TEST_CASE("Engine disabled is passthrough","[engine]"){
    Config c; c.right_deadzone=0.3f;
    StickEngine e(c); e.setEnabled(false);
    ControllerState in; in.right={0.1f,0.f};
    REQUIRE(e.process(in,0.004f).right.x==Approx(0.1f));
}
TEST_CASE("Engine applies deadzones to both sticks","[engine]"){
    Config c; c.left_deadzone=0.1f; c.right_deadzone=0.1f;
    StickEngine e(c);
    ControllerState in; in.left={0.05f,0.f}; in.right={0.05f,0.f};
    auto out=e.process(in,0.004f);
    REQUIRE(out.left.x==Approx(0.f));
    REQUIRE(out.right.x==Approx(0.f));
}
TEST_CASE("Engine passes buttons and triggers through","[engine]"){
    StickEngine e(Config{});
    ControllerState in; in.cross=true; in.dpad_left=true; in.options=true; in.r2=0.7f;
    auto out=e.process(in,0.004f);
    REQUIRE(out.cross); REQUIRE(out.dpad_left); REQUIRE(out.options);
    REQUIRE(out.r2==Approx(0.7f));
}
TEST_CASE("Engine output stays inside the unit circle","[engine]"){
    Config c; c.output_scale=2.f; c.anti_deadzone=0.3f;
    StickEngine e(c);
    ControllerState in; in.right={0.9f,0.9f};
    auto out=e.process(in,0.004f);
    REQUIRE(magnitude(out.right)<=1.0001f);
}
TEST_CASE("Calibration offset is removed before the deadzone","[engine]"){
    Config c; c.right_deadzone=0.05f;
    StickEngine e(c);
    Calibration::Result r; r.right_center_x=0.08f;
    e.setCalibration(r);
    ControllerState in; in.right={0.08f,0.f};   // drifting stick at rest
    REQUIRE(e.process(in,0.004f).right.x==Approx(0.f));
}
TEST_CASE("Gyro only acts when enabled and L2 held","[engine][gyro]"){
    Config c; c.gyro_enabled=true; c.gyro_while_l2=true; c.gyro_sensitivity=1.f;
    ControllerState s; s.has_gyro=true; s.gyro_y=-50.f;
    REQUIRE(StickEngine::gyroToStick(s,c).x==Approx(0.f));
    s.l2=1.f;
    REQUIRE(StickEngine::gyroToStick(s,c).x==Approx(0.5f));
    c.gyro_invert_x=true;
    REQUIRE(StickEngine::gyroToStick(s,c).x==Approx(-0.5f));
    c.gyro_enabled=false;
    REQUIRE(StickEngine::gyroToStick(s,c).x==Approx(0.f));
}
TEST_CASE("Gyro is ignored on pads without a gyro","[engine][gyro]"){
    Config c; c.gyro_enabled=true; c.gyro_while_l2=false;
    ControllerState s; s.gyro_y=100.f; s.has_gyro=false;
    REQUIRE(StickEngine::gyroToStick(s,c).x==Approx(0.f));
}
