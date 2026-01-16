set(APP_SOURCES
    main.cpp
    MainFrame.cpp
)

set(APP_HEADERS
    MainFrame.h
)

add_executable(CameraEmulator WIN32 ${APP_SOURCES} ${APP_HEADERS})

target_include_directories(CameraEmulator PRIVATE
    ${wxWidgets_INCLUDE_DIRS}
)

target_link_libraries(CameraEmulator PRIVATE
    EmuCore
    ${wxWidgets_LIBRARIES}
)

# Windows 서브시스템 설정
if(WIN32)
    set_target_properties(CameraEmulator PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
endif()
