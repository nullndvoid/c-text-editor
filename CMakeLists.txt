cmake_minimum_required(VERSION 3.10.0)

set(C_STANDARD 17)
set(C_STANDARD_REQUIRED true)

set(CMAKE_EXPORT_COMPILE_COMMANDS true)

# Change to GCC if you need this.
set(CMAKE_C_COMPILER clang)

project(editor VERSION 0.1.0 LANGUAGES C)

find_package(Curses REQUIRED)

set(Sodium_DIR .cmake)
find_package(Sodium REQUIRED)

add_executable(editor src/editor.c src/string.c src/fs.c src/commands.c src/changelog.c src/pager.c src/util/fmt.c src/util/misc.c)

# Use as required:
if(USE_ASAN)
  set(
    CMAKE_C_FLAGS
    "${CMAKE_C_FLAGS} -Werror -fsanitize=undefined -fsanitize=address"
  )
  target_link_options(editor
    BEFORE PUBLIC -fsanitize=undefined PUBLIC -fsanitize=address -fsanitize-memory-track-origins=1 -fno-omit-frame-pointer
  )
endif()

# Emits line numbers and source files when compiled in Debug mode.
if (CMAKE_BUILD_TYPE STREQUAL "Debug")
  target_compile_definitions(editor PUBLIC DEBUG_PRINT=1)
endif()

target_include_directories(editor AFTER PUBLIC ${editor_SOURCE_DIR}/include ${editor_SOURCE_DIR}/include/vendor 
${CURSES_INCLUDE_DIR}
)
target_link_libraries(editor 
${CURSES_LIBRARIES}
)