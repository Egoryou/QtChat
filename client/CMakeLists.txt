cmake_minimum_required(VERSION 3.16)

project(QtChatClient)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Network)

qt_standard_project_setup()

add_executable(QtChatClient
        main.cpp
        LoginWindow.h
        LoginWindow.cpp
        ChatWindow.h
        ChatWindow.cpp
        NetworkClient.h
        NetworkClient.cpp
)

target_link_libraries(QtChatClient PRIVATE
        Qt6::Core
        Qt6::Widgets
        Qt6::Network
        QtChatCommon
)

if(WIN32)
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${Qt6_DIR}/../../../bin")

    if(WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET QtChatClient POST_BUILD
                COMMAND "${WINDEPLOYQT_EXECUTABLE}" "$<TARGET_FILE:QtChatClient>"
                COMMENT "Deploying Qt runtime dependencies"
        )
    endif()
endif()
