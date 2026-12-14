cmake_minimum_required(VERSION 3.21)

project(StayAwake LANGUAGES CXX RC)

if(NOT WIN32)
    message(FATAL_ERROR "StayAwake is a Windows-only application; use the MinGW cross toolchain on macOS.")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(StayAwake WIN32
    src/main.cpp
    src/tray.cpp
    src/keepawake.cpp
    src/app.rc
)

target_include_directories(StayAwake PRIVATE src)
target_compile_definitions(StayAwake PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(StayAwake PRIVATE user32 shell32)

if(MSVC)
    set_property(TARGET StayAwake PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    target_compile_options(StayAwake PRIVATE /O1 /GS- /Gy /W4 /permissive-)
    target_link_options(StayAwake PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO)
elseif(MINGW)
    target_compile_options(StayAwake PRIVATE
        -Os
        -Wall
        -Wextra
        -Wpedantic
        -ffunction-sections
        -fdata-sections
        -fno-exceptions
        -fno-rtti
    )
    target_link_options(StayAwake PRIVATE
        -municode
        -mwindows
        -s
        -static
        -Wl,--gc-sections
    )
else()
    message(FATAL_ERROR "Use MSVC on Windows or the MinGW-w64 toolchain.")
endif()