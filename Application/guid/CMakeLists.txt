cmake_minimum_required(VERSION 3.19)
project(guid LANGUAGES C CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets QuickWidgets VirtualKeyboard Charts)

qt_standard_project_setup()

qt_add_executable(guid
    WIN32 MACOSX_BUNDLE
    main.cpp
    widget.cpp
    widget.h
    widget.ui
    settings/settings.h settings/settings.cpp settings/settings.ui
    sensor/sensor.h sensor/sensor.cpp sensor/sensor.ui
    ctrl/ctrl.h ctrl/ctrl.cpp ctrl/ctrl.ui
    notes/note.h notes/note.cpp notes/note.ui
    music/music.h music/music.cpp music/music.ui
    record/record.h record/record.cpp record/record.ui
    camera/camera.h camera/camera.cpp camera/camera.ui
    monitor/monitor.h monitor/monitor.cpp monitor/monitor.ui
    album/album.h album/album.cpp album/album.ui
    video/video.h video/video.cpp video/video.ui
    calendar/calendar.h calendar/calendar.cpp calendar/calendar.ui
    calendar/addschedule.h calendar/addschedule.cpp calendar/addschedule.ui
    datatransfer/datatransfer.h datatransfer/datatransfer.cpp datatransfer/datatransfer.ui
    settings/wificonfigdialog.h settings/wificonfigdialog.cpp settings/wificonfigdialog.ui
    ../common/hub.h ../common/hub_log.c ../common/hub_log.h ../common/shm.c ../common/shm.h ../common/sqlite3.h
    ../common/jsonrpc.c ../common/jsonrpc.h ../common/cJSON.h
    keyboard_helper.h
)

set_target_properties(guid PROPERTIES AUTORCC ON)

target_sources(guid
    PRIVATE
        src.qrc
)

target_link_libraries(guid
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt6::QuickWidgets
        Qt6::VirtualKeyboard
        Qt6::Charts
        /home/lqf/nfsroot/rootfs/usr/lib/libz.so
        /home/lqf/nfsroot/rootfs/usr/lib/libsqlite3.so
        /home/lqf/nfsroot/rootfs/usr/lib/libcjson.so
)

install(TARGETS guid
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET guid
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
