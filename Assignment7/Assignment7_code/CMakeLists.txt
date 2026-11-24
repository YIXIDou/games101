cmake_minimum_required(VERSION 3.10)
project(RayTracing)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

add_executable(RayTracing main.cpp Object.hpp Vector.cpp Vector.hpp Sphere.hpp global.hpp Triangle.hpp Scene.cpp
        Scene.hpp Light.hpp AreaLight.hpp BVH.cpp BVH.hpp Bounds3.hpp Ray.hpp Material.hpp Intersection.hpp
        Renderer.cpp Renderer.hpp)
target_link_libraries(RayTracing PRIVATE Threads::Threads)

# This checks startup, model loading and BVH construction without calling the
# rendering/intersection functions.
include(CTest)
if(BUILD_TESTING)
    add_test(NAME assignment7_environment
        COMMAND RayTracing --check-environment)
    set_tests_properties(assignment7_environment PROPERTIES
        WORKING_DIRECTORY "$<TARGET_FILE_DIR:RayTracing>"
        TIMEOUT 30)
    add_test(NAME assignment7_thread_determinism
        COMMAND ${CMAKE_COMMAND}
            "-DRENDERER=$<TARGET_FILE:RayTracing>"
            "-DRUN_DIR=$<TARGET_FILE_DIR:RayTracing>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/compare_threads.cmake")
    set_tests_properties(assignment7_thread_determinism PROPERTIES TIMEOUT 60)
endif()
