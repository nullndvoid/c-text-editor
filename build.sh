#!/bin/sh

# Use this if you want to debug the build script.
# set -xe

# A helper build script for the project. Matt should probably follow the documentaion we submit or work it out himself but this is convenient.

make_found=true
ninja_found=true

# Set the build type to whatever you require.
cmake_build_type=Release

if ! command -v cmake 2>&1 >/dev/null
then
    echo "CMake not found on your system, please install it!"
    exit 1
fi

if ! command -v make 2>&1 >/dev/null
then
    make_found=false
fi

if ! command -v ninja 2>&1 >/dev/null
then
    ninja_found=false
fi

if ! $make_found
then
    if ! $ninja_found
    then
        echo "No suitable generator found on your system. Please install make or ninja, or edit this script as you require"
        exit 1
    fi
fi

rm -rfd ./build
mkdir ./build
cd ./build

if $ninja_found
then
    cmake -GNinja -DCMAKE_BUILD_TYPE=${cmake_build_type} .. && ninja -j$(nproc)
else
    cmake -DCMAKE_BUILD_TYPE=${cmake_build_type} .. && make -j$(nproc)
fi

cd ..