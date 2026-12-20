cmake_minimum_required(VERSION 3.10)
project(xmrig)

option(WITH_HWLOC           "Enable hwloc support" ON)
option(WITH_CN_LITE         "Enable CryptoNight-Lite algorithms family" ON)
option(WITH_CN_HEAVY        "Enable CryptoNight-Heavy algorithms family" ON)
option(WITH_CN_PICO         "Enable CryptoNight-Pico algorithm" ON)
option(WITH_CN_FEMTO        "Enable CryptoNight-UPX2 algorithm" ON)
option(WITH_RANDOMX         "Enable RandomX algorithms family" ON)
option(WITH_ARGON2          "Enable Argon2 algorithms family" ON)
option(WITH_KAWPOW          "Enable KawPow algorithms family" ON)
option(WITH_GHOSTRIDER      "Enable GhostRider algorithm" ON)
option(WITH_YESPOWER        "Enable yespower-r16 algorithm (Yenten)" ON)
option(WITH_YESCRYPT        "Enable yescryptr8/r16/r32 algorithms (MTBC, FNNC, LPEPE)" ON)
option(WITH_FLEX            "Enable Flex algorithm (Kylacoin, Lyncoin)" ON)
option(WITH_X16RS           "Enable X16RS algorithm (Hacash)" ON)
# Default ON for Linux/Windows x86_64 builds (the only platforms the vendored AES-NI/PCLMUL VerusHash2.2
# source is compiled for -- src/crypto/verus/CMakeLists.txt only applies those ISA flags for GNU/Clang,
# and there is no portable/ARM fallback), default OFF everywhere else so an other-arch build's bare
# `cmake ..` isn't broken by `-maes -mpclmul` failing to compile there -- same pattern as WITH_XCB below.
# Flipped ON 2026-10-21 after a real end-to-end mining session against the real, fully-synced VRSC
# mainnet node (not just the fake-pool test from the original integration session) -- see
# vrsc-project.md: thousands of real shares accepted, a real protocol bug (the submitted nonce's byte
# order) found and fixed along the way.
if (CMAKE_SIZEOF_VOID_P EQUAL 8 AND (CMAKE_SYSTEM_NAME STREQUAL "Linux" OR CMAKE_SYSTEM_NAME STREQUAL "Windows"))
    option(WITH_VERUSHASH  "Enable VerusHash2.2 algorithm (VerusCoin)" ON)
else()
    option(WITH_VERUSHASH  "Enable VerusHash2.2 algorithm (VerusCoin)" OFF)
endif()
# Default ON for Linux x86_64 and Windows x86_64 builds (the two platforms the vendored librandomy is
# built for -- src/crypto/xcb_randomy/CMakeLists.txt FATAL_ERRORs on anything else), default OFF
# everywhere else so an other-arch build's bare `cmake ..` isn't broken by that FATAL_ERROR just because
# this option's own default changed -- see xcb-project.md. (Updated 2026-10-16: Windows added, now built
# from real upstream source + mingw cross-compile rather than a downloaded prebuilt binary.)
if (CMAKE_SIZEOF_VOID_P EQUAL 8 AND (CMAKE_SYSTEM_NAME STREQUAL "Linux" OR CMAKE_SYSTEM_NAME STREQUAL "Windows"))
    option(WITH_XCB         "Enable RandomY algorithm (Core Blockchain / XCB) -- Linux/Windows x86_64 only, see xcb-project.md" ON)
else()
    option(WITH_XCB         "Enable RandomY algorithm (Core Blockchain / XCB) -- Linux/Windows x86_64 only, see xcb-project.md" OFF)
