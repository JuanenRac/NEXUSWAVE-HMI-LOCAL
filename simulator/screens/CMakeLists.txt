# NEXUSWAVE-HMI-LOCAL screen simulator: main/ui.cpp (the real screen, LVGL 9) built for a computer, fed with made-up data, one picture per page, language and theme.
# Built only by the workflow screens.yml; the firmware build does not know this folder. Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
cmake_minimum_required(VERSION 3.16)
project(nexuswave_hmi_screens C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)

include(FetchContent)
set(LV_CONF_PATH "${CMAKE_CURRENT_SOURCE_DIR}/lv_conf.h" CACHE STRING "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
# the version the firmware asks for (main/idf_component.yml)
FetchContent_Declare(lvgl GIT_REPOSITORY https://github.com/lvgl/lvgl.git GIT_TAG v9.3.0 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(lvgl)

set(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../..")
file(GLOB FONTS "${ROOT}/main/fonts/*.c")
# the pictures of the start screen, written as C from main/splash/*.png
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(ART "${CMAKE_CURRENT_BINARY_DIR}/splash_art.c")
execute_process(COMMAND ${Python3_EXECUTABLE} "${ROOT}/tools/embed_splash.py" "${ART}" COMMAND_ERROR_IS_FATAL ANY)
add_executable(nexuswave_screens main.cpp "${ROOT}/main/ui.cpp" ${FONTS} "${ART}")
target_include_directories(nexuswave_screens PRIVATE "${ROOT}/main/splash")
target_include_directories(nexuswave_screens PRIVATE "${ROOT}/main" "${ROOT}/core" "${ROOT}/core/base")
target_compile_options(nexuswave_screens PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-Wall -Wextra -Werror>)
target_compile_definitions(nexuswave_screens PRIVATE LV_CONF_PATH="${CMAKE_CURRENT_SOURCE_DIR}/lv_conf.h")
target_link_libraries(nexuswave_screens PRIVATE lvgl m)
