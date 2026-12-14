cmake_minimum_required(VERSION 3.21)
project(ControllerPro LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(CP_WITH_VIGEM "Build the ViGEm virtual Xbox 360 output" ON)
option(BUILD_TESTING "Build unit tests" ON)

find_package(nlohmann_json CONFIG REQUIRED)
find_package(sol2 CONFIG REQUIRED)
find_package(Lua REQUIRED)

# ── Portable engine (deadzones, curves, gyro, smoothing, calibration, Lua) ──
add_library(ControllerPro_engine STATIC
    src/engine/Smoothing.cpp
    src/engine/Calibration.cpp
    src/engine/StickEngine.cpp
    src/core/Config.cpp
    src/input/DualSenseReport.cpp
    src/scripting/LuaScript.cpp
)
target_include_directories(ControllerPro_engine PUBLIC include ${LUA_INCLUDE_DIR})
target_link_libraries(ControllerPro_engine PUBLIC
    nlohmann_json::nlohmann_json
    sol2::sol2
    ${LUA_LIBRARIES}
)
if(MSVC)
    target_compile_options(ControllerPro_engine PUBLIC /bigobj /utf-8 /W3)
endif()

# ── Windows app ──
if(WIN32)
    find_package(SDL2 CONFIG REQUIRED)
    find_package(imgui CONFIG REQUIRED)

    add_executable(ControllerPro
        src/main.cpp
        src/input/SdlControllerSource.cpp
        src/input/DualSenseSource.cpp
        src/input/InputSourceFactory.cpp
        src/output/ViGEmSink.cpp
        src/profiles/ProfileManager.cpp
        src/app/Hotkeys.cpp
        src/app/Overlay.cpp
        src/app/Application.cpp
    )
    target_include_directories(ControllerPro PRIVATE include)
    target_compile_definitions(ControllerPro PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(ControllerPro PRIVATE
        ControllerPro_engine
        $<IF:$<TARGET_EXISTS:SDL2::SDL2>,SDL2::SDL2,SDL2::SDL2-static>
        imgui::imgui
        d3d11 d3dcompiler dxgi winmm
    )

    if(CP_WITH_VIGEM)
        include(FetchContent)
        # ViGEmClient v1.21.222.0, pinned by commit
        FetchContent_Declare(ViGEmClient
            GIT_REPOSITORY https://github.com/nefarius/ViGEmClient.git
            GIT_TAG 9e842ba1c3a6efbb90d9b7e9346a55b1a3d10494)
        FetchContent_MakeAvailable(ViGEmClient)
        target_compile_definitions(ControllerPro PRIVATE CP_WITH_VIGEM)
        target_link_libraries(ControllerPro PRIVATE ViGEmClient setupapi)
    endif()
else()
    message(STATUS "Not Windows: building the engine library and tests only")
endif()

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
