cmake_minimum_required(VERSION 3.5.0)
project(editor VERSION 0.1.0 LANGUAGES C)

set(CMAKE_GENERATOR Ninja)

add_executable(editor editor.c)

