# C Project - Text Editor

This text editor is being written for CSPP Coursework. 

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
* ncurses (for paging in the 'show' command).
* libsodium (for encryption and decryption commands)

## Note To Matt and Others

ncurses and libsodium are normally on your system but you may need to install it manually or by using your package manager. 

For [libsodium, here is the link for how to install it](https://doc.libsodium.org/installation#compilation-on-unix-like-systems)

## Helpful/Dev Dependencies

* clang-tools / clangd / clang-tidy
