# C-Indie Engine: what every game shares. A game adds this folder and calls engine_game(): see examples/hello.
cmake_minimum_required(VERSION 3.24)
project(CindieEngine VERSION 0.1.0 LANGUAGES C)
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_EXTENSIONS ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
set(ENGINE_DIR ${CMAKE_CURRENT_SOURCE_DIR} CACHE INTERNAL "")

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/SDL EXCLUDE_FROM_ALL)

# The shaders are compiled beforehand and go inside the program. Those for Vulkan are kept already made, in shaders/vulkan: see
# tools/vulkan_shaders.py. Those for Direct3D 12 are made here, in the oldest format that it takes: it works on any card that has it.
find_package(Python3 COMPONENTS Interpreter REQUIRED)
set(GEN ${CMAKE_CURRENT_BINARY_DIR}/gen)
file(MAKE_DIRECTORY ${GEN})
file(GLOB SHADER_FILES CONFIGURE_DEPENDS shaders/*.*)
set(MADE "")
if(WIN32)
  file(GLOB KITS "C:/Program Files (x86)/Windows Kits/10/bin/10.*/x64")
  list(REVERSE KITS)
  find_program(FXC fxc PATHS ${KITS} REQUIRED)
  function(engine_shader NAME KIND FILE)
    add_custom_command(OUTPUT ${GEN}/${NAME}.h
      COMMAND ${FXC} /nologo /O3 /T ${KIND}_5_1 /E ${KIND}_main /Vn ${NAME} /Fh ${GEN}/${NAME}.h ${ENGINE_DIR}/shaders/${FILE}
      DEPENDS ${SHADER_FILES} VERBATIM)
    set(MADE ${MADE} ${GEN}/${NAME}.h PARENT_SCOPE)
  endfunction()
  engine_shader(draw_vertex vs draw.hlsl)
  engine_shader(draw_pixels ps draw.hlsl)
  engine_shader(screen_pixels ps screen.hlsl)
endif()
find_program(GLSLANG NAMES glslang glslangValidator)
if(GLSLANG)
  add_custom_command(OUTPUT ${GEN}/vulkan.stamp
    COMMAND ${Python3_EXECUTABLE} ${ENGINE_DIR}/tools/vulkan_shaders.py
    COMMAND ${CMAKE_COMMAND} -E touch ${GEN}/vulkan.stamp
    DEPENDS ${SHADER_FILES} tools/vulkan_shaders.py VERBATIM)
  list(APPEND MADE ${GEN}/vulkan.stamp)
endif()

file(GLOB_RECURSE SRC CONFIGURE_DEPENDS src/*.c)
add_library(engine STATIC ${SRC} third_party/stb/stb_vorbis.c ${MADE})
set_source_files_properties(third_party/stb/stb_vorbis.c PROPERTIES COMPILE_OPTIONS "-w;-DSTB_VORBIS_NO_STDIO;-DSTB_VORBIS_NO_PUSHDATA_API")
target_include_directories(engine PUBLIC src PRIVATE ${GEN} shaders/vulkan third_party/stb)
target_compile_options(engine PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers)
target_link_libraries(engine PUBLIC SDL3::SDL3-static)
if(NOT WIN32)
  target_link_libraries(engine PUBLIC m)
endif()

add_executable(pack tools/pack.c src/platform/pack.c)
target_include_directories(pack PRIVATE src)
if(MINGW)
  target_link_options(pack PRIVATE -static)
endif()

# engine_game(NAME ASSETS folder SOURCES a.c b.c): a program, with its files closed in assets/data.pak next to it.
# What is in open/ inside that folder is copied as it is, for what a licence asks to leave readable.
function(engine_game NAME)
  cmake_parse_arguments(G "" "ASSETS" "SOURCES" ${ARGN})
  get_filename_component(FROM ${G_ASSETS} ABSOLUTE)
  set(OUT ${CMAKE_CURRENT_BINARY_DIR}/${NAME})
  add_executable(${NAME} WIN32 ${G_SOURCES})
  target_link_libraries(${NAME} PRIVATE engine)
  target_link_options(${NAME} PRIVATE $<$<CONFIG:Release>:-s>) # without what is only for a debugger, it takes less
  target_compile_options(${NAME} PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers)
  set_target_properties(${NAME} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${OUT})
  if(MINGW)
    target_link_options(${NAME} PRIVATE -static)
  endif()
  file(GLOB_RECURSE FILES RELATIVE ${FROM} CONFIGURE_DEPENDS ${FROM}/*)
  set(OPEN ${FILES})
  list(FILTER OPEN INCLUDE REGEX "^open/")
  list(FILTER FILES EXCLUDE REGEX "^open/")
  set(WHOLE ${FILES})
  list(TRANSFORM WHOLE PREPEND ${FROM}/)
  add_custom_command(OUTPUT ${OUT}/assets/data.pak
    COMMAND ${CMAKE_COMMAND} -E make_directory ${OUT}/assets
    COMMAND pack ${OUT}/assets/data.pak ${FROM} ${FILES}
    DEPENDS pack ${WHOLE} VERBATIM)
  set(COPIES "")
  foreach(F ${OPEN})
    add_custom_command(OUTPUT ${OUT}/assets/${F}
      COMMAND ${CMAKE_COMMAND} -E copy ${FROM}/${F} ${OUT}/assets/${F}
      DEPENDS ${FROM}/${F} VERBATIM)
    list(APPEND COPIES ${OUT}/assets/${F})
  endforeach()
  add_custom_target(${NAME}_assets ALL DEPENDS ${OUT}/assets/data.pak ${COPIES})
  add_dependencies(${NAME} ${NAME}_assets)
endfunction()

if(PROJECT_IS_TOP_LEVEL) # when a game uses the engine, neither the example nor the tests get in its way
  add_subdirectory(examples/hello)
  add_subdirectory(examples/effects)
  add_subdirectory(examples/music)
  enable_testing()
  foreach(T chance touch pack score)
    add_executable(${T}_test tests/${T}_test.c)
    target_include_directories(${T}_test PRIVATE src tests)
    target_compile_options(${T}_test PRIVATE -Wall -Wextra -Werror)
    if(MINGW)
      target_link_options(${T}_test PRIVATE -static)
    elseif(NOT WIN32)
      target_link_libraries(${T}_test PRIVATE m)
    endif()
    add_test(NAME ${T} COMMAND ${T}_test WORKING_DIRECTORY ${ENGINE_DIR})
  endforeach()
  target_sources(touch_test PRIVATE src/base/touch_rules.c)
  target_sources(pack_test PRIVATE src/platform/pack.c)
  target_sources(score_test PRIVATE src/audio/score.c)
  add_test(NAME layers COMMAND ${Python3_EXECUTABLE} ${ENGINE_DIR}/tools/layers.py)
  add_test(NAME shaders COMMAND ${Python3_EXECUTABLE} ${ENGINE_DIR}/tools/vulkan_shaders.py check)
  if(WIN32 OR DEFINED ENV{DISPLAY} OR DEFINED ENV{WAYLAND_DISPLAY}) # it opens a game, and for that there has to be a screen
    add_test(NAME mcp COMMAND ${Python3_EXECUTABLE} ${ENGINE_DIR}/tests/mcp_test.py)
    set_tests_properties(mcp PROPERTIES ENVIRONMENT CINDIE_BUILD=${CMAKE_CURRENT_BINARY_DIR})
  endif()
endif()
