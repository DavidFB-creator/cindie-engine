# Scenes in 3D: engine_game(NAME ... MODULES space). What it does is in space.h. Its shaders are made as those of the engine: see ../../CMakeLists.txt.
set(OUT ${CMAKE_CURRENT_BINARY_DIR})
file(GLOB SPACE_SHADERS CONFIGURE_DEPENDS shaders/*.*)
list(APPEND SPACE_SHADERS ${ENGINE_DIR}/shaders/both.h)
set(SPACE_MADE "")
if(WIN32)
  foreach(EACH "space_vertex vs" "space_pixels ps" "shade_vertex vs" "shade_pixels ps")
    separate_arguments(EACH)
    list(GET EACH 0 NAME)
    list(GET EACH 1 KIND)
    set(MORE "")
    if(NAME MATCHES "^shade")
      list(APPEND MORE /D SHADE)
    endif()
    if(KIND STREQUAL "ps")
      list(APPEND MORE /D PIXELS)
    endif()
    add_custom_command(OUTPUT ${OUT}/${NAME}.h
      COMMAND ${FXC} /nologo /WX /O3 /T ${KIND}_5_1 /E ${KIND}_main ${MORE} /Vn ${NAME} /Fh ${OUT}/${NAME}.h ${CMAKE_CURRENT_SOURCE_DIR}/shaders/space.hlsl
      DEPENDS ${SPACE_SHADERS} VERBATIM)
    list(APPEND SPACE_MADE ${OUT}/${NAME}.h)
  endforeach()
endif()
if(APPLE)
  add_custom_command(OUTPUT ${OUT}/space_metal.h
    COMMAND ${Python3_EXECUTABLE} ${ENGINE_DIR}/tools/metal_shaders.py ${CMAKE_CURRENT_SOURCE_DIR}/shaders/space.metal space_metal ${OUT}/space_metal.h
    DEPENDS ${SPACE_SHADERS} ${ENGINE_DIR}/tools/metal_shaders.py VERBATIM)
  list(APPEND SPACE_MADE ${OUT}/space_metal.h)
endif()
if(GLSLANG)
  add_custom_command(OUTPUT ${OUT}/vulkan.stamp
    COMMAND ${Python3_EXECUTABLE} ${ENGINE_DIR}/tools/vulkan_shaders.py
    COMMAND ${CMAKE_COMMAND} -E touch ${OUT}/vulkan.stamp
    DEPENDS ${SPACE_SHADERS} ${GEN}/vulkan.stamp ${ENGINE_DIR}/tools/vulkan_shaders.py VERBATIM)
  list(APPEND SPACE_MADE ${OUT}/vulkan.stamp)
endif()
add_library(engine_space STATIC EXCLUDE_FROM_ALL space.c shapes.c model.c ${SPACE_MADE})
target_include_directories(engine_space PUBLIC ${ENGINE_DIR}/modules PRIVATE ${OUT} shaders/vulkan)
target_compile_options(engine_space PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers)
target_link_libraries(engine_space PUBLIC engine)
