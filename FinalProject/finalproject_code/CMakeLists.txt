cmake_minimum_required(VERSION 3.10)
project(GAMES101FinalProject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(RayTracing main.cpp)
target_sources(RayTracing PRIVATE
    BVH.cpp
    Renderer.cpp
    Scene.cpp
    Vector.cpp
    PPM.cpp
    PhotonMap.cpp
)

find_package(OpenMP)
if(OpenMP_CXX_FOUND)
    target_link_libraries(RayTracing PRIVATE OpenMP::OpenMP_CXX)
endif()

add_custom_target(render-photons
    COMMAND $<TARGET_FILE:RayTracing> --render-photons
    DEPENDS RayTracing
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:RayTracing>"
    USES_TERMINAL
    VERBATIM
)

# Smoke test for startup, model loading and BVH construction.
include(CTest)
if(BUILD_TESTING)
    add_test(NAME finalproject_environment
        COMMAND RayTracing --check-environment)
    set_tests_properties(finalproject_environment PROPERTIES
        WORKING_DIRECTORY "$<TARGET_FILE_DIR:RayTracing>"
        TIMEOUT 30)
endif()
