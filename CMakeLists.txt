cmake_minimum_required(VERSION 3.20)
project(UACApexFramework VERSION 4.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_GENERATOR_PLATFORM x64)

# ===========================================================================
# Build type
# ===========================================================================
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# ===========================================================================
# Source groups
# ===========================================================================

set(CORE_HEADERS
    include/core/execution_orchestrator.h
    include/core/decision_engine.h
    include/core/environment_module.h
    include/core/risk_assessment.h
)

set(TECHNIQUE_HEADERS
    include/techniques/technique_interface.h
    include/techniques/fodhelper.h
)

set(CORE_SOURCES
    src/core/execution_orchestrator.cpp
    src/core/decision_engine.cpp
    src/core/environment_module.cpp
    src/core/risk_assessment.cpp
)

set(TECHNIQUE_SOURCES
    src/techniques/fodhelper.cpp
)

# ===========================================================================
# Main executable
# ===========================================================================

add_executable(aef
    src/main.cpp
    ${CORE_SOURCES}
    ${TECHNIQUE_SOURCES}
    ${CORE_HEADERS}
    ${TECHNIQUE_HEADERS}
)

target_include_directories(aef PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_definitions(aef PRIVATE
    UNICODE
    _UNICODE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    $<$<CONFIG:Release>:NDEBUG>
)

target_compile_options(aef PRIVATE
    /W4
    /WX-
    $<$<CONFIG:Release>:/O2 /GL>
    $<$<CONFIG:Debug>:/Od /Zi /RTC1>
)

target_link_libraries(aef PRIVATE
    ntdll
    advapi32
    kernel32
    psapi
    shlwapi
)

# ===========================================================================
# Optional: Tests (requires GoogleTest)
# ===========================================================================

option(BUILD_TESTS "Build unit tests" OFF)

if(BUILD_TESTS)
    find_package(GTest QUIET)
    if(GTest_FOUND)
        enable_testing()
        add_executable(aef_tests
            tests/test_orchestrator.cpp
            tests/test_pre_flight.cpp
            ${CORE_SOURCES}
            ${TECHNIQUE_SOURCES}
        )
        target_include_directories(aef_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
        target_link_libraries(aef_tests PRIVATE GTest::gtest GTest::gmock GTest::gtest_main advapi32 psapi shlwapi)
        gtest_discover_tests(aef_tests)
    else()
        message(WARNING "GoogleTest not found - tests disabled")
    endif()
endif()

# ===========================================================================
# Install
# ===========================================================================

install(TARGETS aef DESTINATION bin)
install(DIRECTORY include/ DESTINATION include)
