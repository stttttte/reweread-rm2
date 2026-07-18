cmake_minimum_required(VERSION 3.16)
project(hellorm2 VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 REQUIRED COMPONENTS Quick Gui)
qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(helloapp main.cpp qtfbclient.cpp touchinput.cpp)

qt_add_qml_module(helloapp
    URI hellorm2
    VERSION 1.0
    QML_FILES Main.qml
)

# Qt6::GuiPrivate 提供 qpa/qwindowsysteminterface.h(合成输入事件)
target_link_libraries(helloapp PRIVATE Qt6::Quick Qt6::Gui Qt6::GuiPrivate)
