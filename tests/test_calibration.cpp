#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include "engine/Calibration.hpp"
#include <string>
using namespace cp;
using Catch::Approx;
static ControllerState still(float rx,float ry,float gy){
    ControllerState s; s.right={rx,ry}; s.left={0.01f,-0.01f}; s.gyro_y=gy; s.has_gyro=true; return s;
}
TEST_CASE("Calibration finds center and gyro bias","[calibration]"){
    Calibration c; c.start(1.f);
    for(int i=0;i<250;++i){
        float n=(i%2?0.004f:-0.004f);
        c.feed(still(0.03f+n,-0.02f,1.5f));
        c.tick(0.004f);
    }
    REQUIRE_FALSE(c.isActive());
    REQUIRE(c.justFinished());
    REQUIRE_FALSE(c.justFinished());
    REQUIRE(c.succeeded());
    REQUIRE(c.result().right_center_x==Approx(0.03f).margin(1e-4f));
    REQUIRE(c.result().right_center_y==Approx(-0.02f).margin(1e-4f));
    REQUIRE(c.result().gyro_bias_y==Approx(1.5f).margin(1e-4f));
    REQUIRE(c.result().recommended_right_deadzone>=0.02f);
    REQUIRE(c.result().recommended_right_deadzone<=0.25f);
}
TEST_CASE("Calibration fails instead of hanging when the stick is held","[calibration]"){
    Calibration c; c.start(0.5f);
    for(int i=0;i<200;++i){c.feed(still(0.9f,0.f,0.f));c.tick(0.004f);}
    REQUIRE_FALSE(c.isActive());
    REQUIRE(c.justFinished());
    REQUIRE_FALSE(c.succeeded());
}
TEST_CASE("Calibration apply subtracts offsets","[calibration]"){
    Calibration::Result r; r.right_center_x=0.05f; r.gyro_bias_x=2.f;
    ControllerState s; s.right={0.05f,0.f}; s.gyro_x=2.f;
    Calibration::apply(r,s);
    REQUIRE(s.right.x==Approx(0.f).margin(1e-6f));
    REQUIRE(s.gyro_x==Approx(0.f).margin(1e-6f));
}
TEST_CASE("Calibration save/load round trip","[calibration]"){
    Calibration c; c.start(0.2f);
    for(int i=0;i<100;++i){c.feed(still(0.02f,0.01f,0.5f));c.tick(0.004f);}
    REQUIRE(c.succeeded());
    std::string path=std::string(CP_TEST_DIR)+"/cal_test.json";
    REQUIRE(c.save(path));
    Calibration d;
    REQUIRE(d.load(path));
    REQUIRE(d.result().right_center_x==Approx(c.result().right_center_x));
    REQUIRE(d.result().gyro_bias_y==Approx(c.result().gyro_bias_y));
}
