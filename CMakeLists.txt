# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.24)
project(nfs_classics_pc C CXX)
if(WIN32)
  enable_language(RC)
endif()

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_CXX_STANDARD 17)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

find_package(SDL3 REQUIRED CONFIG)
find_program(GLSLANG_VALIDATOR glslangValidator HINTS /opt/homebrew/bin REQUIRED)
find_path(VULKAN_HEADERS vulkan/vulkan.h HINTS /opt/homebrew/include REQUIRED)

# The host: SDL3 window and input, Vulkan (MoltenVK, loaded at run time: nothing links against it) with post effects,
# the kit's settings overlay (Dear ImGui). Shaders: GLSL to SPIR-V C arrays at build time; the overlay's font as a C
# include.
set(HOST_DIR ${CMAKE_SOURCE_DIR}/runtime/host)
set(OVERLAY_DIR ${CMAKE_SOURCE_DIR}/overlay)
set(IMGUI_DIR ${OVERLAY_DIR}/third_party/imgui)
set(GEN_DIR ${CMAKE_BINARY_DIR}/generated)
file(MAKE_DIRECTORY ${GEN_DIR})
file(READ ${OVERLAY_DIR}/fonts/Roboto-Medium.ttf OVERLAY_FONT_HEX HEX)
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," OVERLAY_FONT_BYTES "${OVERLAY_FONT_HEX}")
file(WRITE ${GEN_DIR}/overlay_font.inc "${OVERLAY_FONT_BYTES}\n")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${OVERLAY_DIR}/fonts/Roboto-Medium.ttf)
set(SHADER_HEADERS "")
foreach(p host/shaders/quad.vert host/shaders/post_scale.frag host/shaders/post_bloom_down.frag
          host/shaders/post_bloom_up.frag host/shaders/post_final.frag host/shaders/post_fxaa.frag
          glide/shaders/glide_tri.vert glide/shaders/glide_tri.frag glide/shaders/glide_resolve.frag
          host/shaders/rows.vert host/shaders/rows.frag host/shaders/rows_compose.frag)
  get_filename_component(s ${p} NAME)
  string(REGEX REPLACE "[.]vert$" "_vert" n ${s})
  string(REGEX REPLACE "[.]frag$" "" n ${n})
  add_custom_command(OUTPUT ${GEN_DIR}/${n}.h
    COMMAND ${GLSLANG_VALIDATOR} -V --vn ${n} -o ${GEN_DIR}/${n}.h ${CMAKE_SOURCE_DIR}/runtime/${p}
    DEPENDS ${CMAKE_SOURCE_DIR}/runtime/${p} VERBATIM)
  list(APPEND SHADER_HEADERS ${GEN_DIR}/${n}.h)
