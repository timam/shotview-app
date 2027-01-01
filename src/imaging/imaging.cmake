target_sources(shotviewcore PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/cameras.h
    ${CMAKE_CURRENT_LIST_DIR}/cameras.cpp
    ${CMAKE_CURRENT_LIST_DIR}/imaging.h
    ${CMAKE_CURRENT_LIST_DIR}/imaging.cpp
    ${CMAKE_CURRENT_LIST_DIR}/photoinfo.h
    ${CMAKE_CURRENT_LIST_DIR}/animation.cpp
    ${CMAKE_CURRENT_LIST_DIR}/rotation.cpp
)
find_path(LIBRAW_INCLUDE_DIR libraw/libraw.h REQUIRED)
find_library(LIBRAW_LIBRARY NAMES raw_r libraw_r raw libraw REQUIRED)
target_include_directories(shotviewcore PRIVATE ${LIBRAW_INCLUDE_DIR})
target_link_libraries(shotviewcore PRIVATE ${LIBRAW_LIBRARY})

if(APPLE)
    target_sources(shotviewcore PRIVATE src/imaging/imageio.mm src/imaging/coreimage.mm)
    target_link_libraries(shotviewcore PRIVATE "-framework ImageIO" "-framework CoreGraphics" "-framework CoreImage"
        "-framework QuickLookThumbnailing")
else()
    # Image I/O covers both on macOS, where the App Store rules out Exiv2's GPL license.
    find_package(exiv2 REQUIRED CONFIG)
    if(exiv2_VERSION VERSION_LESS 0.28)
        message(FATAL_ERROR "Exiv2 0.28 or newer is required")
    endif()
    find_package(libheif REQUIRED CONFIG)
    target_link_libraries(shotviewcore PRIVATE Exiv2::exiv2lib heif)
endif()
if(WIN32)
    target_sources(shotviewcore PRIVATE ${CMAKE_CURRENT_LIST_DIR}/wic.cpp)
    target_link_libraries(shotviewcore PRIVATE windowscodecs ole32)
endif()

# A drawing added to assets/cameras is packed by the next build.
file(GLOB drawings CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/cameras/*/*.svg"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/cameras/generic.svg")
qt_add_resources(shotviewcore cameras PREFIX /cameras BASE assets/cameras
    FILES ${drawings} assets/cameras/names.tsv)
