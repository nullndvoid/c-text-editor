# C Project - Text Editor

This text editor is being written for CSPP Coursework.

## How to compile

```sh
mkdir build
cd build
cmake -GNinja .. (if developing, run with bear --) (omitting -GNinja will default to makefiles if you have no preference)
ninja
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
