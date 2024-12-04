# C Project - Text Editor

This text editor is being written for CSPP Coursework by Jacob Hinchliffe.

## How to compile

Check [build dependencies](#build-dependencies) before running this command. It will work without Ninja, provided CMake and make are installed on your system, as well as a suitable compiler.

```sh
./build
```

## Features

* Create
* Copy
* Delete
* Show
* Append
* Delete
* Insert at line no
* Show line no
* Show changelog
* Show number of lines

## Build Dependencies

* Any modern C compiler (I personally use clang)
* Ninja
* CMake
* ~~ncurses~~ (had to simplify project to finish it to spec without 1001 bugs.)

## Helpful/Dev Dependencies

* clang-tools / clangd / clang-tidy
