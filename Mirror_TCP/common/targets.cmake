include_guard(GLOBAL)

set(MIRROR_ROOT "${CMAKE_CURRENT_LIST_DIR}/..")

add_library(mirror-transport STATIC "${MIRROR_ROOT}/common/endpoint.cpp" "${MIRROR_ROOT}/common/endpoint.h")
set_target_properties(mirror-transport PROPERTIES AUTOMOC ON)
target_include_directories(mirror-transport PUBLIC "${MIRROR_ROOT}/common")
target_compile_features(mirror-transport PUBLIC cxx_std_17)
target_link_libraries(mirror-transport PUBLIC Qt6::Network)

function(add_mirror_app target server_mode)
    qt_add_executable(${target} "${MIRROR_ROOT}/common/main.cpp")
    target_compile_definitions(${target} PRIVATE MIRROR_SERVER=${server_mode})
    target_link_libraries(${target} PRIVATE mirror-transport Qt6::Quick Qt6::QuickControls2)
    qt_add_resources(${target} mirror_ui
        PREFIX "/mirror"
        BASE "${MIRROR_ROOT}/qml"
        FILES "${MIRROR_ROOT}/qml/Main.qml")
    set_target_properties(${target} PROPERTIES WIN32_EXECUTABLE ON MACOSX_BUNDLE ON)
endfunction()
