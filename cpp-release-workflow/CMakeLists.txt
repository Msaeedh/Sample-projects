cmake_minimum_required(VERSION 3.20)
project(LogTally VERSION 1.0.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CTest)

add_executable(log-tally src/main.cpp)
target_compile_features(log-tally PRIVATE cxx_std_17)
set_target_properties(log-tally PROPERTIES CXX_EXTENSIONS OFF)
target_compile_definitions(log-tally PRIVATE LOG_TALLY_VERSION="${PROJECT_VERSION}")

if(MSVC)
    target_compile_options(log-tally PRIVATE /W4 /permissive-)
else()
    target_compile_options(log-tally PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(BUILD_TESTING)
    add_test(NAME log-tally.cli
        COMMAND "${CMAKE_COMMAND}"
            "-DPROGRAM=$<TARGET_FILE:log-tally>"
            "-DSAMPLE=${CMAKE_CURRENT_SOURCE_DIR}/tests/sample.log"
            "-DVERSION=${PROJECT_VERSION}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli.cmake")
endif()

install(TARGETS log-tally RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
install(FILES README.md DESTINATION ".")

set(CPACK_PACKAGE_NAME "log-tally")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "A small CLI for counting log records by severity")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
string(TOLOWER "${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}" platform)
set(CPACK_PACKAGE_FILE_NAME "${CPACK_PACKAGE_NAME}-${PROJECT_VERSION}-${platform}")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
set(CPACK_PACKAGE_CHECKSUM SHA256)
if(WIN32)
    set(CPACK_GENERATOR ZIP)
else()
    set(CPACK_GENERATOR TGZ)
endif()
include(CPack)
