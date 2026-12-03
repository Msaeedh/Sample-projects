cmake_minimum_required(VERSION 3.20)
project(MirrorTCP VERSION 1.0 LANGUAGES CXX)

find_package(Qt6 6.4 REQUIRED COMPONENTS Quick QuickControls2 Network)
include(common/targets.cmake)

add_subdirectory(practice_tcp_client)
add_subdirectory(practice_tcp_server)

include(CTest)
if(BUILD_TESTING)
    add_executable(mirror-tcp-transport-test tests/transport.cpp)
    target_link_libraries(mirror-tcp-transport-test PRIVATE mirror-transport)
    add_test(NAME mirror-tcp-transport COMMAND mirror-tcp-transport-test)
    set_tests_properties(mirror-tcp-transport PROPERTIES TIMEOUT 20)
endif()
