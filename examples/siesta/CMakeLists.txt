engine_game(siesta ASSETS assets SOURCES main.c src/rules.c src/art.c EFFECTS tiles.h ICON ../../art/icon.ico)
target_include_directories(siesta PRIVATE src)
