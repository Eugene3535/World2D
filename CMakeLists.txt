cmake_minimum_required(VERSION 4.0.0 FATAL_ERROR)

set(CMAKE_CONFIGURATION_TYPES "Debug;Release" CACHE STRING "" FORCE)
project(World2D LANGUAGES C CXX)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)
set_property(GLOBAL PROPERTY PREDEFINED_TARGETS_FOLDER "CMake")

if(NOT DEFINED ENV{External})
    message(FATAL_ERROR "Environment variable External is not set")
endif()

set(EXTERNAL_SOURCE_DIR $ENV{External})
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>")

if(MSVC)
	string(APPEND CMAKE_RUNTIME_OUTPUT_DIRECTORY "/bin")
	string(APPEND CMAKE_LIBRARY_OUTPUT_DIRECTORY "/lib")
	string(APPEND CMAKE_ARCHIVE_OUTPUT_DIRECTORY "/lib")
else()
	set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
	set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
endif()

if(NOT DEFINED BUILD_SHARED_LIBS)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build using shared libraries")
endif()

set(LIB_TYPE_FOLDER "static")

if(BUILD_SHARED_LIBS)
	set(LIB_TYPE_FOLDER "shared")
endif()

if(WIN32)
    if(MSVC)
        set(EXTERNAL_INSTALL_DIR "${EXTERNAL_SOURCE_DIR}/install/msvc")
    elseif(MINGW)
        set(EXTERNAL_INSTALL_DIR "${EXTERNAL_SOURCE_DIR}/install/mingw")
    endif()
endif()

if(LINUX)
	set(EXTERNAL_INSTALL_DIR "${EXTERNAL_SOURCE_DIR}/install/linux")
endif()

if(NOT DEFINED EXTERNAL_INSTALL_DIR OR "${EXTERNAL_INSTALL_DIR}" STREQUAL "")
    message(FATAL_ERROR "EXTERNAL_INSTALL_DIR is not set or is empty")
endif()

foreach(lib glfw3 glad cglm EnTT unordered_dense)
	list(APPEND CMAKE_PREFIX_PATH "${EXTERNAL_INSTALL_DIR}/${LIB_TYPE_FOLDER}/${lib}")
endforeach()

foreach(lib glfw3 glad cglm EnTT unordered_dense)
	find_package(${lib} CONFIG REQUIRED)
endforeach()

if(WIN32)
	add_compile_definitions(NOMINMAX)
endif()

add_subdirectory(${PROJECT_SOURCE_DIR}/src)

if(MSVC)
	set_property(DIRECTORY ${PROJECT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT app)
endif()