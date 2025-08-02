set(TEST_TARGET_NAME archive_search_test)

find_package(Qt5 REQUIRED COMPONENTS Test)

set(TEST_SOURCES
    test_main.cpp
    testsearchtask.cpp
    testsearchinzip.cpp
    mockfile.cpp
    ../searchtask.cpp
    ../searchinzip.cpp
    ../searchinarchiveinterface.cpp
)

set(TEST_HEADERS
    testsearchtask.h
    mockfile.h
    testsearchinzip.h
    ../searchtask.h
    ../searchinzip.h
    ../searchinarchiveinterface.h
)

add_executable(${TEST_TARGET_NAME} ${TEST_SOURCES} ${TEST_HEADERS})

target_link_libraries("${TEST_TARGET_NAME}"
    PUBLIC
        libzip::zip
    PRIVATE
        Qt5::Test
)

option(BUILD_TESTS "Build the tests" ON)

if(BUILD_TESTS)
    add_test(NAME ${TEST_TARGET_NAME} COMMAND ${TEST_TARGET_NAME})
endif()
