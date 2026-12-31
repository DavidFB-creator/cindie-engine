# Phones as gamepads: engine_game(NAME ... MODULES phones). What it does is in phones.h.
set(PAGE ${CMAKE_CURRENT_BINARY_DIR}/phones_page.h) # the page goes inside the program
add_custom_command(OUTPUT ${PAGE}
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/page.py ${CMAKE_CURRENT_SOURCE_DIR}/page.html ${PAGE}
  DEPENDS page.html page.py VERBATIM)
add_library(engine_phones STATIC EXCLUDE_FROM_ALL phones.c web.c ${PAGE}
  ${ENGINE_DIR}/third_party/qrcodegen/qrcodegen.c)
target_include_directories(engine_phones PUBLIC ${ENGINE_DIR}/modules PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_compile_options(engine_phones PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers)
target_link_libraries(engine_phones PUBLIC engine)
if(WIN32)
  target_link_libraries(engine_phones PUBLIC ws2_32)
endif()