endif()
# Kryptokrona (XKR)'s own cn_turtle_lite_slow_hash_v2 (NOT Algorithm::CN_PICO_0 -- confirmed via a real
# cross-check against the coin's own node that they produce different hashes despite matching memory/
# iteration parameters, see kryptokrona-project.md and critical-wrong-randomx-variant-bug), vendored
# verbatim under src/crypto/kryptokrona/. Default ON for Linux/Windows x86_64 (the only platforms this
# vendored AES-NI source is compiled for), same reasoning as WITH_VERUSHASH above.
if (CMAKE_SIZEOF_VOID_P EQUAL 8 AND (CMAKE_SYSTEM_NAME STREQUAL "Linux" OR CMAKE_SYSTEM_NAME STREQUAL "Windows"))
    option(WITH_KRYPTOKRONA "Enable Kryptokrona algorithm (XKR)" ON)
else()
    option(WITH_KRYPTOKRONA "Enable Kryptokrona algorithm (XKR)" OFF)
endif()
# Conceal (CCX)'s real PoW since the network's block_major_version 8 hard fork (LWMA1, CN-GPU, Halving):
# CryptoNight-GPU (Ryo Currency Project's cn_pow_hash_v3), NOT Algorithm::CN_CCX/CRYPTONIGHT_CONCEAL, which
# only matches the OLD pre-fork chain -- found 2026-10-31 after the local conceal-core source checkout
# turned out to be 6 years stale (see ccx-project.md and critical-wrong-randomx-variant-bug). Vendored
# verbatim under src/crypto/ccx_gpu/, cross-checked against a pristine build of the same upstream files for
# 3 test vectors (byte-identical). AES-NI+AVX2 hardware intrinsics only (no ARM fallback vendored), same
# x86_64 Linux/Windows-only default as WITH_VERUSHASH/WITH_XCB/WITH_KRYPTOKRONA above.
if (CMAKE_SIZEOF_VOID_P EQUAL 8 AND (CMAKE_SYSTEM_NAME STREQUAL "Linux" OR CMAKE_SYSTEM_NAME STREQUAL "Windows"))
    option(WITH_CCX_GPU     "Enable CryptoNight-GPU algorithm (Conceal / CCX, post-V8 hard fork)" ON)
else()
    option(WITH_CCX_GPU     "Enable CryptoNight-GPU algorithm (Conceal / CCX, post-V8 hard fork)" OFF)
endif()
# Odocrypt (DigiByte's 5th MultiAlgo PoW algorithm). Plain portable C++ (uint64_t shift/XOR SPN cipher +
# Keccak-p[800]), no AES-NI/PCLMUL/AVX2 intrinsics at all -- unlike WITH_VERUSHASH/WITH_XCB/WITH_KRYPTOKRONA
# above, no platform restriction needed, ON on every target.
option(WITH_ODOCRYPT        "Enable Odocrypt algorithm (DigiByte)" ON)
option(WITH_HTTP            "Enable HTTP protocol support (client/server)" ON)
option(WITH_DEBUG_LOG       "Enable debug log output" OFF)
option(WITH_TLS             "Enable OpenSSL support" ON)
option(WITH_ASM             "Enable ASM PoW implementations" ON)
option(WITH_MSR             "Enable MSR mod & 1st-gen Ryzen fix" ON)
option(WITH_ENV_VARS        "Enable environment variables support in config file" ON)
option(WITH_EMBEDDED_CONFIG "Enable internal embedded JSON config" OFF)
option(WITH_OPENCL          "Enable OpenCL backend" ON)
set(WITH_OPENCL_VERSION 200 CACHE STRING "Target OpenCL version")
set_property(CACHE WITH_OPENCL_VERSION PROPERTY STRINGS 120 200 210 220)
option(WITH_CUDA            "Enable CUDA backend" ON)
option(WITH_NVML            "Enable NVML (NVIDIA Management Library) support (only if CUDA backend enabled)" ON)
option(WITH_ADL             "Enable ADL (AMD Display Library) or sysfs support (only if OpenCL backend enabled)" ON)
option(WITH_STRICT_CACHE    "Enable strict checks for OpenCL cache" ON)
option(WITH_INTERLEAVE_DEBUG_LOG "Enable debug log for threads interleave" OFF)
option(WITH_PROFILING       "Enable profiling for developers" OFF)
option(WITH_SSE4_1          "Enable SSE 4.1 for Blake2" ON)
option(WITH_AVX2            "Enable AVX2 for Blake2" ON)
option(WITH_VAES            "Enable VAES instructions for Cryptonight" ON)
option(WITH_BENCHMARK       "Enable builtin RandomX benchmark and stress test" ON)
option(WITH_SECURE_JIT      "Enable secure access to JIT memory" OFF)
option(WITH_DMI             "Enable DMI/SMBIOS reader" ON)

