set(TARGET_NAME "ImGui")

add_library(${TARGET_NAME} STATIC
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

target_include_directories(${TARGET_NAME} PRIVATE 
	${EXTERNAL_SOURCE_DIR}/imgui
	${EXTERNAL_SOURCE_DIR}/imgui/backends
)

target_link_libraries(${TARGET_NAME} PRIVATE glfw)