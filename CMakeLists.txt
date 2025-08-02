cmake_minimum_required(VERSION 3.15 FATAL_ERROR)

project(archive_search)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_CXX_STANDARD 17)

find_package(Qt5 REQUIRED COMPONENTS Core Widgets Network Test)

if (WIN32)
    SET(ZLIB_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third-part/zlib/include")
    SET(ZLIB_LIBRARY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third-part/zlib/lib")
    add_library(zlib::zlib STATIC IMPORTED)
    set_target_properties(zlib::zlib PROPERTIES
        IMPORTED_LOCATION_DEBUG "${ZLIB_LIBRARY_DIR}/zlibd.lib"
        IMPORTED_LOCATION_RELEASE "${ZLIB_LIBRARY_DIR}/zlib.lib"
        INTERFACE_INCLUDE_DIRECTORIES "${ZLIB_INCLUDE_DIR}"
    )

    SET(LIBZIP_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third-part/libzip/include")
    SET(LIBZIP_LIBRARY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third-part/libzip/lib")
    add_library(libzip::zip STATIC IMPORTED)
    target_compile_definitions(libzip::zip INTERFACE ZIP_STATIC)
    set_target_properties(libzip::zip PROPERTIES
        IMPORTED_LOCATION_DEBUG "${LIBZIP_LIBRARY_DIR}/zipd.lib"
        IMPORTED_LOCATION_RELEASE "${LIBZIP_LIBRARY_DIR}/zip.lib"
        INTERFACE_INCLUDE_DIRECTORIES "${LIBZIP_INCLUDE_DIR};${LIBZIP_INCLUDE_DIR}/libzip"
    )
    target_link_libraries(libzip::zip INTERFACE zlib::zlib)
else ()
    find_package(libzip REQUIRED)
endif ()

include_directories(${LIBRARY_OUTPUT_DIRECTORY})

set(SOURCES
    main.cpp
    mainwindow.cpp
    searchinarchiveinterface.cpp
    searchinzip.cpp
    systemhelper.cpp
    searchtask.cpp
    processpool.cpp
    extractprocesspool.cpp
    #qlogger.cpp
)
set(HEADERS
    mainwindow.h
    searchinarchiveinterface.h
    searchinzip.h
    systemhelper.h
    searchtask.h
    processpool.h
    extractprocesspool.h
    #qlogger.h
)
qt5_wrap_ui(mainwindow_UIS_H mainwindow.ui)

set(UIS_H
    ${mainwindow_UIS_H}
)
add_executable("${PROJECT_NAME}" ${SOURCES} ${HEADERS} ${UIS_H})

enable_testing()
add_subdirectory(tests)

target_link_libraries("${PROJECT_NAME}"
    PUBLIC
        libzip::zip
    PRIVATE
        Qt5::Core
        Qt5::Gui
        Qt5::Widgets        
        Qt5::Network
)
