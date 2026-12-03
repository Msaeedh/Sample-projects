cmake_minimum_required(VERSION 3.16)
project(ChatRoom VERSION 1.0 LANGUAGES CXX)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Network)
qt_standard_project_setup()

qt_add_executable(ChatRoom src/main.cpp src/chatsession.cpp src/chatsession.h)
target_compile_features(ChatRoom PRIVATE cxx_std_17)
target_link_libraries(ChatRoom PRIVATE
    Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Network)
qt_add_resources(ChatRoom chatroom_ui PREFIX "/chatroom" FILES
    qml/Main.qml qml/ActionButton.qml qml/MessageBubble.qml)
set_target_properties(ChatRoom PROPERTIES WIN32_EXECUTABLE TRUE MACOSX_BUNDLE TRUE)

include(CTest)
if(BUILD_TESTING)
    qt_add_executable(ChatRoomSessionTest tests/session_test.cpp src/chatsession.cpp src/chatsession.h)
    target_compile_features(ChatRoomSessionTest PRIVATE cxx_std_17)
    target_include_directories(ChatRoomSessionTest PRIVATE src)
    target_link_libraries(ChatRoomSessionTest PRIVATE Qt6::Core Qt6::Network)
    add_test(NAME ChatRoom.session COMMAND ChatRoomSessionTest)
    add_test(NAME ChatRoom.window COMMAND ChatRoom --smoke)
    set_tests_properties(ChatRoom.window PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
endif()
