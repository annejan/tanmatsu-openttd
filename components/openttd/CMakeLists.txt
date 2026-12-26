# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-2.0-only
#
# OpenTTD 1.0.5 for the Tanmatsu, in two parts.
#
# The app part (port/app) is this ESP-IDF component: the picture, the input,
# the start screens and the loader of the engine.
#
# The engine (OpenTTD/, an unchanged git submodule, and port/plugin) is about
# 1.6 MB of code. With the app that is more than the badge's AppFS often has
# free, so it is a static library here, which the main project's
# CMakeLists.txt links after the app, against the app's symbols, to
# build/<device>/openttd.plg (plugin/link_plugin.py). The app loads that file
# from the SD card into PSRAM and runs it there (port/app/ottd_plugin.c). The
# app must keep every function that the engine calls: plugin_externs.rsp
# lists them for the app's link.
set(requires esp_timer esp_app_format esp_mm esp_psram esp_rom fatfs badge-bsp dbopl
    tpk_display tpk_audio tpk_sdlog tpk_crashlog tpk_badge_hid tpk_profiler tpk_heartbeat)

# ESP-IDF reads this file twice; the first pass must make nothing.
if(CMAKE_BUILD_EARLY_EXPANSION)
    idf_component_register(INCLUDE_DIRS port PRIV_REQUIRES ${requires})
    return()
endif()

# Code, data and .bss of the engine. link_plugin.py says the size and stops
# when it does not fit.
# ON: the computer players (Squirrel, 0.43 MB of code, and megabytes of heap
# for each of them).
option(OTTD_AI "Build the AI" OFF)
# Size of the PSRAM area that holds the engine: code, data and .bss.
# link_plugin.py prints what the engine needs.
if(OTTD_AI)
    set(OTTD_PLUGIN_AREA_KB 3584)
else()
    set(OTTD_PLUGIN_AREA_KB 2560)
