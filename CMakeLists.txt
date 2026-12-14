
cmake_minimum_required(VERSION 3.20)
project(GLSolution CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Choose the type of build." FORCE)
endif()

# Find system OpenGL
find_package(OpenGL REQUIRED)

# Force GCC to treat .ixx extension as standard C++ files
set_source_files_properties(
    OpenGL.SharedModule/src/abstraction/OpenGlShape.hpp
    OpenGL.SharedModule/src/abstraction/Drawer.hpp
    OpenGL.SharedModule/src/abstraction/SharedModule.hpp
    PROPERTIES LANGUAGE CXX
)

#-------------------------------------------------------------------------------
# OpenGL.SharedModule (Static Library)
#-------------------------------------------------------------------------------

add_library(OpenGL.SharedModule STATIC
    OpenGL.SharedModule/src/glad.c
    OpenGL.SharedModule/src/stb_image.cpp
    OpenGL.SharedModule/src/imgui/imgui.cpp
    OpenGL.SharedModule/src/imgui/imgui_demo.cpp
    OpenGL.SharedModule/src/imgui/imgui_draw.cpp
    OpenGL.SharedModule/src/imgui/imgui_impl_glfw.cpp
    OpenGL.SharedModule/src/imgui/imgui_impl_opengl3.cpp
    OpenGL.SharedModule/src/imgui/imgui_stdlib.cpp
    OpenGL.SharedModule/src/imgui/imgui_tables.cpp
    OpenGL.SharedModule/src/imgui/imgui_widgets.cpp
    OpenGL.SharedModule/src/implementation/Drawer.cpp
    OpenGL.SharedModule/src/implementation/OpenGlShape.cpp
    OpenGL.SharedModule/src/implementation/SharedModule.cpp
    OpenGL.SharedModule/src/abstraction/OpenGlShape.hpp
    OpenGL.SharedModule/src/abstraction/Drawer.hpp
    OpenGL.SharedModule/src/abstraction/SharedModule.hpp
)

target_include_directories(OpenGL.SharedModule PUBLIC
    OpenGL.SharedModule/dependencies/include
    OpenGL.SharedModule/dependencies/include/imgui
    OpenGL.SharedModule/dependencies/include/imgui/backends
    OpenGL.SharedModule/dependencies/include/glad
    OpenGL.SharedModule/dependencies/include/GLFW
)

target_link_libraries(OpenGL.SharedModule PUBLIC
    OpenGL::GL
)

#-------------------------------------------------------------------------------
# Automatically find all C++ and C source files in UnderwaterWorld
# CONFIGURE_DEPENDS makes CMake detect newly added source files
#-------------------------------------------------------------------------------

file(GLOB UNDERWATERWORLD_SOURCES CONFIGURE_DEPENDS
    "UnderwaterWorld/*.cpp"
    "UnderwaterWorld/*.c"
    "UnderwaterWorld/**/*.cpp"
    "UnderwaterWorld/**/*.c"
)

# Display detected source files in CMake output
message(STATUS "Detected UnderwaterWorld source files:")
foreach(source_file ${UNDERWATERWORLD_SOURCES})
    message(STATUS "  ${source_file}")
endforeach()

#-------------------------------------------------------------------------------
# Main executable
#-------------------------------------------------------------------------------

add_executable(UnderwaterWorld
    ${UNDERWATERWORLD_SOURCES}
    OpenGL.SharedModule/src/glad.c
)

link_directories(OpenGL.SharedModule/dependencies/libs)

target_include_directories(UnderwaterWorld PRIVATE
    UnderwaterWorld
    OpenGL.SharedModule/dependencies/include
    OpenGL.SharedModule/dependencies/include/GLFW
    OpenGL.SharedModule/dependencies/include/imgui
    OpenGL.SharedModule/dependencies/include/imgui/backends
    OpenGL.SharedModule/dependencies/include/glad
)

if(WIN32)
    target_link_libraries(UnderwaterWorld PRIVATE
        OpenGL.SharedModule
        glfw3
        assimp
        spdlog
        OpenGL::GL
    )
else()
    target_link_libraries(UnderwaterWorld PRIVATE
        OpenGL.SharedModule
        glfw
        assimp
        spdlog
        OpenGL::GL
    )
endif()

#-------------------------------------------------------------------------------
# Copy project assets to executable directory after build
#-------------------------------------------------------------------------------

add_custom_command(
    TARGET UnderwaterWorld POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/UnderwaterWorld
            $<TARGET_FILE_DIR:UnderwaterWorld>
    COMMENT "Syncing UnderwaterWorld directory contents and assets to build output..."
)
