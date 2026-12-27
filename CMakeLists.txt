# CMake build for MEDIAtoVIRCON, an alternative to the base Makefile (the two
# never share build products; ./build belongs to the Makefile).
#
#   cmake -S . -B build-cmake        (MSYS2/MinGW: add -G "MSYS Makefiles")
#   cmake --build build-cmake
#   ctest --test-dir build-cmake
#   cmake --install build-cmake      (may need sudo / an elevated shell)
#   cmake --build build-cmake --target uninstall
#   cpack --config build-cmake/CPackConfig.cmake
#
# Needs pkg-config and FFmpeg 5.1+.
# -DM2V_ALIASES="PNGtoVTEX;WAVtoVSND" chooses the aliases (empty: none).

cmake_minimum_required(VERSION 3.13...3.31)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
    message(FATAL_ERROR "MEDIAtoVIRCON: in-source CMake builds are not supported "
        "(they would overwrite the Makefile): cmake -S . -B build-cmake")
endif()
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# version: single source is inc/MEDIAtoVIRCON.h
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/inc/MEDIAtoVIRCON.h" M2V_LINE
     REGEX "^#define[ \t]+VERSION[ \t]+\"[^\"]*\"")
string(REGEX REPLACE "^#define[ \t]+VERSION[ \t]+\"([^\"]*)\".*" "\\1" M2V_VERSION "${M2V_LINE}")
if(NOT M2V_VERSION)
    message(FATAL_ERROR "MEDIAtoVIRCON: could not read VERSION from inc/MEDIAtoVIRCON.h")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
             "${CMAKE_CURRENT_SOURCE_DIR}/inc/MEDIAtoVIRCON.h")
if(M2V_VERSION MATCHES "^([0-9][0-9][0-9][0-9])([0-9][0-9])([0-9][0-9])")
    set(M2V_NUMERIC "${CMAKE_MATCH_1}.${CMAKE_MATCH_2}.${CMAKE_MATCH_3}")
else()
    set(M2V_NUMERIC "0.0.0")
endif()

project(MEDIAtoVIRCON VERSION ${M2V_NUMERIC}
        DESCRIPTION "All-in-one media converter for the Vircon32 fantasy console"
        HOMEPAGE_URL "https://github.com/wedge1020/MEDIAtoVIRCON"
        LANGUAGES C)

if(MSVC)
    message(FATAL_ERROR "MEDIAtoVIRCON: build with GCC or Clang (on Windows: MSYS2 + MinGW-w64)")
endif()