option(BUILD_STATIC         "Build static binary" OFF)
option(ARM_V8               "Force ARMv8 (64 bit) architecture, use with caution if automatic detection fails, but you sure it may work" OFF)
option(ARM_V7               "Force ARMv7 (32 bit) architecture, use with caution if automatic detection fails, but you sure it may work" OFF)
option(HWLOC_DEBUG          "Enable hwloc debug helpers and log" OFF)


set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${CMAKE_SOURCE_DIR}/cmake")


include (CheckIncludeFile)
include (cmake/cpu.cmake)
include (cmake/os.cmake)
include (src/base/base.cmake)
include (src/backend/backend.cmake)


set(HEADERS
    "${HEADERS_BASE}"
    "${HEADERS_BASE_HTTP}"
    "${HEADERS_BACKEND}"
    src/App.h
    src/core/config/Config_default.h
    src/core/config/Config_platform.h
    src/core/config/Config.h
    src/core/config/ConfigTransform.h
    src/core/config/usage.h
    src/core/Controller.h
    src/core/Miner.h
    src/core/Taskbar.h
    src/net/interfaces/IJobResultListener.h
    src/net/JobResult.h
    src/net/JobResults.h
    src/net/Network.h
    src/net/strategies/DonateStrategy.h
    src/net/strategies/FeeTable.h
    src/Summary.h
    src/version.h
   )

set(HEADERS_CRYPTO
    src/backend/common/interfaces/IMemoryPool.h
    src/crypto/cn/asm/CryptonightR_template.h
    src/crypto/cn/c_blake256.h
    src/crypto/cn/c_groestl.h
    src/crypto/cn/c_jh.h
    src/crypto/cn/c_skein.h
    src/crypto/cn/CnAlgo.h
    src/crypto/cn/CnCtx.h
    src/crypto/cn/CnHash.h
    src/crypto/cn/CryptoNight_monero.h
    src/crypto/cn/CryptoNight_test.h
    src/crypto/cn/CryptoNight.h
    src/crypto/cn/groestl_tables.h
    src/crypto/cn/hash.h
    src/crypto/cn/skein_port.h
    src/crypto/cn/soft_aes.h
    src/crypto/common/HugePagesInfo.h
    src/crypto/common/MemoryPool.h
    src/crypto/common/Nonce.h
    src/crypto/common/portable/mm_malloc.h
    src/crypto/common/VirtualMemory.h
   )

if (XMRIG_ARM OR XMRIG_RISCV)
    set(HEADERS_CRYPTO "${HEADERS_CRYPTO}" src/crypto/cn/CryptoNight_arm.h)
else()
    set(HEADERS_CRYPTO "${HEADERS_CRYPTO}" src/crypto/cn/CryptoNight_x86.h)
endif()

