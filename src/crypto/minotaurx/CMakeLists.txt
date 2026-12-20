cmake_minimum_required(VERSION 3.10)
project(MinotaurX)

# No sph_*.c files or yespower-opt.c are compiled here -- this links against the already-built
# `ghostrider` (sph_* primitives) and `yespower` (the hardening gate) static libraries instead of
# recompiling either a second time, to avoid the duplicate-vendored-symbol class of bug
# (critical-vendored-lib-symbol-collision). The one exception is sha2big.c (SHA-384/512): ghostrider's
# own sph_sha2.c never compiled that variant in (x16r/GhostRider never needed it), so there's nothing
# to collide with -- see sha2big.c's own header comment for why it lives here instead of there.
set(HEADERS
    minotaurx.h
)

set(SOURCES
    minotaurx.cpp
    sha2big.c
)

include_directories(.)
include_directories(../..)

add_library(minotaurx STATIC ${HEADERS} ${SOURCES})
target_link_libraries(minotaurx PUBLIC ghostrider yespower)
