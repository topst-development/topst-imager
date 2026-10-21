# Cross-compilation toolchain for 64-bit Arm Linux (arm64 / aarch64).
#
# Host: Debian or Ubuntu x86_64 with a gcc-aarch64-linux-gnu cross compiler.
#
# The target libraries come from an arm64 sysroot. Point to it with either
#   -DTOPST_AARCH64_SYSROOT=/path/to/sysroot   or
#   the TOPST_AARCH64_SYSROOT environment variable.
# scripts/create-arm64-sysroot.sh builds a suitable one with debootstrap.
#
# Typical use:
#   cmake -S . -B build/arm64 \
#       -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/aarch64-linux-gnu.cmake \
#       -DTOPST_AARCH64_SYSROOT=/opt/sysroot-arm64 \
#       -DCMAKE_PREFIX_PATH=<Qt for linux_gcc_arm64> \
#       -DQT_HOST_PATH=<Qt for linux_gcc_64>
#
# Qt for Linux arm64 from the Qt installer or aqtinstall is built against a
# recent glibc/libstdc++ (Ubuntu 24.04 level), so the sysroot must be at least
# that new. Linking against an older sysroot fails with undefined
# GLIBC_2.38 / GLIBCXX_3.4.32 references.

set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

set(TOPST_CROSS_TRIPLE aarch64-linux-gnu)

# Use the newest installed cross compiler (g++-14 ... g++-11), else the default.
set(TOPST_CROSS_GXX "")
foreach(_version 14 13 12 11)
    find_program(_gxx ${TOPST_CROSS_TRIPLE}-g++-${_version})
    if(_gxx)
        set(TOPST_CROSS_GXX "${_gxx}")
        set(TOPST_CROSS_GCC_VERSION ${_version})
        unset(_gxx CACHE)
        break()
    endif()
    unset(_gxx CACHE)
endforeach()
if(TOPST_CROSS_GXX)
    set(CMAKE_CXX_COMPILER ${TOPST_CROSS_TRIPLE}-g++-${TOPST_CROSS_GCC_VERSION})
    set(CMAKE_C_COMPILER ${TOPST_CROSS_TRIPLE}-gcc-${TOPST_CROSS_GCC_VERSION})
else()
    set(CMAKE_CXX_COMPILER ${TOPST_CROSS_TRIPLE}-g++)
    set(CMAKE_C_COMPILER ${TOPST_CROSS_TRIPLE}-gcc)
endif()

if(NOT TOPST_AARCH64_SYSROOT AND DEFINED ENV{TOPST_AARCH64_SYSROOT})
    set(TOPST_AARCH64_SYSROOT "$ENV{TOPST_AARCH64_SYSROOT}")
endif()

if(TOPST_AARCH64_SYSROOT)
    set(CMAKE_SYSROOT "${TOPST_AARCH64_SYSROOT}")
    set(CMAKE_LIBRARY_ARCHITECTURE ${TOPST_CROSS_TRIPLE})

    # An older cross g++ ships an older libstdc++. Link against the newer one
    # from the sysroot so symbols Qt needs (GLIBCXX_3.4.32) resolve.
    file(GLOB _sysroot_gcc_dirs
        "${TOPST_AARCH64_SYSROOT}/usr/lib/gcc/${TOPST_CROSS_TRIPLE}/*")
    list(SORT _sysroot_gcc_dirs ORDER DESCENDING)
    set(_sysroot_link_flags "")
    if(_sysroot_gcc_dirs)
        list(GET _sysroot_gcc_dirs 0 _sysroot_gcc_dir)
        set(_sysroot_link_flags "-L${_sysroot_gcc_dir} ")
    endif()
    # The cross compiler also searches its own, older glibc first. Put the
    # sysroot libraries ahead of it so libc resolves to the sysroot's version.
    set(_sysroot_link_flags
        "${_sysroot_link_flags}-L${TOPST_AARCH64_SYSROOT}/usr/lib/${TOPST_CROSS_TRIPLE} -L${TOPST_AARCH64_SYSROOT}/lib/${TOPST_CROSS_TRIPLE} -Wl,-rpath-link,${TOPST_AARCH64_SYSROOT}/usr/lib/${TOPST_CROSS_TRIPLE} -Wl,-rpath-link,${TOPST_AARCH64_SYSROOT}/lib/${TOPST_CROSS_TRIPLE}")
    set(CMAKE_EXE_LINKER_FLAGS_INIT "${_sysroot_link_flags}")
    set(CMAKE_SHARED_LINKER_FLAGS_INIT "${_sysroot_link_flags}")
else()
    # Debian/Ubuntu multiarch (dpkg --add-architecture arm64) on a host whose
    # glibc is new enough for the Qt build in use.
    set(CMAKE_LIBRARY_ARCHITECTURE ${TOPST_CROSS_TRIPLE})
    set(CMAKE_EXE_LINKER_FLAGS_INIT
        "-Wl,-rpath-link,/usr/lib/${TOPST_CROSS_TRIPLE}")
    set(CMAKE_SHARED_LINKER_FLAGS_INIT
        "-Wl,-rpath-link,/usr/lib/${TOPST_CROSS_TRIPLE}")
endif()

# Never run target programs from the host, but search the sysroot and the Qt
# prefix for headers, libraries and packages.
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY BOTH)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE BOTH)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE BOTH)