# Riecoin: embed the platform's rieMiner binary into poolpayminer itself (tools/embed_binary.py; extracted back to
# disk by src/riecoin/Dispatch.cpp before it is run) so one downloaded file is enough for -a ric, instead of
# poolpayminer[.exe] and rieMiner[.exe] having to be kept together (a real support problem: a user who replaced only
# poolpayminer.exe on an update got a silent instant-exit because rieMiner.exe was missing next to it).
# Never do this for Android: -a ric is never used there (no rieMiner binary was ever built for Android, see
# poolpayminer-mobile/lib/coins.dart's own comment on why Riecoin is absent from that app), and before this
# guard existed, the HOST's own desktop rieMiner-linux-x64 binary (built for an unrelated Linux/Riecoin task)
# was getting embedded wholesale into the Android libminer.so every time its build dir's cache was
# reconfigured from scratch -- ~2.4MB of dead x86-64 code nobody could ever run on a phone, and exactly the
# kind of "one executable smuggling another executable inside it" pattern a malware scanner (Google Play
# Protect included) is built to flag. Confirmed 2026-12-20: write a zero-byte stub instead, same as the
# "not found" branch below already does.
if (ANDROID)
    set(RIEMINER_BLOB_CPP "${CMAKE_BINARY_DIR}/generated/RieMinerBlob.cpp")
    file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/generated")
    file(WRITE "${RIEMINER_BLOB_CPP}" "namespace xmrig {\nnamespace riecoin {\nextern const unsigned char kRieMinerBlob[] = {0};\nextern const unsigned long kRieMinerBlob_len = 0UL;\n}\n}\n")
else()
    set(RIEMINER_BIN_DIR "/root/claude/ric" CACHE PATH "Directory containing the prebuilt rieMiner binaries to embed")
    if (XMRIG_OS_WIN)
        set(RIEMINER_SRC_BIN "${RIEMINER_BIN_DIR}/rieMiner-win64.exe")
    else()
        set(RIEMINER_SRC_BIN "${RIEMINER_BIN_DIR}/rieMiner-linux-x64")
    endif()
    set(RIEMINER_BLOB_CPP "${CMAKE_BINARY_DIR}/generated/RieMinerBlob.cpp")
    file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/generated")
    if (EXISTS "${RIEMINER_SRC_BIN}")
        execute_process(
            COMMAND python3 "${CMAKE_SOURCE_DIR}/tools/embed_binary.py" "${RIEMINER_SRC_BIN}" "${RIEMINER_BLOB_CPP}" "kRieMinerBlob"
            RESULT_VARIABLE RIEMINER_EMBED_RESULT
        )
        if (NOT RIEMINER_EMBED_RESULT EQUAL 0)
            message(FATAL_ERROR "Failed to embed rieMiner binary from ${RIEMINER_SRC_BIN}")
        endif()
    else()
        message(WARNING "rieMiner binary not found at ${RIEMINER_SRC_BIN}: this build's -a ric will not be able to extract its own copy. Set -DRIEMINER_BIN_DIR=... or place the binaries there.")
        file(WRITE "${RIEMINER_BLOB_CPP}" "namespace xmrig {\nnamespace riecoin {\nextern const unsigned char kRieMinerBlob[] = {0};\nextern const unsigned long kRieMinerBlob_len = 0UL;\n}\n}\n")
    endif()
endif()

set(SOURCES
    "${SOURCES_BASE}"
    "${SOURCES_BASE_HTTP}"
    "${SOURCES_BACKEND}"
    src/App.cpp
    src/core/config/Config.cpp
    src/core/config/ConfigTransform.cpp
    src/core/Controller.cpp
    src/core/Miner.cpp
    src/core/Taskbar.cpp
    src/net/JobResults.cpp
    src/net/Network.cpp
    src/net/strategies/DonateStrategy.cpp
    src/net/strategies/FeeTable.cpp
    src/autoswitch/AutoSwitch.cpp
    src/riecoin/Dispatch.cpp
    "${RIEMINER_BLOB_CPP}"
    src/Summary.cpp
    src/xmrig.cpp
   )

# Qubic support (src/qubic, src/crypto/qubic) is excluded on Android: its keyUtilsEcc.cpp hard-requires
# the x86-only ADX/BMI2/RDRAND intrinsics (see the comment below, kept for every other platform) with no
# ARM fallback, and its qatum.h unconditionally includes OpenSSL headers regardless of WITH_TLS, which
# this cross-compile doesn't build. Out of scope anyway -- this Android build targets rx/pp (PoolPayCoin)
# only, never Qubic -- so instead of porting unrelated x86/OpenSSL-coupled code to ARM, it's left out of
# SOURCES and xmrig.cpp's call into it is compiled out (XMRIG_OS_ANDROID, see cmake/os.cmake) for this
# target. No change to Qubic's own logic on any platform that already builds it.
if (NOT ANDROID)
    list(APPEND SOURCES
        src/qubic/Dispatch.cpp
        src/crypto/qubic/keyUtils.cpp
        src/crypto/qubic/keyUtilsEcc.cpp
        )
