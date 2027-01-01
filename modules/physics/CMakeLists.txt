# Things that fall, hit and roll: engine_game(NAME ... MODULES physics). What it does is in physics.h.
file(GLOB BOX2D ${ENGINE_DIR}/third_party/box2d/src/*.c)
add_library(box2d STATIC EXCLUDE_FROM_ALL ${BOX2D})
target_include_directories(box2d PUBLIC ${ENGINE_DIR}/third_party/box2d/include)
set_target_properties(box2d PROPERTIES C_EXTENSIONS ON)
# without this, each processor rounds in its own way, and the same steps would not end the same in all of them
target_compile_options(box2d PRIVATE -ffp-contract=off)
if(NOT WIN32)
  target_link_libraries(box2d PUBLIC m)
endif()
add_library(engine_physics STATIC EXCLUDE_FROM_ALL physics.c)
target_include_directories(engine_physics PUBLIC ${ENGINE_DIR}/modules)
target_compile_options(engine_physics PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers)
target_link_libraries(engine_physics PUBLIC engine PRIVATE box2d)
