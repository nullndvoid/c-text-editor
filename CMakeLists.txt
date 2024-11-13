cmake_minimum_required(VERSION 3.5.0)

set(C_STANDARD 17)
set(C_STANDARD_REQUIRED true)

project(editor VERSION 0.1.0 LANGUAGES C)

add_executable(editor src/editor.c)

target_include_directories(editor BEFORE PUBLIC include)