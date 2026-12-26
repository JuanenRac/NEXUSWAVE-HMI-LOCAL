# NEXUSWAVE-HMI-LOCAL main component: the board, the screen and the start. It names no requirement, so that it sees every component and the managed ones.
# Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
file(GLOB NW_FONTS "${CMAKE_CURRENT_LIST_DIR}/fonts/*.c")
idf_component_register(SRCS "app_main.cpp" "board.c" "ota.cpp" "sd_card.cpp" "sdmmc_share.c" "speaker.c" "ui.cpp" "upload_server.cpp" ${NW_FONTS}
                       INCLUDE_DIRS "." "../core" "../core/base")
# LVGL calls these of board.c (CONFIG_LV_USE_CUSTOM_MALLOC): the linker has to take them before it looks for them
target_link_libraries(${COMPONENT_LIB} INTERFACE "-u lv_mem_init")
# the microSD card and the link to the ESP32-C6 share the SDMMC controller: their transfers go through one lock (main/sdmmc_share.c)
target_link_libraries(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=eh_host_port_sdio_card_init" "-Wl,--wrap=eh_host_port_sdio_read_reg" "-Wl,--wrap=eh_host_port_sdio_write_reg"
                      "-Wl,--wrap=eh_host_port_sdio_read_block" "-Wl,--wrap=eh_host_port_sdio_write_block" "-Wl,--wrap=sdmmc_read_sectors" "-Wl,--wrap=sdmmc_write_sectors")

# the pictures of the start screen, written as C from main/splash/*.png
idf_build_get_property(python PYTHON)
set(NW_ART "${CMAKE_CURRENT_BINARY_DIR}/splash_art.c")
file(GLOB NW_PICTURES "${CMAKE_CURRENT_LIST_DIR}/splash/*.png")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${NW_PICTURES})
execute_process(COMMAND ${python} "${CMAKE_CURRENT_LIST_DIR}/../tools/embed_splash.py" "${NW_ART}" RESULT_VARIABLE made)
if(NOT made EQUAL 0)
    message(FATAL_ERROR "tools/embed_splash.py failed")
endif()
target_sources(${COMPONENT_LIB} PRIVATE "${NW_ART}")
target_include_directories(${COMPONENT_LIB} PRIVATE "${CMAKE_CURRENT_LIST_DIR}/splash")
