# Builds for iOS with Apple's Command Line Tools and an iOS SDK, without Xcode.
# See docs/adr/0006. Pass -DKAWAI_IOS_SDK=<iPhoneOS15.5.sdk> -DKAWAI_IOS_ARCH=<armv7|arm64>.
set(CMAKE_TRY_COMPILE_PLATFORM_VARIABLES KAWAI_IOS_SDK KAWAI_IOS_ARCH)
set(CMAKE_SYSTEM_NAME iOS)
set(CMAKE_SYSTEM_PROCESSOR ${KAWAI_IOS_ARCH})
set(CMAKE_OSX_SYSROOT ${KAWAI_IOS_SDK})
set(CMAKE_OSX_ARCHITECTURES ${KAWAI_IOS_ARCH})
set(CMAKE_OSX_DEPLOYMENT_TARGET 9.3)
# An app cannot be linked the usual way until it is signed.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
# clang would stop at the incomplete C++ headers next to itself.
set(CMAKE_CXX_FLAGS_INIT "-nostdinc++ -isystem ${KAWAI_IOS_SDK}/usr/include/c++/v1")
set(CMAKE_OBJCXX_FLAGS_INIT "${CMAKE_CXX_FLAGS_INIT}")