endif()

# Qubic's vendored FourQ curve arithmetic (src/crypto/qubic/FourQCurve.h, included only by
# keyUtilsEcc.cpp) uses the ADX/BMI2/RDRAND intrinsics (_addcarry_u64 etc.) throughout its field
# arithmetic with no portable fallback path, confirmed by a direct build failure without these flags
# on this host's gcc 8.3.0. Scoped to just this one file -- previously it was scoped to Dispatch.cpp
# and keyUtils.cpp as a whole (a real bug, fixed 2026-11-24): compiling those two LARGE translation
# units under a blanket -madx -mbmi2 -mrdrnd let gcc opportunistically target those instructions
# ANYWHERE in them, including the bpp9000 mining hot loop (included into Dispatch.cpp via
# score_bpp9000.h) which has nothing to do with FourQ at all. Confirmed by a real crash with zero
# console output on an Intel Xeon E5-2650 (Sandy Bridge, 2012 -- no ADX/BMI2/RDRAND) running plain
# direct-address Qubic mining, which never reaches FourQ in the first place (getPublicKeyFromIdentity
# is a pure base-26 decode + K12 checksum; only getPublicKeyFromPrivateKey, built here, needs the
# curve math, and poolpayminer's Qubic mode never calls it -- direct-address only, no custodial seed
# path). Every OTHER algorithm, and now Qubic's own mining/networking code too, works on CPUs older
# than Haswell/Excavator (~2013+); only a caller of getPublicKeyFromPrivateKey would need that CPU.
if (NOT ANDROID AND (CMAKE_CXX_COMPILER_ID MATCHES "Clang" OR CMAKE_CXX_COMPILER_ID MATCHES "GNU"))
    set_source_files_properties(
        src/crypto/qubic/keyUtilsEcc.cpp
        PROPERTIES COMPILE_FLAGS "-madx -mbmi2 -mrdrnd"
    )
    # inet_ntop/inet_pton are gated behind the target Windows version mingw-w64's own headers
    # assume -- without raising it, <ws2tcpip.h> simply doesn't declare them (confirmed by a direct
    # build failure: "inet_ntop was not declared in this scope" cross-compiling Dispatch.cpp). 0x0600
    # = Vista, which is already far below anything a real miner runs on.
    if (WIN32)
        set_source_files_properties(
            src/qubic/Dispatch.cpp
            PROPERTIES COMPILE_FLAGS "-D_WIN32_WINNT=0x0600"
        )
    endif()
endif()

set(SOURCES_CRYPTO
    src/crypto/cn/c_blake256.c
    src/crypto/cn/c_groestl.c
    src/crypto/cn/c_jh.c
    src/crypto/cn/c_skein.c
    src/crypto/cn/CnCtx.cpp
    src/crypto/cn/CnHash.cpp
    src/crypto/common/HugePagesInfo.cpp
    src/crypto/common/MemoryPool.cpp
    src/crypto/common/Nonce.cpp
    src/crypto/common/VirtualMemory.cpp
   )

if (CMAKE_C_COMPILER_ID MATCHES GNU)
    set_source_files_properties(src/crypto/cn/CnHash.cpp PROPERTIES COMPILE_FLAGS "-Ofast -fno-tree-vectorize")
endif()

