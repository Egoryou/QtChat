cmake_minimum_required(VERSION 3.16)

project(QtChatServer)

find_package(Qt6 REQUIRED COMPONENTS Core Network Sql)

qt_standard_project_setup()

add_executable(QtChatServer
        main.cpp
        ChatServer.h
        ChatServer.cpp
        ClientConnection.h
        ClientConnection.cpp
        IDatabase.h
        Database.h
        Database.cpp
)

target_link_libraries(QtChatServer PRIVATE
        Qt6::Core
        Qt6::Network
        Qt6::Sql
        QtChatCommon
)