endif()
file(GLOB app_srcs CONFIGURE_DEPENDS port/app/*.c)
idf_component_register(
    SRCS ${app_srcs}
    INCLUDE_DIRS port
    PRIV_INCLUDE_DIRS plugin
    PRIV_REQUIRES ${requires}
)
target_compile_definitions(${COMPONENT_LIB} PRIVATE OTTD_PLUGIN_AREA_KB=${OTTD_PLUGIN_AREA_KB})
if(OTTD_RELEASE)
    target_compile_definitions(${COMPONENT_LIB} PUBLIC OTTD_RELEASE=1)
endif()
if(OTTD_GAME_FOLDER)
    target_compile_definitions(${COMPONENT_LIB} PUBLIC OTTD_FOLDER="${OTTD_GAME_FOLDER}")
endif()
# exit() goes back to the launcher (port/app/ottd_app.c).
target_link_libraries(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=exit")

# ---- The engine ----
set(HERE ${CMAKE_CURRENT_LIST_DIR})
set(UP ${HERE}/OpenTTD)
set(GEN ${CMAKE_CURRENT_BINARY_DIR}/gen)
if(NOT EXISTS ${UP}/src/openttd.cpp OR NOT EXISTS ${HERE}/zlib/zlib.h)
    message(FATAL_ERROR "OpenTTD or zlib is missing. Run: git submodule update --init")
endif()
idf_build_get_property(python PYTHON)
# What OpenTTD's own build makes first: the string numbers, english.lng, the
# version. With the compiler of this machine.
execute_process(COMMAND ${HERE}/tools/gen_engine.sh ${UP} ${GEN} RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "gen_engine.sh failed")
endif()
set(ai_arg "")
if(OTTD_AI)
    set(ai_arg AI)
endif()
execute_process(COMMAND ${python} ${HERE}/tools/engine_sources.py ${UP} ${ai_arg}
    OUTPUT_VARIABLE eng_list RESULT_VARIABLE rc OUTPUT_STRIP_TRAILING_WHITESPACE)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "engine_sources.py failed")
endif()
string(REPLACE "\n" ";" eng_srcs "${eng_list}")
# The panel's picture is 8 bits a pixel.
list(FILTER eng_srcs EXCLUDE REGEX "/blitter/32bpp")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${HERE}/tools/engine_sources.py ${HERE}/tools/gen_engine.sh
    ${UP}/source.list)

file(GLOB plugin_srcs CONFIGURE_DEPENDS port/plugin/*.cpp)
set(zlib_srcs adler32.c crc32.c deflate.c inffast.c inflate.c inftrees.c trees.c zutil.c compress.c uncompr.c)
list(TRANSFORM zlib_srcs PREPEND ${HERE}/zlib/)

add_library(ottd_engine STATIC EXCLUDE_FROM_ALL ${eng_srcs} ${GEN}/rev.cpp ${plugin_srcs} ${zlib_srcs})
target_include_directories(ottd_engine PRIVATE ${UP}/src ${GEN} ${HERE}/port ${HERE}/port/plugin ${HERE}/zlib)
# A release build does not read a test script.
if(OTTD_RELEASE)
    set_source_files_properties(${HERE}/port/plugin/tanmatsu_script.cpp PROPERTIES COMPILE_DEFINITIONS OTTD_RELEASE=1)
endif()
target_compile_definitions(ottd_engine PRIVATE UNIX NO_THREADS WITH_ZLIB NDEBUG _GNU_SOURCE
    "GLOBAL_DATA_DIR=ottd_host_dir()")
if(OTTD_AI)
    target_compile_definitions(ottd_engine PRIVATE ENABLE_AI)
    target_include_directories(ottd_engine PRIVATE ${UP}/src/3rdparty/squirrel/include ${UP}/src/script/api)
endif()
# -O2 and not -Os: the engine is on the card and runs from PSRAM, so its size
# is not the app partition's. At -Os the map's accessors (GetTileType,
# TileHeight) were calls with __riscv_save and __riscv_restore around them: a
# busy 256x256 game was 17 ms a tick.
# The engine is C++ of 2010. int32_t is "long" on this compiler; the engine's
# overloads expect "int". The headers that newer compilers no longer include
# by themselves, and the calls that go to the app, are in ottd_prefix.h.
target_compile_options(ottd_engine PRIVATE -w -O2 -mno-save-restore -fno-strict-aliasing -fno-strict-overflow
    "SHELL:-include ${HERE}/port/plugin/ottd_prefix.h" "SHELL:-include ${HERE}/port/ottd_host.h"
    "$<$<COMPILE_LANGUAGE:CXX>:SHELL:-std=gnu++98 -fpermissive -fno-lifetime-dse -fno-delete-null-pointer-checks -fno-aggressive-loop-optimizations -U__UINT32_TYPE__ \"-D__UINT32_TYPE__=unsigned int\" -U__INT32_TYPE__ -D__INT32_TYPE__=int>")
set_source_files_properties(${UP}/src/debug.cpp PROPERTIES COMPILE_FLAGS "-include ${HERE}/port/plugin/ottd_debug_prefix.h")

add_library(ottd_plugin_head OBJECT EXCLUDE_FROM_ALL plugin/plugin_head.c)
target_include_directories(ottd_plugin_head PRIVATE plugin)

get_filename_component(tool_dir ${CMAKE_C_COMPILER} DIRECTORY)
set(externs ${CMAKE_CURRENT_BINARY_DIR}/plugin_externs.rsp)
add_custom_command(OUTPUT ${externs}
    COMMAND ${python} ${HERE}/plugin/plugin_externs.py --nm ${tool_dir}/riscv32-esp-elf-nm --out ${externs}
        $<TARGET_FILE:ottd_engine>
    DEPENDS ${HERE}/plugin/plugin_externs.py ottd_engine
    COMMENT "Listing what the engine uses from the app"
    VERBATIM)
add_custom_target(ottd_plugin_externs DEPENDS ${externs})

# For the main project's CMakeLists.txt
set_property(GLOBAL PROPERTY OTTD_PLUGIN_EXTERNS ${externs})
set_property(GLOBAL PROPERTY OTTD_PLUGIN_DIR ${HERE}/plugin)
set_property(GLOBAL PROPERTY OTTD_GEN_DIR ${GEN})
