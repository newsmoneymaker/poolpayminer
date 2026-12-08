/* XMRig
 * Copyright (c) 2018-2026 SChernykh   <https://github.com/SChernykh>
 * Copyright (c) 2016-2026 XMRig       <https://github.com/xmrig>, <support@xmrig.com>
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef XMRIG_VERSION_H
#define XMRIG_VERSION_H

#define APP_ID        "poolpayminer"
#define APP_NAME      "poolpayminer"
#define APP_DESC      "poolpayminer - CPU miner, a fork of XMRig with Epic Cash support"
#define APP_VERSION   "6.26.0"
#define APP_DOMAIN    "epic.pool-pay.com"
#define APP_SITE      "epic.pool-pay.com"
#define APP_COPYRIGHT "Copyright (C) 2016-2026 xmrig.com and poolpayminer contributors, GPLv3, based on XMRig"
#define APP_KIND      "miner"

#define APP_VER_MAJOR  6
#define APP_VER_MINOR  26
#define APP_VER_PATCH  0

// poolpayminer's own release version (CHANGES.md / GitHub tags) -- separate from APP_VERSION above,
// which is the underlying XMRig fork version this is built on and stays meaningful on its own (shown
// in the startup banner, user-agent strings, etc. throughout the rest of this codebase). Before this,
// the Windows .exe's own embedded FileVersion/ProductVersion resource used APP_VER_MAJOR/MINOR/PATCH
// (the XMRig base version), so every past release's exe showed "6.26.0.0" in its file properties
// regardless of which poolpayminer version it actually was -- found 2026-12-06 from a direct user
// report while shipping 1.1.48. Bump this on every release alongside CHANGES.md.
#define POOLPAYMINER_VERSION     "1.1.49"
#define POOLPAYMINER_VER_MAJOR   1
#define POOLPAYMINER_VER_MINOR   1
#define POOLPAYMINER_VER_PATCH   49

#ifdef _MSC_VER
#   if (_MSC_VER >= 1950)
#       define MSVC_VERSION 2026
#   elif (_MSC_VER >=1930 && _MSC_VER < 1950)
#       define MSVC_VERSION 2022
#   elif (_MSC_VER >= 1920 && _MSC_VER < 1930)
#       define MSVC_VERSION 2019
#   elif (_MSC_VER >= 1910 && _MSC_VER < 1920)
#       define MSVC_VERSION 2017
#   elif _MSC_VER == 1900
#       define MSVC_VERSION 2015
#   elif _MSC_VER == 1800
#       define MSVC_VERSION 2013
#   elif _MSC_VER == 1700
#       define MSVC_VERSION 2012
#   elif _MSC_VER == 1600
#       define MSVC_VERSION 2010
#   else
#       define MSVC_VERSION 0
#   endif
#endif

#ifdef XMRIG_OS_WIN
#    define APP_OS "Windows"
#elif defined XMRIG_OS_IOS
#    define APP_OS "iOS"
#elif defined XMRIG_OS_MACOS
#    define APP_OS "macOS"
#elif defined XMRIG_OS_ANDROID
#    define APP_OS "Android"
#elif defined XMRIG_OS_LINUX
#    define APP_OS "Linux"
#elif defined XMRIG_OS_FREEBSD
#    define APP_OS "FreeBSD"
#elif defined XMRIG_OS_OPENBSD
#    define APP_OS "OpenBSD"
#elif defined XMRIG_OS_HAIKU
#    define APP_OS "Haiku"
#else
#    define APP_OS "Unknown OS"
#endif

#define STR(X) #X
#define STR2(X) STR(X)

#ifdef XMRIG_ARM
#   define APP_ARCH "ARMv" STR2(XMRIG_ARM)
#elif defined(XMRIG_RISCV)
#   define APP_ARCH "RISC-V"
#else
#   if defined(__x86_64__) || defined(__amd64__) || defined(_M_X64) || defined(_M_AMD64)
#       define APP_ARCH "x86-64"
#   else
#       define APP_ARCH "x86"
#   endif
#endif

#ifdef XMRIG_64_BIT
#   define APP_BITS "64 bit"
#else
#   define APP_BITS "32 bit"
#endif

#endif // XMRIG_VERSION_H
