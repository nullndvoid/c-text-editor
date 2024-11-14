cmake_minimum_required(VERSION 3.5.0)

set(C_STANDARD 17)
set(C_STANDARD_REQUIRED true)

# Change to GCC if you need this.
set(CMAKE_C_COMPILER clang)

project(editor VERSION 0.1.0 LANGUAGES C)

add_executable(editor src/editor.c)

target_include_directories(editor AFTER PUBLIC ${editor_SOURCE_DIR}/include)