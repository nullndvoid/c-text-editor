#!/bin/sh

# A helper build script for the project. Matt should instead follow the documentaion we submit.

make_found=true
ninja_found=true
bear_found=true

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

if ! command -v bear 2>&1 >/dev/null
then
    bear_found=false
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

if $bear_found
then

    if $ninja_found
    then
        bear -- cmake -GNinja .. && ninja
    else
        bear -- cmake .. && make
    fi

else

    if $ninja_found
    then
        cmake -GNinja .. && ninja
    else
        cmake .. && make
    fi
fi

cd ..