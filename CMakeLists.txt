cmake_minimum_required(VERSION 3.10)
project(EV_HUD_System CXX)

set(CMAKE_CXX_STANDARD 17)

# MinGW Specific: Ensure we don't use MSVC-specific flags
if(WIN32 AND NOT MSVC)
    add_definitions(-D_WIN32_WINNT=0x0601) # Target Windows 7+
endif()

# Find Dependencies
find_package(PkgConfig REQUIRED)
pkg_check_modules(GLFW REQUIRED glfw3)
pkg_check_modules(GLEW REQUIRED glew)

# ImGui Source Files
set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/imgui)
set(IMGUI_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

# Include directories
include_directories(
    include 
    ${GLFW_INCLUDE_DIRS} 
    ${GLEW_INCLUDE_DIRS}
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)

# Executable
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
add_executable(ev_hud src/main.cpp ${IMGUI_SOURCES})

# Link Libraries
target_link_libraries(ev_hud 
    ${GLFW_LIBRARIES} 
    ${GLEW_LIBRARIES} 
    opengl32 
    ws2_32
)

# Compile flags
target_compile_options(ev_hud PRIVATE -Wall -Wextra)
