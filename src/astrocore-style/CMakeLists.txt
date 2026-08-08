qt_add_library(AstroCoreStyle STATIC
  astrocore-color.cpp astrocore-color.h
  astrocore-config.cpp astrocore-config.h
  astrocore-draw.cpp astrocore-draw.h
  astrocore-palette.cpp astrocore-palette.h
  astrocore-style.cpp astrocore-style.h
  astrocore-tokens.cpp astrocore-tokens.h
)

target_link_libraries(AstroCoreStyle
  PUBLIC
    Qt6::Core
    Qt6::Widgets
)

target_include_directories(AstroCoreStyle
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
)

set_target_properties(AstroCoreStyle
  PROPERTIES POSITION_INDEPENDENT_CODE ON
)
