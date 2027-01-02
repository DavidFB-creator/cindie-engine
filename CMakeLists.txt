# C-Indie Engine: what every game shares. A game adds this folder and calls engine_game(): see examples/hello.
cmake_minimum_required(VERSION 3.24)
project(CindieEngine VERSION 0.1.0 LANGUAGES C)
if(WIN32)
  enable_language(RC) # for the icon of the programs
endif()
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
      COMMAND ${FXC} /nologo /WX /O3 /T ${KIND}_5_1 /E ${KIND}_main /Vn ${NAME} /Fh ${GEN}/${NAME}.h ${ENGINE_DIR}/shaders/${FILE}
      DEPENDS ${SHADER_FILES} VERBATIM)
    set(MADE ${MADE} ${GEN}/${NAME}.h PARENT_SCOPE)
  endfunction()
  engine_shader(draw_vertex vs draw.hlsl)
  engine_shader(draw_pixels ps draw.hlsl)
  engine_shader(screen_pixels ps screen.hlsl)
endif()
if(APPLE) # Metal takes them as a text, and compiles them itself: they only have to be all in one
  foreach(NAME draw screen)
    add_custom_command(OUTPUT ${GEN}/${NAME}_metal.h
      COMMAND ${Python3_EXECUTABLE} ${ENGINE_DIR}/tools/metal_shaders.py ${NAME}.metal ${NAME}_metal ${GEN}/${NAME}_metal.h
      DEPENDS ${SHADER_FILES} tools/metal_shaders.py VERBATIM)
    list(APPEND MADE ${GEN}/${NAME}_metal.h)
  endforeach()
endif()
find_program(GLSLANG NAMES glslang glslangValidator)
if(GLSLANG)
  add_custom_command(OUTPUT ${GEN}/vulkan.stamp
    COMMAND ${Python3_EXECUTABLE} ${ENGINE_DIR}/tools/vulkan_shaders.py
    COMMAND ${CMAKE_COMMAND} -E touch ${GEN}/vulkan.stamp
    DEPENDS ${SHADER_FILES} tools/vulkan_shaders.py VERBATIM)
  list(APPEND MADE ${GEN}/vulkan.stamp)
endif()

# How each alphabet is written. It is C++, but without anything of its library: it is compiled as one more file, and a game is still linked as C.
add_library(harfbuzz OBJECT third_party/harfbuzz/src/harfbuzz.cc)
set_source_files_properties(third_party/harfbuzz/src/harfbuzz.cc PROPERTIES LANGUAGE C COMPILE_OPTIONS "-x;c++;-std=c++17;-fno-exceptions;-fno-rtti;-fno-threadsafe-statics;-w;-Os")
set_target_properties(harfbuzz PROPERTIES C_STANDARD_REQUIRED OFF)
target_compile_definitions(harfbuzz PRIVATE HB_LEAN HB_NO_MT HB_OPTIMIZE_SIZE)
target_compile_options(harfbuzz PRIVATE -ffunction-sections -fdata-sections)

