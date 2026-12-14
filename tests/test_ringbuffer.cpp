#include <catch2/catch_test_macros.hpp>
#include "core/RingBuffer.hpp"
#include <array>
using namespace cp;
TEST_CASE("RingBuffer order","[ringbuffer]"){
    RingBuffer<float,8> rb;
    for(int i=0;i<8;++i)rb.push((float)i);
    std::array<float,8> s; rb.snapshot(s);
    for(int i=0;i<8;++i)REQUIRE(s[i]==(float)i);
}
TEST_CASE("RingBuffer wrap","[ringbuffer]"){
    RingBuffer<float,4> rb;
    for(int i=0;i<6;++i)rb.push((float)i);
    std::array<float,4> s; rb.snapshot(s);
    REQUIRE(s[0]==2.f); REQUIRE(s[1]==3.f);
    REQUIRE(s[2]==4.f); REQUIRE(s[3]==5.f);
}
TEST_CASE("RingBuffer empty","[ringbuffer]"){
    RingBuffer<float,4> rb;
    std::array<float,4> s; rb.snapshot(s);
    for(auto v:s)REQUIRE(v==0.f);
}
TEST_CASE("RingBuffer newest is last","[ringbuffer]"){
    RingBuffer<float,4> rb;
    rb.push(9.f);
    std::array<float,4> s; rb.snapshot(s);
    REQUIRE(s[3]==9.f);
}
