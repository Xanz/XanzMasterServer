cmake_minimum_required(VERSION 4.1.1)
project(PreyMasterServer VERSION 0.0.1 LANGUAGES CXX)

file(GLOB_RECURSE SERVER_SRC "src/*.cpp" )
file(GLOB_RECURSE SERVER_HEADS "src/*.h")

include_directories("src/" "external/glfw/include" "external/glew/include")

add_executable(${PROJECT_NAME} ${SERVER_SRC} ${SERVER_HEADS})
target_compile_definitions(${PROJECT_NAME} PRIVATE)
target_link_directories(${PROJECT_NAME} PRIVATE)
target_link_libraries(${PROJECT_NAME} PUBLIC winmm ws2_32)