if(WIN32 AND CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    get_filename_component(M2V_PF "${CMAKE_INSTALL_PREFIX}" DIRECTORY)
    set(CMAKE_INSTALL_PREFIX "${M2V_PF}/Vircon32" CACHE PATH "Install prefix" FORCE)
endif()
include(GNUInstallDirs)
if(WIN32)
    set(M2V_BINDIR "v32tools")
    set(M2V_MANDIR "v32tools/docs/MEDIAtoVIRCON/man")
    set(M2V_DOCDIR "v32tools/docs/MEDIAtoVIRCON")
else()
    set(M2V_BINDIR "${CMAKE_INSTALL_BINDIR}")
    set(M2V_MANDIR "${CMAKE_INSTALL_MANDIR}")
    set(M2V_DOCDIR "Vircon32/v32tools/docs/MEDIAtoVIRCON")
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(AV REQUIRED libavformat>=59.27 libavcodec>=59.37 libswscale>=6.7 libswresample>=4.7 libavutil>=57.28)

add_executable(MEDIAtoVIRCON
    src/main.c src/formats.c src/util.c src/image.c src/sound.c src/tone.c src/mp3.c src/v32synth.c src/map.c src/tmx.c)
set_target_properties(MEDIAtoVIRCON PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS ON)
target_include_directories(MEDIAtoVIRCON PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/inc" ${AV_INCLUDE_DIRS})
target_compile_options(MEDIAtoVIRCON PRIVATE -Wall -Wextra ${AV_CFLAGS_OTHER})
# the full link flags of pkg-config: they carry the library search paths too
target_link_libraries(MEDIAtoVIRCON PRIVATE ${AV_LDFLAGS})
if(UNIX)
    target_link_libraries(MEDIAtoVIRCON PRIVATE m)
endif()
if(WIN32)
    target_link_libraries(MEDIAtoVIRCON PRIVATE shell32)
endif()

message(STATUS "******** MEDIAtoVIRCON ********")
message(STATUS "Version: ${M2V_VERSION}")
message(STATUS "FFmpeg: libavformat ${AV_libavformat_VERSION}, libswscale ${AV_libswscale_VERSION}")
message(STATUS "Install prefix: ${CMAKE_INSTALL_PREFIX} (program in ${M2V_BINDIR})")

option(M2V_INSTALL_DLLS "Windows: install the DLLs MEDIAtoVIRCON loads (FFmpeg's too) beside it" OFF)
# On Windows the DLLs the programs load from the toolchain (none when they are
# linked -static) are installed beside them: cmake/V32WindowsRuntime.cmake.
# CMake does not do this when cross-compiling (from Linux, say).
# Off by default: those are FFmpeg's, whose build carries licence terms of its own,
# so MEDIAtoVIRCON runs from the MSYS2 environment instead (as the release zip does).
# -DM2V_INSTALL_DLLS=ON copies them for a computer of your own.
if(WIN32 AND NOT CMAKE_CROSSCOMPILING AND M2V_INSTALL_DLLS)
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/V32WindowsRuntime.cmake")
    install(TARGETS MEDIAtoVIRCON
            RUNTIME_DEPENDENCIES ${V32_WINDOWS_RUNTIME_OPTIONS}
            RUNTIME DESTINATION "${M2V_BINDIR}")
else()
    install(TARGETS MEDIAtoVIRCON RUNTIME DESTINATION "${M2V_BINDIR}")
endif()
set(M2V_ALIASES "PNGtoVTEX;JPGtoVTEX;JPEGtoVTEX;GIFtoVTEX;BMPtoVTEX;TGAtoVTEX;WAVtoVSND;MP3toVSND;OGGtoVSND;FLACtoVSND;M4AtoVSND;MIDtoTONE;MIDtoVSND;TONEtoVSND;TONEtoWAV;TONEtoMP3;TMXtoVMAP"
    CACHE STRING "Format-named aliases (<FMT>toVTEX, <FMT>toVSND)")
foreach(alias IN LISTS M2V_ALIASES)
    if(WIN32)
        install(PROGRAMS "$<TARGET_FILE:MEDIAtoVIRCON>" DESTINATION "${M2V_BINDIR}"
                RENAME "${alias}.exe")
    else()
        set(link "${CMAKE_CURRENT_BINARY_DIR}/aliases/${alias}")
        file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/aliases")
        execute_process(COMMAND "${CMAKE_COMMAND}" -E create_symlink MEDIAtoVIRCON "${link}")
        install(FILES "${link}" DESTINATION "${M2V_BINDIR}")
    endif()
endforeach()
install(FILES man/man1/MEDIAtoVIRCON.1 DESTINATION "${M2V_MANDIR}/man1")
install(FILES README.md README.es.md README.fr.md CHANGES.md LICENSE DESTINATION "${M2V_DOCDIR}")

if(NOT TARGET uninstall)
    configure_file(cmake/cmake_uninstall.cmake.in
                   "${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake" @ONLY)
    add_custom_target(uninstall
        COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake")
endif()

option(BUILD_TESTING "Define the ctest tests" ON)
if(BUILD_TESTING)
    enable_testing()
    add_test(NAME version COMMAND MEDIAtoVIRCON --version)
    set_tests_properties(version PROPERTIES PASS_REGULAR_EXPRESSION "${M2V_VERSION}")
    find_program(M2V_SH NAMES sh bash)
    if(M2V_SH)
        add_test(NAME regression COMMAND "${M2V_SH}"
                 "${CMAKE_CURRENT_SOURCE_DIR}/tests/run_tests.sh" "$<TARGET_FILE:MEDIAtoVIRCON>")
    endif()
endif()

set(CPACK_PACKAGE_NAME "MEDIAtoVIRCON")
set(CPACK_PACKAGE_VENDOR "Matthew Haas")
set(CPACK_PACKAGE_CONTACT "Matthew Haas")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${PROJECT_DESCRIPTION}")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
string(TOLOWER "${CMAKE_SYSTEM_NAME}" M2V_OS)
set(CPACK_PACKAGE_FILE_NAME "MEDIAtoVIRCON-${M2V_VERSION}-${M2V_OS}-${CMAKE_SYSTEM_PROCESSOR}")
if(WIN32)
    set(CPACK_GENERATOR "ZIP")
elseif(M2V_OS STREQUAL "linux")
    set(CPACK_GENERATOR "TGZ;DEB")
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
else()
    set(CPACK_GENERATOR "TGZ")
endif()
include(CPack)
