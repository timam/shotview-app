target_sources(vshotcore PRIVATE
    src/platform/singleinstance.cpp src/platform/singleinstance.h
    src/platform/desktop.cpp src/platform/desktop.h
    src/platform/fileversion.cpp src/platform/fileversion.h
    src/platform/trash.cpp src/platform/trash.h
    src/platform/motion.h
)
if(APPLE)
    target_sources(vshotcore PRIVATE
        src/platform/macos/presentation.mm
        src/platform/macos/defaultviewer.mm src/platform/macos/defaultviewer.h
    )
    target_link_libraries(vshotcore PRIVATE "-framework AppKit" "-framework UniformTypeIdentifiers")
    target_sources(VShot PRIVATE src/platform/macos/VShot.icns)
    set_source_files_properties(src/platform/macos/VShot.icns PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    set_target_properties(VShot PROPERTIES
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_LIST_DIR}/macos/Info.plist.in"
    )
elseif(WIN32)
    target_sources(vshotcore PRIVATE src/platform/windows/shell.cpp)
    target_link_libraries(vshotcore PRIVATE shell32 ole32 uuid user32 gdi32)
else()
    target_sources(vshotcore PRIVATE src/platform/motion.cpp)
endif()
