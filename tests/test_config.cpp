#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include "core/Config.hpp"
#include <fstream>
#include <string>
using namespace cp;
using Catch::Approx;
static std::string tmp(const char* name){return std::string(CP_TEST_DIR)+"/"+name;}
TEST_CASE("Config parses keys and comments","[config]"){
    {std::ofstream f(tmp("a.ini"));
     f<<"# comment\nright_deadzone = 0.12\nsmoothing=0.2 ; trailing\ngyro_enabled=true\npoll_hz=500\nbogus=1\n";}
    bool found=false;
    Config c=Config::loadFromFile(tmp("a.ini"),Config{},&found);
    REQUIRE(found);
    REQUIRE(c.right_deadzone==Approx(0.12f));
    REQUIRE(c.smoothing==Approx(0.2f));
    REQUIRE(c.gyro_enabled);
    REQUIRE(c.poll_hz==500);
}
TEST_CASE("Profile layers on top of base","[config]"){
    Config base; base.left_deadzone=0.11f; base.response_curve=1.5f;
    {std::ofstream f(tmp("p.ini")); f<<"response_curve=2.0\n";}
    Config c=Config::loadFromFile(tmp("p.ini"),base);
    REQUIRE(c.left_deadzone==Approx(0.11f));   // inherited
    REQUIRE(c.response_curve==Approx(2.0f));   // overridden
}
TEST_CASE("Missing file returns base","[config]"){
    Config base; base.poll_hz=333;
    bool found=true;
    Config c=Config::loadFromFile(tmp("nope.ini"),base,&found);
    REQUIRE_FALSE(found);
    REQUIRE(c.poll_hz==333);
}
TEST_CASE("Config sanitizes out-of-range values","[config]"){
    {std::ofstream f(tmp("bad.ini")); f<<"smoothing=3\npoll_hz=5\nlightbar_r=999\nright_deadzone=abc\n";}
    Config c=Config::loadFromFile(tmp("bad.ini"));
    REQUIRE(c.smoothing==Approx(0.95f));
    REQUIRE(c.poll_hz==60);
    REQUIRE(c.lightbar_r==255);
    REQUIRE(c.right_deadzone==Approx(Config{}.right_deadzone));
}
TEST_CASE("Config save/load round trip","[config]"){
    Config a; a.anti_deadzone=0.15f; a.gyro_invert_y=true; a.trigger_resistance=90; a.poll_hz=400;
    REQUIRE(a.saveToFile(tmp("rt.ini")));
    Config b=Config::loadFromFile(tmp("rt.ini"));
    REQUIRE(b.anti_deadzone==Approx(0.15f));
    REQUIRE(b.gyro_invert_y);
    REQUIRE(b.trigger_resistance==90);
    REQUIRE(b.poll_hz==400);
}
