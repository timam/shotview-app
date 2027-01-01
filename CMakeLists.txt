cmake_minimum_required(VERSION 3.25)
set(CMAKE_OSX_DEPLOYMENT_TARGET 14.4 CACHE STRING "Oldest supported macOS")
project(ShotView VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(APPLE)
    enable_language(OBJCXX)
    set(CMAKE_OBJCXX_STANDARD 20)
endif()
if(MSVC)
    add_compile_options(/utf-8 /permissive-)
endif()
include(CTest)
find_package(Qt6 6.10 REQUIRED COMPONENTS Core Gui Quick QuickControls2 Concurrent Sql Svg Network)
qt_standard_project_setup(REQUIRES 6.10)

qt_add_library(shotviewcore STATIC
    src/app/viewersession.cpp src/app/viewersession.h
    src/models/album.cpp src/models/album.h
    src/models/photoprovider.cpp src/models/photoprovider.h
)
target_include_directories(shotviewcore PUBLIC src)
target_link_libraries(shotviewcore PUBLIC Qt6::Quick Qt6::Concurrent Qt6::Sql Qt6::Network)
target_link_libraries(shotviewcore PRIVATE Qt6::Svg)
include(src/imaging/imaging.cmake)
include(src/map/map.cmake)

qt_add_executable(ShotView MACOSX_BUNDLE WIN32 src/app/main.cpp)
include(src/imaging/gopro.cmake)
target_include_directories(ShotView PRIVATE src/core)
target_compile_definitions(ShotView PRIVATE SHOTVIEW_VERSION="${PROJECT_VERSION}")
target_link_libraries(ShotView PRIVATE shotviewcore Qt6::QuickControls2 Qt6::Svg)
file(GLOB views CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" src/ui/*.qml)
file(GLOB assets CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" src/ui/*.js src/ui/icons/*.svg src/ui/scenes/*.jpg src/ui/scenes/tour/*.jpg)
foreach(file IN LISTS views assets)
    string(REGEX REPLACE "^src/ui/" "" alias "${file}")
    set_source_files_properties("${file}" PROPERTIES QT_RESOURCE_ALIAS "${alias}")
endforeach()
set(mark assets/logo/shotview-mark.svg)
set_source_files_properties(${mark} PROPERTIES QT_RESOURCE_ALIAS icons/mark.svg)
qt_add_qml_module(ShotView URI ShotView
    QML_FILES ${views}
    RESOURCES ${assets} ${mark}
    SOURCES src/core/viewport.cpp src/core/viewport.h
)
include(src/platform/platform.cmake)

if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test QuickTest)
    foreach(suite IN ITEMS session imaging map viewport platform viewer e2e)
        qt_add_executable(tst_${suite} tests/tst_${suite}.cpp)
        target_link_libraries(tst_${suite} PRIVATE shotviewcore Qt6::Test)
        target_compile_definitions(tst_${suite} PRIVATE SAMPLE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/prototype/photos"
            BRIGHT_PHOTO="${CMAKE_CURRENT_SOURCE_DIR}/tests/bright.jpg")
        add_test(NAME ${suite} COMMAND tst_${suite})
    endforeach()
    target_link_libraries(tst_e2e PRIVATE Qt6::QuickTest)
    if(APPLE)
        set_source_files_properties(tests/tst_platform.cpp tests/tst_viewer.cpp PROPERTIES LANGUAGE OBJCXX)
    endif()
    target_compile_definitions(tst_imaging PRIVATE
        GPR_SAMPLE_DIR="${gopro_SOURCE_DIR}/data/samples")
    foreach(suite IN ITEMS viewer e2e)
        target_sources(tst_${suite} PRIVATE src/core/viewport.cpp src/core/viewport.h)
        target_link_libraries(tst_${suite} PRIVATE Qt6::QuickControls2)
        qt_add_resources(tst_${suite} mark PREFIX /qt/qml/ShotView FILES ${mark})
    endforeach()
    set_tests_properties(session map viewer e2e platform PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
    # A Retina display beside a standard one, as on a desk with an external monitor.
    add_test(NAME displays COMMAND tst_platform openOnPointerDisplay)
    set_tests_properties(displays PROPERTIES ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen:configfile=${CMAKE_CURRENT_SOURCE_DIR}/tests/displays.json")
    target_sources(tst_viewport PRIVATE src/core/viewport.cpp src/core/viewport.h)
    target_include_directories(tst_viewport PRIVATE src/core)
endif()

install(TARGETS ShotView BUNDLE DESTINATION . RUNTIME DESTINATION bin)
qt_generate_deploy_qml_app_script(TARGET ShotView OUTPUT_SCRIPT deploy_script NO_UNSUPPORTED_PLATFORM_ERROR)
install(SCRIPT ${deploy_script})
