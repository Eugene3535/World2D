set(TARGET_NAME "app")

file(GLOB_RECURSE GAME_SRC_FILES CONFIGURE_DEPENDS
	${CMAKE_CURRENT_SOURCE_DIR}/*.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/*.hpp
)

file(GLOB SHADER_FILES
	${CMAKE_CURRENT_SOURCE_DIR}/shaders/*.vert
	${CMAKE_CURRENT_SOURCE_DIR}/shaders/*.frag
	${CMAKE_CURRENT_SOURCE_DIR}/shaders/*.geom
)

add_executable(${TARGET_NAME} ${GAME_SRC_FILES})
target_sources(${TARGET_NAME} PRIVATE ${SHADER_FILES})

source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${GAME_SRC_FILES})
source_group("shaders" FILES ${SHADER_FILES})

target_include_directories(${TARGET_NAME} PRIVATE
	${PROJECT_SOURCE_DIR}/src/app
	${EXTERNAL_SOURCE_DIR}/rapidxml
	${EXTERNAL_SOURCE_DIR}/stb
	${EXTERNAL_SOURCE_DIR}/imgui
)

target_link_libraries(${TARGET_NAME} PRIVATE
	glfw
	glad::glad
	cglm::cglm
	EnTT::EnTT
	ImGui
	unordered_dense::unordered_dense
)

if(MSVC)
    target_compile_options(${TARGET_NAME} PRIVATE /GR-)
else()
    target_compile_options(${TARGET_NAME} PRIVATE -fno-rtti)# -fno-exceptions (rapidxml throw errors fix)
endif()

target_compile_definitions(${TARGET_NAME} PRIVATE $<$<CONFIG:Debug>:DEBUG> CGLM_USE_ANONYMOUS_STRUCT)
target_compile_features(${TARGET_NAME} PUBLIC cxx_std_20)

add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different "${CMAKE_SOURCE_DIR}/res"             "$<TARGET_FILE_DIR:${TARGET_NAME}>/res"
	COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different "${CMAKE_SOURCE_DIR}/src/app/shaders" "$<TARGET_FILE_DIR:${TARGET_NAME}>/res/shaders"
	VERBATIM
)

if(WIN32 AND BUILD_SHARED_LIBS)
	if(MSVC)
		set(EXTERNAL_BIN_DIR "${EXTERNAL_SOURCE_DIR}/install/msvc/shared")

		add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E copy_if_different "${EXTERNAL_BIN_DIR}/cglm/bin/cglm-0$<$<CONFIG:Debug>:d>.dll" "$<TARGET_FILE_DIR:${TARGET_NAME}>/cglm-0$<$<CONFIG:Debug>:d>.dll"
			COMMAND ${CMAKE_COMMAND} -E copy_if_different "${EXTERNAL_BIN_DIR}/glad/bin/glad$<$<CONFIG:Debug>:d>.dll"   "$<TARGET_FILE_DIR:${TARGET_NAME}>/glad$<$<CONFIG:Debug>:d>.dll"
			COMMAND ${CMAKE_COMMAND} -E copy_if_different "${EXTERNAL_BIN_DIR}/glfw3/bin/glfw3$<$<CONFIG:Debug>:d>.dll" "$<TARGET_FILE_DIR:${TARGET_NAME}>/glfw3$<$<CONFIG:Debug>:d>.dll"
			VERBATIM
		)
	elseif(MINGW)
		set(EXTERNAL_BIN_DIR "${EXTERNAL_SOURCE_DIR}/install/mingw/shared")

		add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E copy_if_different "${EXTERNAL_BIN_DIR}/cglm/bin/libcglm-0$<$<CONFIG:Debug>:d>.dll" "$<TARGET_FILE_DIR:${TARGET_NAME}>/libcglm-0$<$<CONFIG:Debug>:d>.dll"
			COMMAND ${CMAKE_COMMAND} -E copy_if_different "${EXTERNAL_BIN_DIR}/glad/bin/libglad$<$<CONFIG:Debug>:d>.dll"   "$<TARGET_FILE_DIR:${TARGET_NAME}>/libglad$<$<CONFIG:Debug>:d>.dll"
			COMMAND ${CMAKE_COMMAND} -E copy_if_different "${EXTERNAL_BIN_DIR}/glfw3/bin/glfw3$<$<CONFIG:Debug>:d>.dll"    "$<TARGET_FILE_DIR:${TARGET_NAME}>/glfw3$<$<CONFIG:Debug>:d>.dll"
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
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/src/app
        VERBATIM
    )

else()
    message(WARNING "clang-format not found. 'format' target will not be available.")
endif()