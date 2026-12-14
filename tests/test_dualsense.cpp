#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include "input/DualSenseReport.hpp"
#include <cstring>
using namespace cp;
using Catch::Approx;
TEST_CASE("CRC-32 matches the standard check value","[dualsense]"){
    const char* s="123456789";
    uint32_t crc=~dualsense::crc32((const uint8_t*)s,9);
    REQUIRE(crc==0xCBF43926u);
}
static void fillBody(uint8_t* d){
    d[0]=255; d[1]=0; d[2]=128; d[3]=128;   // left full right/up, right centered
    d[4]=255; d[5]=0;                       // L2 full, R2 off
    d[7]=0x20|0x02;                         // cross + dpad east
    d[8]=0x01|0x20|0x80;                    // L1, options, R3
    d[9]=0x01;                              // PS
    int16_t gy=1638;                        // ~100 deg/s
    std::memcpy(&d[17],&gy,2);
}
TEST_CASE("USB input report","[dualsense]"){
    uint8_t buf[64]={0x01}; fillBody(buf+1);
    ControllerState s;
    REQUIRE(dualsense::parseInputReport(buf,64,s));
    REQUIRE(s.left.x==Approx(1.f)); REQUIRE(s.left.y==Approx(1.f));
    REQUIRE(s.right.x==Approx(0.f).margin(0.01f));
    REQUIRE(s.l2==Approx(1.f)); REQUIRE(s.r2==Approx(0.f));
    REQUIRE(s.cross); REQUIRE_FALSE(s.circle);
    REQUIRE(s.dpad_right); REQUIRE_FALSE(s.dpad_up);
    REQUIRE(s.l1); REQUIRE(s.options); REQUIRE(s.r3); REQUIRE(s.ps);
    REQUIRE(s.has_gyro);
    REQUIRE(s.gyro_y==Approx(100.f).margin(0.1f));
}
TEST_CASE("Bluetooth full report is the same body shifted by one","[dualsense]"){
    uint8_t buf[78]={0x31}; fillBody(buf+2);
    ControllerState s;
    REQUIRE(dualsense::parseInputReport(buf,78,s));
    REQUIRE(s.cross); REQUIRE(s.dpad_right); REQUIRE(s.gyro_y==Approx(100.f).margin(0.1f));
}
TEST_CASE("Bluetooth simple report has no gyro","[dualsense]"){
    uint8_t buf[10]={0x01,128,128,128,128,0x08|0x40,0x02,0x00,200,0};
    ControllerState s;
    REQUIRE(dualsense::parseInputReport(buf,10,s));
    REQUIRE(s.circle); REQUIRE(s.r1);
    REQUIRE_FALSE(s.dpad_up);  // hat 8 = released
    REQUIRE(s.l2==Approx(200/255.f));
    REQUIRE_FALSE(s.has_gyro);
}
TEST_CASE("Unknown reports are rejected","[dualsense]"){
    uint8_t buf[64]={0x05};
    ControllerState s;
    REQUIRE_FALSE(dualsense::parseInputReport(buf,64,s));
}
