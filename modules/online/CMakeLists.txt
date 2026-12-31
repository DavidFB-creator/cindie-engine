# To play with others: engine_game(NAME ... MODULES online). What it does is in online.h.
add_library(engine_online STATIC EXCLUDE_FROM_ALL link.c online.c secret.c smooth.c together.c udp.c
  ${ENGINE_DIR}/third_party/monocypher/monocypher.c)
target_include_directories(engine_online PUBLIC ${ENGINE_DIR}/modules)
target_compile_options(engine_online PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers)
target_link_libraries(engine_online PUBLIC engine)

# The server where people meet, only for whoever wants one. It needs nothing else: cc -O2 server/meet.c udp.c -o meet
add_executable(meet EXCLUDE_FROM_ALL server/meet.c udp.c)
target_compile_options(meet PRIVATE -Wall -Wextra)
if(WIN32)
  target_link_libraries(engine_online PUBLIC ws2_32)
  target_link_libraries(meet PRIVATE ws2_32)
endif()
if(MINGW)
  target_link_options(meet PRIVATE -static)
endif()
