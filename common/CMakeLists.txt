cmake_minimum_required(VERSION 3.16)

project(QtChatCommon)

find_package(Qt6 REQUIRED COMPONENTS Core)

add_library(QtChatCommon STATIC
        ChatRules.h
        ChatRules.cpp
)

target_link_libraries(QtChatCommon PUBLIC Qt6::Core)
target_include_directories(QtChatCommon PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
