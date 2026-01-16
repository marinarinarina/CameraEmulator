set(CORE_SOURCES
    PortPlan.cpp
    VirtualCamera.cpp
    VirtualCameraManager.cpp
    Logger.cpp
    RtspServer.cpp
    OnvifDeviceService.cpp
    OnvifMediaService.cpp
    WsDiscovery.cpp
)

set(CORE_HEADERS
    PortPlan.h
    VirtualCamera.h
    VirtualCameraManager.h
    Logger.h
    RtspServer.h
    OnvifDeviceService.h
    OnvifMediaService.h
    WsDiscovery.h
)

add_library(EmuCore STATIC ${CORE_SOURCES} ${CORE_HEADERS})

target_include_directories(EmuCore
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
    PRIVATE ${FFmpeg_INCLUDE_DIRS}
)

target_link_libraries(EmuCore
    PUBLIC
        Threads::Threads
    PRIVATE
        live555
        ${FFmpeg_LIBRARIES}
)

# C++ Core Guidelines 준수
target_compile_options(EmuCore PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /WX /permissive->
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic -Werror>
)