endforeach()
add_custom_target(host_shaders DEPENDS ${SHADER_HEADERS})
file(STRINGS ${CMAKE_SOURCE_DIR}/VERSION PORT_VERSION LIMIT_COUNT 1)
execute_process(COMMAND git -C ${CMAKE_SOURCE_DIR} rev-parse --short HEAD OUTPUT_VARIABLE PORT_COMMIT
                OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(NOT PORT_COMMIT)
  set(PORT_COMMIT "local")
endif()

# The x86 runtime, the Win32 layer and the host (no game code).
add_library(pc_runtime STATIC
  runtime/x86/x86_rt.c
  runtime/win32/core.c runtime/win32/kernel32.c runtime/win32/user32.c runtime/win32/ddraw.c
  runtime/win32/dsound.c runtime/win32/winmm.c runtime/win32/stubs.c
  runtime/win32/win9x_more.c runtime/win32/win9x_crt.c runtime/win32/dinput.c runtime/glide/glide.c runtime/glide/glide_raster.c
  runtime/glide/glide_vk.cpp
  runtime/win32/module.c runtime/win32/version.c
  runtime/host/host.cpp runtime/host/host_vk.cpp runtime/host/rows_vk.cpp
  ${OVERLAY_DIR}/core-vulkan/overlay_core.cpp ${OVERLAY_DIR}/core-vulkan/overlay_vk.cpp
  ${IMGUI_DIR}/imgui.cpp ${IMGUI_DIR}/imgui_draw.cpp ${IMGUI_DIR}/imgui_tables.cpp ${IMGUI_DIR}/imgui_widgets.cpp
  ${IMGUI_DIR}/backends/imgui_impl_vulkan.cpp)
if(WIN32)
  file(GLOB COMPAT_DEFAULTS runtime/compat/defaults/*.c)
  target_sources(pc_runtime PRIVATE runtime/compat/win_compat.c ${COMPAT_DEFAULTS})
  target_include_directories(pc_runtime PUBLIC runtime/compat/include)
  target_compile_options(pc_runtime PUBLIC "$<$<COMPILE_LANGUAGE:C,CXX>:-include;${CMAKE_SOURCE_DIR}/runtime/compat/win_compat.h>")
  target_compile_definitions(pc_runtime PUBLIC __USE_MINGW_ANSI_STDIO=1 _FILE_OFFSET_BITS=64 _CRT_RAND_S)
endif()
add_dependencies(pc_runtime host_shaders)
target_include_directories(pc_runtime PUBLIC runtime/x86 ${OVERLAY_DIR}
  PRIVATE ${OVERLAY_DIR}/core-vulkan ${IMGUI_DIR} ${IMGUI_DIR}/backends ${GEN_DIR} ${VULKAN_HEADERS})
target_compile_definitions(pc_runtime PRIVATE IMGUI_IMPL_VULKAN_NO_PROTOTYPES
  NFSPC_PORT_VERSION="${PORT_VERSION}" NFSPC_PORT_COMMIT="${PORT_COMMIT}")
if(WIN32)
  target_link_libraries(pc_runtime PUBLIC SDL3::SDL3 winmm shell32)
else()
  target_link_libraries(pc_runtime PUBLIC SDL3::SDL3 objc "-framework Foundation")
endif()
target_compile_options(pc_runtime PRIVATE -Wall -Wextra)
set_source_files_properties(${IMGUI_DIR}/imgui.cpp ${IMGUI_DIR}/imgui_draw.cpp ${IMGUI_DIR}/imgui_tables.cpp
  ${IMGUI_DIR}/imgui_widgets.cpp ${IMGUI_DIR}/backends/imgui_impl_vulkan.cpp ${OVERLAY_DIR}/core-vulkan/overlay_core.cpp
  ${OVERLAY_DIR}/core-vulkan/overlay_vk.cpp PROPERTIES COMPILE_OPTIONS -w)
# Vulkan structs are written { VK_STRUCTURE_TYPE_... } with the rest zero: that idiom is not a mistake here.
set_source_files_properties(runtime/host/host_vk.cpp runtime/host/rows_vk.cpp runtime/glide/glide_vk.cpp PROPERTIES COMPILE_OPTIONS -Wno-missing-field-initializers)

# The lifted game: NFSPC_GEN is the recompiler's output folder (rec_*.c, rec_table.c), generated from the player's
# own executable and never committed.
set(NFSPC_GEN "" CACHE PATH "folder with the recompiler output")
set(NFSPC_GAME "nfs1" CACHE STRING "game id")
set(NFSPC_GAME_DEFS "" CACHE STRING "the variant's definitions for the game's own files (game.json \"variants\" \"define\")")
if(NFSPC_GEN)
  file(GLOB GEN_SRC ${NFSPC_GEN}/rec_*.c ${NFSPC_GEN}/mod_*/*.c)
  if(WIN32)
    file(GLOB GEN_HOOKS ${NFSPC_GEN}/hook_*.c)
    list(APPEND GEN_SRC ${GEN_HOOKS})
  endif()
  add_library(game_rec STATIC ${GEN_SRC})
  file(GLOB GEN_MODS LIST_DIRECTORIES true ${NFSPC_GEN}/mod_*)
  target_include_directories(game_rec PRIVATE runtime/x86 ${NFSPC_GEN} ${GEN_MODS})
  target_compile_options(game_rec PRIVATE -O1 -w)
  file(GLOB GAME_SRC games/${NFSPC_GAME}/*.c)
  add_executable(${NFSPC_GAME} runtime/win32/main.c ${GAME_SRC})
  target_link_libraries(${NFSPC_GAME} PRIVATE game_rec pc_runtime)
  if(WIN32)
    target_sources(${NFSPC_GAME} PRIVATE windows/app.rc)
    set_target_properties(${NFSPC_GAME} PROPERTIES WIN32_EXECUTABLE ON)
    target_link_options(${NFSPC_GAME} PRIVATE -static)     # libgcc, libstdc++, winpthread: only SDL3.dll goes beside it
  endif()
  if(NFSPC_GAME_DEFS)
    target_compile_definitions(${NFSPC_GAME} PRIVATE ${NFSPC_GAME_DEFS})
  endif()
endif()