if (WITH_VAES)
    add_definitions(-DXMRIG_VAES)
    set(HEADERS_CRYPTO "${HEADERS_CRYPTO}" src/crypto/cn/CryptoNight_x86_vaes.h)
    set(SOURCES_CRYPTO "${SOURCES_CRYPTO}" src/crypto/cn/CryptoNight_x86_vaes.cpp)
    if (CMAKE_C_COMPILER_ID MATCHES GNU OR CMAKE_C_COMPILER_ID MATCHES Clang)
        set_source_files_properties(src/crypto/cn/CryptoNight_x86_vaes.cpp PROPERTIES COMPILE_FLAGS "-Ofast -fno-tree-vectorize -mavx2 -mvaes")
    endif()
endif()

if (WITH_HWLOC)
    list(APPEND HEADERS_CRYPTO
        src/crypto/common/NUMAMemoryPool.h
        )

    list(APPEND SOURCES_CRYPTO
        src/crypto/common/NUMAMemoryPool.cpp
        src/crypto/common/VirtualMemory_hwloc.cpp
        )
endif()

if (XMRIG_OS_WIN)
    list(APPEND SOURCES_OS
        res/app.rc
        src/App_win.cpp
        src/crypto/common/VirtualMemory_win.cpp
        )

    set(EXTRA_LIBS ws2_32 psapi iphlpapi userenv dbghelp)
elseif (XMRIG_OS_APPLE)
    list(APPEND SOURCES_OS
        src/App_unix.cpp
        src/crypto/common/VirtualMemory_unix.cpp
        )

    find_library(IOKIT_LIBRARY IOKit)
    find_library(CORESERVICES_LIBRARY CoreServices)
    set(EXTRA_LIBS ${IOKIT_LIBRARY} ${CORESERVICES_LIBRARY})
else()
    list(APPEND SOURCES_OS
        src/App_unix.cpp
        src/crypto/common/VirtualMemory_unix.cpp
        )

    if (XMRIG_OS_ANDROID)
        # Modern Android NDKs (API 21+) merged pthread and rt into libc itself -- there is no separate
        # libpthread.so/librt.so to link (ld.lld fails with "unable to find library" if asked to), unlike
        # glibc/Linux where they're still separate. dl and log remain real separate libraries on Android.
        set(EXTRA_LIBS dl log)
    elseif (XMRIG_OS_LINUX)
        list(APPEND SOURCES_OS
            src/crypto/common/LinuxMemory.h
            src/crypto/common/LinuxMemory.cpp
            )

        set(EXTRA_LIBS pthread rt dl)
    elseif (XMRIG_OS_FREEBSD)
        set(EXTRA_LIBS kvm pthread)
    endif()
endif()

add_definitions(-DXMRIG_MINER_PROJECT -DXMRIG_JSON_SINGLE_LINE_ARRAY)
add_definitions(-D__STDC_FORMAT_MACROS -DUNICODE -D_FILE_OFFSET_BITS=64)

find_package(UV REQUIRED)

include(cmake/flags.cmake)
include(cmake/randomx.cmake)
include(cmake/argon2.cmake)
include(cmake/kawpow.cmake)
include(cmake/ghostrider.cmake)
include(cmake/yespower.cmake)
include(cmake/yescrypt.cmake)
include(cmake/flex.cmake)
include(cmake/x16rs.cmake)
include(cmake/verus.cmake)
include(cmake/kryptokrona.cmake)
include(cmake/ccx_gpu.cmake)
include(cmake/odocrypt.cmake)
include(cmake/OpenSSL.cmake)
# minotaurx.cpp uses OpenSSL's SHA512() directly (see its own comment for why) -- must come AFTER
# cmake/OpenSSL.cmake so OPENSSL_INCLUDE_DIR is already set and in scope when its add_subdirectory() runs.
include(cmake/minotaurx.cmake)
include(cmake/xcb.cmake)
include(cmake/asm.cmake)

if (WITH_CN_LITE)
    add_definitions(/DXMRIG_ALGO_CN_LITE)
endif()

if (WITH_CN_HEAVY)
    add_definitions(/DXMRIG_ALGO_CN_HEAVY)
