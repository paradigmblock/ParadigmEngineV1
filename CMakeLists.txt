cmake_minimum_required(VERSION 3.28.3)
project(PARADIGM_ENGINE CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SDL_SHARED OFF CACHE BOOL "Build shared library" FORCE)
set(SDL_STATIC ON CACHE BOOL "Build static library" FORCE)

#=======#SDL3#==============#
add_subdirectory(external/SDL3)
#===========================#

#=======#entt#==============#
add_library(entt INTERFACE)
target_include_directories(entt INTERFACE external/entt/src)
#===========================#

#========#glm#==============#
add_library(glm INTERFACE)
target_include_directories(glm INTERFACE external/glm)
#===========================#

#=======#JOLT#==============#
set(TARGET_UNIT_TESTS OFF CACHE BOOL "" FORCE)
set(TARGET_HELLO_WORLD OFF CACHE BOOL "" FORCE)
set(TARGET_PERFORMANCE_TEST OFF CACHE BOOL "" FORCE)
set(TARGET_SAMPLES OFF CACHE BOOL "" FORCE)
set(TARGET_VIEWER OFF CACHE BOOL "" FORCE)
set(JPH_USE_VK OFF CACHE BOOL "" FORCE)
add_subdirectory(external/JoltPhysics/Build)
#===========================#

#internal libraries

set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/internal)

file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS "src/*.cpp")

add_executable(${PROJECT_NAME} ${ENGINE_SOURCES})

target_link_libraries(${PROJECT_NAME} 
	PRIVATE 
		SDL3-static
		entt
		glm
		Jolt
)