file(GLOB_RECURSE SRC CONFIGURE_DEPENDS src/*.c)
add_library(engine STATIC ${SRC} third_party/stb/stb_vorbis.c $<TARGET_OBJECTS:harfbuzz> ${MADE})
set_source_files_properties(third_party/stb/stb_vorbis.c PROPERTIES COMPILE_OPTIONS "-w;-DSTB_VORBIS_NO_STDIO;-DSTB_VORBIS_NO_PUSHDATA_API")
target_include_directories(engine PUBLIC src PRIVATE ${GEN} shaders/vulkan third_party/stb third_party/harfbuzz/src)
target_compile_options(engine PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers)
target_link_libraries(engine PUBLIC SDL3::SDL3-static)
if(NOT WIN32)
  target_link_libraries(engine PUBLIC m)
endif()

if(NOT ANDROID AND NOT IOS) # there, the files of the game are those that were already made for this computer
  add_executable(pack tools/pack.c src/platform/pack.c)
  target_include_directories(pack PRIVATE src)
  if(MINGW)
    target_link_options(pack PRIVATE -static)
  endif()
endif()

# What only some games need: see each one. A game that does not ask for it does not have it.
add_subdirectory(modules/online)
add_subdirectory(modules/phones)
add_subdirectory(modules/physics)
add_subdirectory(modules/space)

# The effects of a game, which are those of shaders/draw.h with its file inside: for Direct3D 12 here, and for Vulkan next to the file.
function(engine_effects NAME FILE)
  get_filename_component(FILE ${FILE} ABSOLUTE)
  set(OUT ${CMAKE_CURRENT_BINARY_DIR}/${NAME}_effects)
  file(MAKE_DIRECTORY ${OUT})
  set(MADE_HERE "")
  if(WIN32)
    add_custom_command(OUTPUT ${OUT}/own_direct3d.h
      COMMAND ${CMAKE_COMMAND} -E copy ${FILE} ${OUT}/own_effects.h
      COMMAND ${FXC} /nologo /O3 /T ps_5_1 /E ps_main /D OWN /I ${OUT} /Vn own_direct3d /Fh ${OUT}/own_direct3d.h ${ENGINE_DIR}/shaders/draw.hlsl
      DEPENDS ${FILE} ${SHADER_FILES} VERBATIM)
    set(MADE_HERE ${OUT}/own_direct3d.h)
  endif()
  if(APPLE)
    add_custom_command(OUTPUT ${OUT}/own_metal.h
      COMMAND ${Python3_EXECUTABLE} ${ENGINE_DIR}/tools/metal_shaders.py draw.metal own_metal ${OUT}/own_metal.h ${FILE}
      DEPENDS ${FILE} ${SHADER_FILES} ${ENGINE_DIR}/tools/metal_shaders.py VERBATIM)
    set(MADE_HERE ${OUT}/own_metal.h)
  endif()
  add_custom_command(OUTPUT ${OUT}/vulkan.stamp BYPRODUCTS ${FILE}.vulkan.h
    COMMAND ${Python3_EXECUTABLE} ${ENGINE_DIR}/tools/vulkan_shaders.py own ${FILE}
    COMMAND ${CMAKE_COMMAND} -E touch ${OUT}/vulkan.stamp
    DEPENDS ${FILE} ${SHADER_FILES} ${ENGINE_DIR}/tools/vulkan_shaders.py VERBATIM)
  file(WRITE ${OUT}/made.c "#include \"graphics/gfx.h\"\n#ifdef _WIN32\ntypedef unsigned char BYTE;\n#include \"own_direct3d.h\"\n#define FOR_DIRECT3D own_direct3d, sizeof own_direct3d\n#else\n#define FOR_DIRECT3D NULL, 0\n#endif\n#ifdef __APPLE__\n#include \"own_metal.h\"\n#define FOR_METAL own_metal, sizeof own_metal\n#else\n#define FOR_METAL NULL, 0\n#endif\n#include \"${FILE}.vulkan.h\"\nconst GfxEffects own_effects = {FOR_DIRECT3D, sizeof own_vulkan > 4 ? own_vulkan : NULL, sizeof own_vulkan, FOR_METAL};\n")
  target_sources(${NAME} PRIVATE ${OUT}/made.c ${MADE_HERE} ${OUT}/vulkan.stamp)
  target_include_directories(${NAME} PRIVATE ${OUT})
  set_source_files_properties(${OUT}/made.c PROPERTIES OBJECT_DEPENDS "${MADE_HERE};${OUT}/vulkan.stamp")
endfunction()

# engine_game(NAME ASSETS folder SOURCES a.c b.c ICON a.ico EFFECTS effects.h MODULES online): a program, with its files closed in assets/data.pak next to it.
# What is in open/ inside that folder is copied as it is, for what a licence asks to leave readable.
function(engine_game NAME)
  cmake_parse_arguments(G "" "ASSETS;ICON;EFFECTS" "SOURCES;MODULES" ${ARGN})
  get_filename_component(FROM ${G_ASSETS} ABSOLUTE)
  set(OUT ${CMAKE_CURRENT_BINARY_DIR}/${NAME})
  if(ANDROID) # a library, which its activity opens
    add_library(${NAME} SHARED ${G_SOURCES})
    set_target_properties(${NAME} PROPERTIES OUTPUT_NAME main LIBRARY_OUTPUT_DIRECTORY ${OUT})
    target_compile_definitions(${NAME} PRIVATE main=SDL_main)
    target_link_options(${NAME} PRIVATE -Wl,-u,JNI_OnLoad -Wl,-z,max-page-size=16384)
    target_link_libraries(${NAME} PRIVATE c++_static c++abi) # a part of SDL, the one of the gamepads, is in C++
  elseif(IOS)
    add_executable(${NAME} ${G_SOURCES} ${ENGINE_DIR}/tools/ios/main.c)
    target_compile_definitions(${NAME} PRIVATE main=SDL_main)
  else()
    add_executable(${NAME} WIN32 ${G_SOURCES})
  endif()
  target_link_libraries(${NAME} PRIVATE engine)
  foreach(MODULE ${G_MODULES})
    target_link_libraries(${NAME} PRIVATE engine_${MODULE})
  endforeach()
  if(WIN32) # its icon, and what Windows says of it in its properties
    set(ICON "")
    if(G_ICON)
      get_filename_component(ICON ${G_ICON} ABSOLUTE)
      set(ICON "1 ICON \"${ICON}\"\n")
    endif()
    string(REPLACE "." "," NUMBERS "${PROJECT_VERSION}.0.0.0")
    string(REGEX MATCH "^[0-9]+,[0-9]+,[0-9]+,[0-9]+" NUMBERS "${NUMBERS}")
    file(GENERATE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/${NAME}.rc CONTENT "#pragma code_page(65001)
${ICON}1 VERSIONINFO
FILEVERSION ${NUMBERS}
PRODUCTVERSION ${NUMBERS}
BEGIN
  BLOCK \"StringFileInfo\"
  BEGIN
    BLOCK \"040904b0\"
    BEGIN
      VALUE \"FileDescription\", \"${NAME}\"
      VALUE \"ProductName\", \"${NAME}\"
      VALUE \"FileVersion\", \"${PROJECT_VERSION}\"
      VALUE \"ProductVersion\", \"${PROJECT_VERSION}\"
    END
  END
  BLOCK \"VarFileInfo\"
  BEGIN
    VALUE \"Translation\", 0x409, 1200
  END
END
")
    target_sources(${NAME} PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/${NAME}.rc)
  endif()
  if(G_EFFECTS)
    engine_effects(${NAME} ${G_EFFECTS})
  endif()
  target_link_options(${NAME} PRIVATE $<$<CONFIG:Release>:$<IF:$<BOOL:${APPLE}>,-Wl$<COMMA>-S$<COMMA>-x,-s>>) # without what is only for a debugger, it takes less
  target_compile_options(${NAME} PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers)
  set_target_properties(${NAME} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${OUT})
  if(MINGW)
    target_link_options(${NAME} PRIVATE -static)
  endif()
  if(ANDROID OR IOS)
    return()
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
  # open/ is made again whole when one of its files changes, comes or goes: one that has been taken out must not be given to anybody
  set(COPY "")
  set(FROM_OPEN "")
  foreach(F ${OPEN})
    get_filename_component(WHERE ${F} DIRECTORY)
    list(APPEND COPY COMMAND ${CMAKE_COMMAND} -E make_directory ${OUT}/assets/${WHERE} COMMAND ${CMAKE_COMMAND} -E copy ${FROM}/${F} ${OUT}/assets/${F})
    list(APPEND FROM_OPEN ${FROM}/${F})
  endforeach()
  add_custom_command(OUTPUT ${OUT}/open.stamp
    COMMAND ${CMAKE_COMMAND} -E rm -rf ${OUT}/assets/open
    ${COPY}
    COMMAND ${CMAKE_COMMAND} -E touch ${OUT}/open.stamp
    DEPENDS ${FROM_OPEN} VERBATIM)
  add_custom_target(${NAME}_assets ALL DEPENDS ${OUT}/assets/data.pak ${OUT}/open.stamp)
  add_dependencies(${NAME} ${NAME}_assets)
endfunction()

if(PROJECT_IS_TOP_LEVEL) # when a game uses the engine, neither the example nor the tests get in its way
  add_subdirectory(examples/blank)
  add_subdirectory(examples/hello)
  add_subdirectory(examples/effects)
  add_subdirectory(examples/music)
  add_subdirectory(examples/ghost)
  add_subdirectory(examples/caves)
  add_subdirectory(examples/interface)
  add_subdirectory(examples/cards)
  add_subdirectory(examples/neon)
  add_subdirectory(examples/tag)
  add_subdirectory(examples/menus)
  add_subdirectory(examples/floe)
  add_subdirectory(examples/museum)
  add_subdirectory(examples/bay)
  add_subdirectory(examples/moving)
  add_subdirectory(examples/siesta)
  add_subdirectory(examples/styles)
  add_subdirectory(examples/sparks)
  enable_testing()
  foreach(T chance touch pack score tiles sight link secret together)
    add_executable(${T}_test tests/${T}_test.c)
    target_include_directories(${T}_test PRIVATE src tests modules)
    target_compile_options(${T}_test PRIVATE -Wall -Wextra -Werror)
    if(MINGW)
      target_link_options(${T}_test PRIVATE -static)
    elseif(NOT WIN32)
      target_link_libraries(${T}_test PRIVATE m)
    endif()
    add_test(NAME ${T} COMMAND ${T}_test WORKING_DIRECTORY ${ENGINE_DIR})
  endforeach()
  foreach(T pad kit controls sound save order) # these need the whole engine
    add_executable(${T}_test tests/${T}_test.c)
    target_include_directories(${T}_test PRIVATE tests)
    target_link_libraries(${T}_test PRIVATE engine)
    target_compile_options(${T}_test PRIVATE -Wall -Wextra -Wno-missing-field-initializers)
    if(MINGW)
      target_link_options(${T}_test PRIVATE -static)
    endif()
    add_test(NAME ${T} COMMAND ${T}_test WORKING_DIRECTORY ${ENGINE_DIR}/tests)
  endforeach()
  target_sources(touch_test PRIVATE src/base/touch_rules.c)
  target_sources(pack_test PRIVATE src/platform/pack.c)
  target_sources(tiles_test PRIVATE src/rules/tiles.c src/rules/paths.c)
  target_sources(sight_test PRIVATE src/rules/sight.c src/rules/tiles.c)
  target_sources(score_test PRIVATE src/audio/score.c)
  target_sources(link_test PRIVATE modules/online/link.c modules/online/udp.c)
  target_sources(secret_test PRIVATE modules/online/secret.c modules/online/udp.c third_party/monocypher/monocypher.c)
  target_sources(together_test PRIVATE modules/online/together.c modules/online/smooth.c)
  if(WIN32)
    target_link_libraries(link_test PRIVATE ws2_32)
    target_link_libraries(secret_test PRIVATE ws2_32)
  endif()
  add_executable(online_test tests/online_test.c)
  target_include_directories(online_test PRIVATE tests)
  target_link_libraries(online_test PRIVATE engine_online)
  if(MINGW)
    target_link_options(online_test PRIVATE -static)
  endif()
  add_dependencies(online_test meet)
  add_executable(physics_test tests/physics_test.c)
  target_include_directories(physics_test PRIVATE tests)
  target_link_libraries(physics_test PRIVATE engine_physics)
  if(MINGW)
    target_link_options(physics_test PRIVATE -static)
  endif()
  add_test(NAME physics COMMAND physics_test)
  add_executable(siesta_bots examples/siesta/tools/bots.c examples/siesta/src/rules.c)
  target_include_directories(siesta_bots PRIVATE examples/siesta/src)
  target_link_libraries(siesta_bots PRIVATE engine)
  if(MINGW)
    target_link_options(siesta_bots PRIVATE -static)
  endif()
  add_test(NAME siesta COMMAND siesta_bots)
  add_test(NAME online COMMAND online_test $<TARGET_FILE:meet>)
  add_test(NAME layers COMMAND ${Python3_EXECUTABLE} ${ENGINE_DIR}/tools/layers.py)
  add_test(NAME skills COMMAND ${Python3_EXECUTABLE} ${ENGINE_DIR}/tests/skills_test.py)
  add_test(NAME docs COMMAND ${Python3_EXECUTABLE} ${ENGINE_DIR}/tests/docs_test.py)
  add_test(NAME shaders COMMAND ${Python3_EXECUTABLE} ${ENGINE_DIR}/tools/vulkan_shaders.py check)
  if(WIN32 OR APPLE OR DEFINED ENV{DISPLAY} OR DEFINED ENV{WAYLAND_DISPLAY}) # they open games, and for that there has to be a screen
    add_test(NAME mcp COMMAND ${Python3_EXECUTABLE} ${ENGINE_DIR}/tests/mcp_test.py)
    add_test(NAME tag COMMAND ${Python3_EXECUTABLE} ${ENGINE_DIR}/tests/tag_test.py)
    add_test(NAME review COMMAND ${Python3_EXECUTABLE} ${ENGINE_DIR}/tests/review_test.py)
    add_executable(phones_host tests/phones_host.c)
    target_link_libraries(phones_host PRIVATE engine_phones)
    if(MINGW)
      target_link_options(phones_host PRIVATE -static)
    endif()
    add_test(NAME phones COMMAND ${Python3_EXECUTABLE} ${ENGINE_DIR}/tests/phones_test.py)
    engine_game(picture_test ASSETS examples/hello/assets SOURCES tests/picture_test.c)
    target_include_directories(picture_test PRIVATE tests)
    add_test(NAME picture COMMAND picture_test --shot seen.rgba --size 3840x2160)
    engine_game(space_test ASSETS examples/bay/assets SOURCES tests/space_test.c MODULES space)
    target_include_directories(space_test PRIVATE tests)
    add_test(NAME space COMMAND space_test --shot space.rgba --size 1280x720 --at 0.05)
    add_test(NAME languages COMMAND ${Python3_EXECUTABLE} ${ENGINE_DIR}/tests/languages_test.py)
    add_test(NAME package COMMAND ${Python3_EXECUTABLE} ${ENGINE_DIR}/tests/package_test.py)
    add_test(NAME live COMMAND ${Python3_EXECUTABLE} ${ENGINE_DIR}/tests/live_test.py)
    add_test(NAME trust_program COMMAND ${Python3_EXECUTABLE} ${ENGINE_DIR}/tests/trust_test.py which_game release_or_debug what_changed how_it_got_there orders)
    add_test(NAME trust_time COMMAND ${Python3_EXECUTABLE} ${ENGINE_DIR}/tests/trust_test.py the_clock waiting captures names)
    add_test(NAME trust_sound COMMAND ${Python3_EXECUTABLE} ${ENGINE_DIR}/tests/trust_test.py seen_and_heard options measuring nobody_sees)
    set_tests_properties(mcp tag review phones live languages package trust_program trust_time trust_sound PROPERTIES ENVIRONMENT CINDIE_BUILD=${CMAKE_CURRENT_BINARY_DIR})
  endif()
endif()
