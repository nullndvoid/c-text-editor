# C Project - Text Editor

This text editor is being written for CSPP Coursework.

## How to compile

Check [build dependencies](#build-dependencies) before running this command. It will work without Ninja and Bear, provided CMake and make are installed on your system, as well as a suitable compiler.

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

* Any modern C compiler
* Ninja
* CMake
* Bear (used for compile-commands.json for clangd, making the LSP more responsive)

## Helpful Dependencies

* clang-tools / clangd / clang-tidy
