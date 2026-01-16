set(TEST_SOURCES
    test_main.cpp
    test_ports.cpp
    test_onvif.cpp
)

add_executable(EmuTests ${TEST_SOURCES})

target_include_directories(EmuTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../extern/doctest
)

target_link_libraries(EmuTests PRIVATE
    EmuCore
)

# doctest 다운로드 (헤더-only)
include(FetchContent)
FetchContent_Declare(
    doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG v2.4.11
)
FetchContent_MakeAvailable(doctest)

target_link_libraries(EmuTests PRIVATE doctest::doctest)

add_test(NAME EmuTests COMMAND EmuTests)
