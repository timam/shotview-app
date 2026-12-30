target_sources(shotviewcore PRIVATE
    src/platform/singleinstance.cpp src/platform/singleinstance.h
    src/platform/desktop.cpp src/platform/desktop.h
    src/platform/fileversion.cpp src/platform/fileversion.h
    src/platform/trash.cpp src/platform/trash.h
    src/platform/motion.h
    src/platform/reveal.h
    src/platform/share.h
    src/platform/folderaccess.h
)
if(APPLE)
    target_sources(shotviewcore PRIVATE
        src/platform/macos/presentation.mm
        src/platform/macos/hdr.mm src/platform/macos/hdr.h
        src/platform/macos/reveal.mm
        src/platform/macos/share.mm
        src/platform/macos/folderaccess.mm
        src/platform/macos/defaultviewer.mm src/platform/macos/defaultviewer.h
        src/platform/macos/openin.mm src/platform/macos/openin.h
        src/platform/macos/finderguide.mm src/platform/macos/finderguide.h
        src/platform/macos/preferencesname.h
    )
    target_link_libraries(shotviewcore PRIVATE "-framework AppKit" "-framework QuartzCore" "-framework UniformTypeIdentifiers")
    target_sources(ShotView PRIVATE assets/logo/ShotView.icns)
    set_source_files_properties(assets/logo/ShotView.icns PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    set_target_properties(ShotView PROPERTIES
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_LIST_DIR}/macos/Info.plist.in"
    )
elseif(WIN32)
    target_sources(shotviewcore PRIVATE src/platform/windows/shell.cpp src/platform/reveal_win.cpp)
    target_link_libraries(shotviewcore PRIVATE shell32 ole32 uuid user32 gdi32)
else()
    target_sources(shotviewcore PRIVATE src/platform/motion.cpp)
endif()
