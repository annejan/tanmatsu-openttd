# SPDX-FileCopyrightText: 2024 Nicolai Electronics
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: CC0-1.0
cmake_minimum_required(VERSION 3.10)
set(EXTRA_COMPONENT_DIRS ${CMAKE_CURRENT_LIST_DIR}/port-kit/components)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(application)

# The engine (components/openttd/CMakeLists.txt): linked after the app,
# against its symbols, to build/<device>/openttd.plg. The app keeps what the
# engine uses (plugin_externs.rsp), so it is linked after the engine's
# library is compiled.
idf_build_get_property(exe EXECUTABLE)
idf_build_get_property(python PYTHON)
get_property(externs GLOBAL PROPERTY OTTD_PLUGIN_EXTERNS)
get_property(plugin_dir GLOBAL PROPERTY OTTD_PLUGIN_DIR)
add_dependencies(${exe} ottd_plugin_externs)
set_property(TARGET ${exe} APPEND PROPERTY LINK_DEPENDS ${externs})
target_link_options(${exe} PRIVATE "-Wl,@${externs}")
get_filename_component(tool_dir ${CMAKE_C_COMPILER} DIRECTORY)
set(out ${CMAKE_BINARY_DIR}/openttd.plg)
add_custom_command(OUTPUT ${out}
    COMMAND ${python} ${plugin_dir}/link_plugin.py --app $<TARGET_FILE:${exe}>
        --lib $<TARGET_FILE:ottd_engine> --head $<TARGET_OBJECTS:ottd_plugin_head>
        --lds ${plugin_dir}/plugin.ld --out ${out} --cc ${CMAKE_C_COMPILER}
        --nm ${tool_dir}/riscv32-esp-elf-nm --objcopy ${tool_dir}/riscv32-esp-elf-objcopy
    DEPENDS ${exe} ottd_engine ottd_plugin_head ${plugin_dir}/link_plugin.py ${plugin_dir}/plugin.ld
    COMMENT "Linking the engine plugin"
    VERBATIM)
add_custom_target(ottd_plugin ALL DEPENDS ${out})
