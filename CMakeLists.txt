cmake_minimum_required(VERSION 3.20)
project(CameraEmulator VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# vcpkg 통합
if(DEFINED ENV{VCPKG_ROOT})
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake")
endif()

# 의존성 찾기
find_package(wxWidgets REQUIRED COMPONENTS core base)
find_package(LIVE555 CONFIG REQUIRED)
find_package(FFmpeg COMPONENTS avcodec avformat avutil swscale REQUIRED)
find_package(Threads REQUIRED)

# Core 라이브러리
add_subdirectory(src/Core)

# GUI 애플리케이션
add_subdirectory(src/App)

# 테스트 (선택적)
option(BUILD_TESTS "Build tests" ON)
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
