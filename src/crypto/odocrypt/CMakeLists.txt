cmake_minimum_required(VERSION 3.10)
project(odocrypt)

# Odocrypt (DigiByte's 5th MultiAlgo PoW). 1:1 port of DigiByte-Core's own src/crypto/odocrypt.{h,cpp} and
# src/crypto/KeccakP-800-reference.cpp (develop branch, fetched 2026-12-08) -- see odocrypt.h for the full
# port provenance and verification notes. Plain portable C++, no ISA-specific flags needed.
set(SOURCES
    odocrypt.cpp
    keccakp800.cpp
)

add_library(odocrypt STATIC ${SOURCES})
