target_sources(shotviewcore PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/mapnames.h
    ${CMAKE_CURRENT_LIST_DIR}/mapnames.cpp
    ${CMAKE_CURRENT_LIST_DIR}/mappicture.h
    ${CMAKE_CURRENT_LIST_DIR}/mappicture.cpp
    ${CMAKE_CURRENT_LIST_DIR}/maptiles.h
    ${CMAKE_CURRENT_LIST_DIR}/maptiles.cpp
    ${CMAKE_CURRENT_LIST_DIR}/placemap.h
    ${CMAKE_CURRENT_LIST_DIR}/placemap.cpp
    ${CMAKE_CURRENT_LIST_DIR}/regions.h
    ${CMAKE_CURRENT_LIST_DIR}/regions.cpp
    ${CMAKE_CURRENT_LIST_DIR}/vectortile.h
    ${CMAKE_CURRENT_LIST_DIR}/vectortile.cpp
)
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/maptiles.cpp PROPERTIES
    COMPILE_DEFINITIONS SHOTVIEW_VERSION="${PROJECT_VERSION}")
# Less than half its size packed, which rcc's own threshold would leave alone.
qt_add_resources(shotviewcore regions PREFIX /map BASE assets/map
    FILES assets/map/regions.bin
    OPTIONS --threshold 30)