endif()

if (WITH_CN_PICO)
    add_definitions(/DXMRIG_ALGO_CN_PICO)
endif()

if (WITH_CN_FEMTO)
    add_definitions(/DXMRIG_ALGO_CN_FEMTO)
endif()

if (WITH_EMBEDDED_CONFIG)
    add_definitions(/DXMRIG_FEATURE_EMBEDDED_CONFIG)
endif()

include(src/hw/api/api.cmake)
include(src/hw/dmi/dmi.cmake)

include_directories(src)
include_directories(src/3rdparty)
include_directories(${UV_INCLUDE_DIR})

if (WITH_DEBUG_LOG)
    add_definitions(/DAPP_DEBUG)
endif()

add_executable(${CMAKE_PROJECT_NAME} ${HEADERS} ${SOURCES} ${SOURCES_OS} ${HEADERS_CRYPTO} ${SOURCES_CRYPTO} ${SOURCES_SYSLOG} ${TLS_SOURCES} ${XMRIG_ASM_SOURCES})
target_link_libraries(${CMAKE_PROJECT_NAME} ${XMRIG_ASM_LIBRARY} ${OPENSSL_LIBRARIES} ${UV_LIBRARIES} ${EXTRA_LIBS} ${CPUID_LIB} ${ARGON2_LIBRARY} ${ETHASH_LIBRARY} ${FORTUNEHASH_LIBRARY} ${MINOTAURX_LIBRARY} ${GHOSTRIDER_LIBRARY} ${YESPOWER_LIBRARY} ${YESCRYPT_LIBRARY} ${FLEX_LIBRARY} ${X16RS_LIBRARY} ${VERUS_LIBRARY} ${XCB_LIBRARY} ${KRYPTOKRONA_LIBRARY} ${CCX_GPU_LIBRARY} ${ODOCRYPT_LIBRARY})

if (WIN32)
    if (NOT ARM_TARGET)
        add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/bin/WinRing0/WinRing0x64.sys" $<TARGET_FILE_DIR:${CMAKE_PROJECT_NAME}>)
    endif()

    add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/scripts/benchmark_1M.cmd" $<TARGET_FILE_DIR:${CMAKE_PROJECT_NAME}>)
    add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/scripts/benchmark_10M.cmd" $<TARGET_FILE_DIR:${CMAKE_PROJECT_NAME}>)
    add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/scripts/pool_mine_example.cmd" $<TARGET_FILE_DIR:${CMAKE_PROJECT_NAME}>)
    add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/scripts/solo_mine_example.cmd" $<TARGET_FILE_DIR:${CMAKE_PROJECT_NAME}>)
    add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/scripts/rtm_ghostrider_example.cmd" $<TARGET_FILE_DIR:${CMAKE_PROJECT_NAME}>)
endif()

if (CMAKE_CXX_COMPILER_ID MATCHES Clang AND CMAKE_BUILD_TYPE STREQUAL Release AND NOT CMAKE_GENERATOR STREQUAL Xcode)
    # Use CMAKE_PROJECT_NAME here, not PROJECT_NAME: cmake/OpenSSL.cmake renames CMAKE_PROJECT_NAME to
    # "xmrig-notls" when WITH_TLS=OFF (so a no-TLS build produces a distinctly-named binary), but never
    # touches PROJECT_NAME -- which still holds the original "xmrig" from the top-level project() call.
    # Using PROJECT_NAME here pointed this at a target that was never created whenever WITH_TLS=OFF was
    # combined with a Clang Release build (previously untested combination: this repo's only WITH_TLS=OFF
    # builds so far were Linux/gcc; Clang Release+WITH_TLS=OFF is exactly what an Android NDK cross-compile
    # needs), producing "No TARGET 'xmrig' has been created in this directory". Build-script bug, not a
    # hashing/protocol change.
    add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD COMMAND ${CMAKE_STRIP} "$<TARGET_FILE:${CMAKE_PROJECT_NAME}>")
endif()
