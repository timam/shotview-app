target_sources(shotviewcore PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/imaging.h
    ${CMAKE_CURRENT_LIST_DIR}/imaging.cpp
    ${CMAKE_CURRENT_LIST_DIR}/animation.cpp
    ${CMAKE_CURRENT_LIST_DIR}/rotation.cpp
)
find_package(exiv2 REQUIRED CONFIG)
if(exiv2_VERSION VERSION_LESS 0.28)
    message(FATAL_ERROR "Exiv2 0.28 or newer is required")
endif()
find_package(libheif REQUIRED CONFIG)
find_path(LIBRAW_INCLUDE_DIR libraw/libraw.h REQUIRED)
find_library(LIBRAW_LIBRARY NAMES raw_r libraw_r raw libraw REQUIRED)
target_include_directories(shotviewcore PRIVATE ${LIBRAW_INCLUDE_DIR})
target_link_libraries(shotviewcore PRIVATE Exiv2::exiv2lib heif ${LIBRAW_LIBRARY})

if(APPLE)
    target_sources(shotviewcore PRIVATE src/imaging/imageio.mm)
    target_link_libraries(shotviewcore PRIVATE "-framework ImageIO" "-framework CoreGraphics")
elseif(WIN32)
    target_sources(shotviewcore PRIVATE ${CMAKE_CURRENT_LIST_DIR}/wic.cpp)
    target_link_libraries(shotviewcore PRIVATE windowscodecs ole32)
endif()
