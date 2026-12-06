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
        set(EXTERNAL_INSTALL "${EXTERNAL_SOURCE_DIR}/install/msvc")
    elseif(MINGW)
        set(EXTERNAL_INSTALL "${EXTERNAL_SOURCE_DIR}/install/mingw")
    endif()

    foreach(lib glfw3 glad cglm EnTT unordered_dense)
        list(APPEND CMAKE_PREFIX_PATH "${EXTERNAL_INSTALL}/${LIB_TYPE_FOLDER}/${lib}")
    endforeach()
endif()

if(LINUX)
	set(EXTERNAL_INSTALL "${EXTERNAL_SOURCE_DIR}/install/linux")
	
	foreach(lib glfw3 glad cglm EnTT unordered_dense)
        list(APPEND CMAKE_PREFIX_PATH "${EXTERNAL_INSTALL}/${LIB_TYPE_FOLDER}/${lib}")
    endforeach()
endif()

foreach(lib glfw3 glad cglm EnTT unordered_dense)
	find_package(${lib} CONFIG REQUIRED)
endforeach()

add_library(ImGui STATIC
	${EXTERNAL_SOURCE_DIR}/imgui/imgui.cpp
	${EXTERNAL_SOURCE_DIR}/imgui/imgui.h
	${EXTERNAL_SOURCE_DIR}/imgui/backends/imgui_impl_glfw.cpp
	${EXTERNAL_SOURCE_DIR}/imgui/backends/imgui_impl_glfw.h
	${EXTERNAL_SOURCE_DIR}/imgui/backends/imgui_impl_opengl3.cpp
	${EXTERNAL_SOURCE_DIR}/imgui/backends/imgui_impl_opengl3.h
	${EXTERNAL_SOURCE_DIR}/imgui/imgui_demo.cpp
	${EXTERNAL_SOURCE_DIR}/imgui/imgui_tables.cpp
	${EXTERNAL_SOURCE_DIR}/imgui/imgui_widgets.cpp
	${EXTERNAL_SOURCE_DIR}/imgui/imgui_draw.cpp
)

target_include_directories(ImGui PUBLIC 
	${EXTERNAL_SOURCE_DIR}/imgui
	${EXTERNAL_SOURCE_DIR}/imgui/backends
)

target_link_libraries(ImGui PRIVATE glfw)

file(GLOB_RECURSE GAME_SRC_FILES CONFIGURE_DEPENDS
	${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/src/*.hpp
)

file(GLOB SHADER_FILES
	${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/*.vert
	${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/*.frag
	${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/*.geom
)

add_executable(${PROJECT_NAME} ${GAME_SRC_FILES})

target_sources(${PROJECT_NAME} PRIVATE ${SHADER_FILES})
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/src" FILES ${GAME_SRC_FILES})
source_group("shaders" FILES ${SHADER_FILES})

target_include_directories(${PROJECT_NAME} PRIVATE
	${PROJECT_SOURCE_DIR}/src
	${EXTERNAL_SOURCE_DIR}/rapidxml
	${EXTERNAL_SOURCE_DIR}/stb
	${EXTERNAL_SOURCE_DIR}/imgui
)

target_link_libraries(${PROJECT_NAME} PRIVATE
	glfw
	glad::glad
	cglm::cglm
	EnTT::EnTT
	ImGui
	unordered_dense::unordered_dense
)

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /GR-)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -fno-rtti)# -fno-exceptions (rapidxml throw errors fix)
endif()

target_compile_definitions(${PROJECT_NAME} PRIVATE $<$<CONFIG:Debug>:DEBUG> CGLM_USE_ANONYMOUS_STRUCT)
target_compile_features(${PROJECT_NAME} PUBLIC cxx_std_20)

if(WIN32)
	add_compile_definitions(NOMINMAX)
endif()

if(MSVC)
	set_property(DIRECTORY ${PROJECT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT ${PROJECT_NAME})
endif()

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different "${CMAKE_SOURCE_DIR}/res"         "$<TARGET_FILE_DIR:${PROJECT_NAME}>/res"
	COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different "${CMAKE_SOURCE_DIR}/src/shaders" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/res/shaders"
	VERBATIM
)

if(WIN32 AND BUILD_SHARED_LIBS)
	if(MSVC)
		set(EXTERNAL_BIN_DIR "${EXTERNAL_SOURCE_DIR}/install/msvc/shared")

		add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E copy_if_different "${EXTERNAL_BIN_DIR}/cglm/bin/cglm-0$<$<CONFIG:Debug>:d>.dll" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/cglm-0$<$<CONFIG:Debug>:d>.dll"
			COMMAND ${CMAKE_COMMAND} -E copy_if_different "${EXTERNAL_BIN_DIR}/glad/bin/glad$<$<CONFIG:Debug>:d>.dll"   "$<TARGET_FILE_DIR:${PROJECT_NAME}>/glad$<$<CONFIG:Debug>:d>.dll"
			COMMAND ${CMAKE_COMMAND} -E copy_if_different "${EXTERNAL_BIN_DIR}/glfw3/bin/glfw3$<$<CONFIG:Debug>:d>.dll" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/glfw3$<$<CONFIG:Debug>:d>.dll"
			VERBATIM
		)
	elseif(MINGW)
		set(EXTERNAL_BIN_DIR "${EXTERNAL_SOURCE_DIR}/install/mingw/shared")

		add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E copy_if_different "${EXTERNAL_BIN_DIR}/cglm/bin/libcglm-0$<$<CONFIG:Debug>:d>.dll" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/libcglm-0$<$<CONFIG:Debug>:d>.dll"
			COMMAND ${CMAKE_COMMAND} -E copy_if_different "${EXTERNAL_BIN_DIR}/glad/bin/libglad$<$<CONFIG:Debug>:d>.dll"   "$<TARGET_FILE_DIR:${PROJECT_NAME}>/libglad$<$<CONFIG:Debug>:d>.dll"
			COMMAND ${CMAKE_COMMAND} -E copy_if_different "${EXTERNAL_BIN_DIR}/glfw3/bin/glfw3$<$<CONFIG:Debug>:d>.dll"    "$<TARGET_FILE_DIR:${PROJECT_NAME}>/glfw3$<$<CONFIG:Debug>:d>.dll"
			VERBATIM
		)
	endif()
endif()


# Running as: cmake --build build/<config> --target format
find_program(CLANG_FORMAT_EXECUTABLE NAMES clang-format)

if(CLANG_FORMAT_EXECUTABLE)
    add_custom_target(format
        COMMAND ${CLANG_FORMAT_EXECUTABLE} -i ${GAME_SRC_FILES}
        COMMENT "Running clang-format on all source files"
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/src
        VERBATIM
    )

else()
    message(WARNING "clang-format not found. 'format' target will not be available.")
endif()