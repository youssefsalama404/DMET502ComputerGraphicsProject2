cmake_minimum_required(VERSION 3.14)
project(OpenGLStarter CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---- GLFW + GLM (already in external/) ----
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(external/glfw-3.5.1)
add_subdirectory(external/glm)

# ---- Assimp (Lab 4 model loader) ----
# Built from source (no Windows binaries exist, see the Lab 4 manual). Works with MinGW and MSVC.
# If you have the Assimp sources in external/assimp they are used, otherwise they are downloaded
# once by CMake (needs internet the first time; the first build takes a few minutes).
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)             # static: no assimp .dll to copy
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
set(ASSIMP_NO_EXPORT ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)   # only the formats we need (faster build)
foreach(fmt OBJ FBX GLTF COLLADA 3DS BLEND)
    set(ASSIMP_BUILD_${fmt}_IMPORTER ON CACHE BOOL "" FORCE)
endforeach()

if(EXISTS "${CMAKE_SOURCE_DIR}/external/assimp/CMakeLists.txt")
    add_subdirectory(external/assimp)
else()
    include(FetchContent)
    FetchContent_Declare(assimp
        GIT_REPOSITORY https://github.com/assimp/assimp.git
        GIT_TAG v5.4.3
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(assimp)
endif()

find_package(OpenGL REQUIRED)

# ---- the game ----
# main.cpp is the only .cpp: everything else is header-only (model.h, scene_manager.h, ...)
add_executable(OpenGLStarter
    main.cpp
    src/glad.c
)

target_include_directories(OpenGLStarter PRIVATE
    .
    include
    glm
)

# findAsset() in scene_common.h looks for models/ textures/ sounds/ here first
target_compile_definitions(OpenGLStarter PRIVATE PROJECT_ROOT="${CMAKE_SOURCE_DIR}")

target_link_libraries(OpenGLStarter PRIVATE glfw OpenGL::GL glm::glm assimp::assimp)
if(WIN32)
    target_link_libraries(OpenGLStarter PRIVATE winmm)     # sound (audio.h)
endif()
if(MSVC)
    set_target_properties(OpenGLStarter PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
endif()
