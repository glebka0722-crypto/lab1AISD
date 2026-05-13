cmake_minimum_required(VERSION 3.28)
project(lab1AISD)

set(CMAKE_CXX_STANDARD 17)

add_executable(lab1AISD main.cpp
        RLE.h
        RLE.cpp
        HA.cpp
        HA.h
        BWT.cpp
        BWT.h
        MTF.cpp
        MTF.h
        LZ77.cpp
        LZ78.h
        LZ77.h
        LZ78.cpp
        LZSS.cpp
        LZSS.h
        LZW.cpp
        LZW.h
)
