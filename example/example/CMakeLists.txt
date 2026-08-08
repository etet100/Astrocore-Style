find_package(Qt6 REQUIRED COMPONENTS Svg)

qt_add_executable(example
  main.cpp
  mainwindow.cpp mainwindow.h mainwindow.ui
  icontheme.cpp icontheme.h
  panels/projectspanel.cpp panels/projectspanel.h panels/projectspanel.ui
  panels/documentspanel.cpp panels/documentspanel.h panels/documentspanel.ui
  panels/editorpanel.cpp panels/editorpanel.h panels/editorpanel.ui
  panels/datapanel.cpp panels/datapanel.h panels/datapanel.ui
  panels/formpanel.cpp panels/formpanel.h panels/formpanel.ui
  panels/outputpanel.cpp panels/outputpanel.h panels/outputpanel.ui
  panels/inspectorpanel.cpp panels/inspectorpanel.h panels/inspectorpanel.ui
  panels/statusbarwidget.cpp panels/statusbarwidget.h panels/statusbarwidget.ui
  icons.qrc
)

# uic writes #include "panels/....h" into ui_mainwindow.h.
target_include_directories(example PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(example PRIVATE
  AstroCoreStyle
  Qt6::Widgets
  Qt6::Svg
)
