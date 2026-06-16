cmake_minimum_required(VERSION 3.16)

project(QtChatTests)

find_package(Qt6 REQUIRED COMPONENTS Core Network Test)

qt_standard_project_setup()

add_executable(QtChatRulesTests
        ChatRulesTests.cpp
)

target_link_libraries(QtChatRulesTests PRIVATE
        Qt6::Core
        Qt6::Test
        QtChatCommon
)

add_test(NAME QtChatRulesTests COMMAND QtChatRulesTests)

add_executable(QtClientConnectionTests
        ClientConnectionTests.cpp
        ../server/ClientConnection.h
        ../server/ClientConnection.cpp
        ../server/IDatabase.h
)

target_include_directories(QtClientConnectionTests PRIVATE
        ../server
        ../common
)

target_link_libraries(QtClientConnectionTests PRIVATE
        Qt6::Core
        Qt6::Network
        Qt6::Test
        QtChatCommon
)

add_test(NAME QtClientConnectionTests COMMAND QtClientConnectionTests)

if(WIN32)
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${Qt6_DIR}/../../../bin")

    if(WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET QtChatRulesTests POST_BUILD
                COMMAND "${WINDEPLOYQT_EXECUTABLE}" "$<TARGET_FILE:QtChatRulesTests>"
                COMMENT "Deploying Qt runtime dependencies for tests"
        )

        add_custom_command(TARGET QtClientConnectionTests POST_BUILD
                COMMAND "${WINDEPLOYQT_EXECUTABLE}" "$<TARGET_FILE:QtClientConnectionTests>"
                COMMENT "Deploying Qt runtime dependencies for client connection tests"
        )
    endif()
endif()
