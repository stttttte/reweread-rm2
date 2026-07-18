cmake_minimum_required(VERSION 3.16)
project(rm_weread_qt VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(QRCODEGEN_SOURCE_DIR "" CACHE PATH "Path to QR Code Generator v1.8.0")
if(NOT EXISTS "${QRCODEGEN_SOURCE_DIR}/cpp/qrcodegen.cpp")
    message(FATAL_ERROR "QRCODEGEN_SOURCE_DIR must point to QR Code Generator v1.8.0")
endif()

find_package(Qt6 REQUIRED COMPONENTS Quick Gui)
qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(rm_weread_qt
    account_store.cpp account_store.h
    app_control.cpp app_control.h
    book_catalog_store.cpp book_catalog_store.h
    discover_store.cpp discover_store.h
    download_store.cpp download_store.h
    frontlight_store.cpp frontlight_store.h
    main.cpp
    network_store.cpp network_store.h
    notes_store.cpp notes_store.h
    power_store.cpp power_store.h
    progress_sync_store.cpp progress_sync_store.h
    qr_image_provider.cpp qr_image_provider.h
    reader_store.cpp reader_store.h
    shelf_store.cpp shelf_store.h
    stylus_store.cpp stylus_store.h
    qtfbclient.cpp qtfbclient.h
    touchinput.cpp touchinput.h
    cmdchannel.cpp cmdchannel.h
    ${QRCODEGEN_SOURCE_DIR}/cpp/qrcodegen.cpp
)

target_include_directories(rm_weread_qt PRIVATE ${QRCODEGEN_SOURCE_DIR}/cpp)

qt_add_qml_module(rm_weread_qt
    URI WeReadMove
    VERSION 1.0
    QML_FILES Main.qml SocialAnchor.js
)

# GuiPrivate 提供 qpa/qwindowsysteminterface.h(合成触摸)
target_link_libraries(rm_weread_qt PRIVATE Qt6::Quick Qt6::Gui Qt6::GuiPrivate)
