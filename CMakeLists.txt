# CMakeList.txt : Top-level CMake project file, do global configuration
# and include sub-projects here.
#


# ── 1. Guard the minimum CMake version ─────────────────
cmake_minimum_required (VERSION 3.16)

# ── 2. Declare your project ─────────────────────────────
project ("PipelineRequest"
        VERSION     1.0.0
        DESCRIPTION "Making middle-ware pipeline chain request"
        LANGUAGES   CXX
)

# ── 3. Set C++ standard ─────────────────────────────────
set(CMAKE_CXX_STANDARD          17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS        OFF)

# ── 4. Compiler warnings (cross-platform) ───────────────
# Cross-platform warnings
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()


# ── 5. Main executable ──────────────────────────────────
add_executable(PipelineRequest
    src/main.cpp
 "src/Handler.cpp" "src/ConcreteHandlers.cpp" "src/MiddlewarePipeline.cpp")

# ── Tell compiler where to find headers ─────────────────
target_include_directories(PipelineRequest PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/includes
)

#── 6. Test executable (doctest) ────────────────────────
add_executable(run_tests
    tests/test_pipeline.cpp
 "src/Handler.cpp" "src/ConcreteHandlers.cpp" "src/MiddlewarePipeline.cpp")
target_include_directories(run_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/includes
     "D:/CppLibs/doctest" 
)

