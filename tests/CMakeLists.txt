# NEXUSWAVE-HMI-LOCAL host tests: the hardware-independent core, built with any C++17 compiler.
# Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
cmake_minimum_required(VERSION 3.16)
project(nexuswave_hmi_local_host_tests CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra -Wpedantic -Werror)

add_executable(test_core test_core.cpp)
add_executable(test_confirm_limits test_confirm_limits.cpp)
add_executable(test_core_base_limits test_core_base_limits.cpp)

add_executable(test_chain_status test_chain_status.cpp)

add_executable(test_settings test_settings.cpp)
add_executable(test_server_api test_server_api.cpp)
add_executable(test_meters test_meters.cpp)
add_executable(test_update test_update.cpp)
add_executable(test_operator test_operator.cpp)
add_executable(test_update_safety test_update_safety.cpp)
add_executable(test_history test_history.cpp)
add_executable(test_alarm_text test_alarm_text.cpp)

enable_testing()
add_test(NAME core COMMAND test_core)
add_test(NAME confirm_limits COMMAND test_confirm_limits)
add_test(NAME core_base_limits COMMAND test_core_base_limits)
add_test(NAME chain_status COMMAND test_chain_status)
add_test(NAME settings COMMAND test_settings)
add_test(NAME server_api COMMAND test_server_api)
add_test(NAME meters COMMAND test_meters)
add_test(NAME update COMMAND test_update)
add_test(NAME operator COMMAND test_operator)
add_test(NAME update_safety COMMAND test_update_safety)
add_test(NAME history COMMAND test_history)
add_test(NAME alarm_text COMMAND test_alarm_text)

# What the screen changes of the RDS and of the power timetable.
add_executable(test_edit_api test_edit_api.cpp)
add_test(NAME edit_api COMMAND test_edit_api)

# The audio processor: its answer, which stage acts and what a change sends.
add_executable(test_processor test_processor.cpp)
add_test(NAME processor COMMAND test_processor)

# The clock: no time without a trustworthy source, and the zones.
add_executable(test_clock test_clock.cpp)
add_test(NAME clock COMMAND test_clock)

# The side menu: what it lists for what the equipment has at work, and that no page is out of reach.
add_executable(test_menu test_menu.cpp)
add_test(NAME menu COMMAND test_menu)

# The link with the computer of the server over the USB cable.
find_package(Threads REQUIRED)
add_executable(test_usb_link test_usb_link.cpp)
target_include_directories(test_usb_link PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../core")
target_link_libraries(test_usb_link PRIVATE Threads::Threads)
add_test(NAME usb_link COMMAND test_usb_link)

# The settings file of the microSD card.
add_executable(test_settings_file test_settings_file.cpp)
add_test(NAME settings_file COMMAND test_settings_file)

# The measuring points of the audio path and the listening.
add_executable(test_listen test_listen.cpp)
add_test(NAME listen COMMAND test_listen)

# Changes over the cable with no account, the RDS station, the frequency and the adjustments of the processor.
add_executable(test_cable test_cable.cpp)
add_test(NAME cable COMMAND test_cable)
