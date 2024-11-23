cmake_minimum_required(VERSION 3.5.0)

set(C_STANDARD 17)
set(C_STANDARD_REQUIRED true)

set(CMAKE_EXPORT_COMPILE_COMMANDS true)

# Change to GCC if you need this.
set(CMAKE_C_COMPILER clang)

project(editor VERSION 0.1.0 LANGUAGES C)

add_executable(editor src/editor.c src/string.c src/fs.c src/util/fmt.c)

target_include_directories(editor AFTER PUBLIC ${editor_SOURCE_DIR}/include)