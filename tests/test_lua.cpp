#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include "scripting/LuaScript.hpp"
#include "engine/StickEngine.hpp"
using namespace cp;
using Catch::Approx;
TEST_CASE("Lua can swap sticks","[lua]"){
    LuaScript l;
    REQUIRE(l.loadString(R"(
        function on_tick(dt, input, output)
            output.left_x, output.right_x = output.right_x, output.left_x
            output.left_y, output.right_y = output.right_y, output.left_y
        end)"));
    REQUIRE(l.hasTick());
    ControllerState in; ControllerState out; out.left={0.5f,0.f}; out.right={-0.25f,0.1f};
    l.tick(0.004f,in,out);
    REQUIRE(out.left.x==Approx(-0.25f));
    REQUIRE(out.right.x==Approx(0.5f));
    REQUIRE(out.left.y==Approx(0.1f));
}
TEST_CASE("Lua can remap buttons","[lua]"){
    LuaScript l;
    REQUIRE(l.loadString("function on_tick(dt,i,o) o.circle = i.r3; o.r3 = false end"));
    ControllerState in; in.r3=true; ControllerState out=in;
    l.tick(0.004f,in,out);
    REQUIRE(out.circle); REQUIRE_FALSE(out.r3);
}
TEST_CASE("Lua output is clamped","[lua]"){
    LuaScript l;
    REQUIRE(l.loadString("function on_tick(dt,i,o) o.right_x = 7; o.l2 = -2 end"));
    ControllerState in, out; l.tick(0.004f,in,out);
    REQUIRE(out.right.x==Approx(1.f)); REQUIRE(out.l2==Approx(0.f));
}
TEST_CASE("Lua runtime error disables the hook","[lua]"){
    LuaScript l;
    REQUIRE(l.loadString("function on_tick(dt,i,o) error('boom') end"));
    ControllerState in, out; l.tick(0.004f,in,out);
    REQUIRE_FALSE(l.hasTick());
}
TEST_CASE("Lua reload drops old hooks and has no os/io","[lua]"){
    LuaScript l;
    REQUIRE(l.loadString("function on_tick() end"));
    REQUIRE(l.hasTick());
    REQUIRE(l.loadString("x = 1"));
    REQUIRE_FALSE(l.hasTick());
    REQUIRE_FALSE(l.loadString("os.execute('echo hi')"));
    REQUIRE_FALSE(l.loadString("io.open('x','w')"));
}
TEST_CASE("Syntax error fails to load","[lua]"){
    LuaScript l;
    REQUIRE_FALSE(l.loadString("function on_tick("));
    REQUIRE_FALSE(l.hasTick());
}
TEST_CASE("Engine runs the script last","[lua][engine]"){
    LuaScript l;
    REQUIRE(l.loadString("function on_tick(dt,i,o) o.right_y = -o.right_y end"));
    Config c; c.right_deadzone=0.f;
    StickEngine e(c); e.setScript(&l);
    ControllerState in; in.right={0.f,0.5f};
    REQUIRE(e.process(in,0.004f).right.y==Approx(-0.5f));
}
