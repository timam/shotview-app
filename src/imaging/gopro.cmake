# Build just the VC-5 decoder. LibRaw handles the DNG container and color pipeline.
include(FetchContent)
FetchContent_Declare(gopro
    URL https://codeload.github.com/gopro/gpr/tar.gz/446c736a38fb14f51343605c0780d347dc602f89
    URL_HASH SHA256=ddb09f4910f07f43e7d93dbda41d20a6af572be5ac7032052f2fa24b33aeeb0c
    SOURCE_SUBDIR source/lib
)
FetchContent_MakeAvailable(gopro)
set(gpr_lib "${gopro_SOURCE_DIR}/source/lib")
file(GLOB vc5_sources "${gpr_lib}/vc5_decoder/*.c" "${gpr_lib}/vc5_common/*.c")
add_executable(shotview-gpr src/imaging/vc5.c ${vc5_sources}
    "${gpr_lib}/common/private/gpr_buffer.c"
)
set_target_properties(shotview-gpr PROPERTIES AUTOMOC OFF AUTOUIC OFF C_STANDARD 11)
target_compile_definitions(shotview-gpr PRIVATE GPR_TIMING=0 GPR_WRITING=0 NDEBUG)
target_include_directories(shotview-gpr PRIVATE
    "${gpr_lib}/common/public" "${gpr_lib}/common/private"
    "${gpr_lib}/vc5_common" "${gpr_lib}/vc5_decoder"
)
target_sources(shotviewcore PRIVATE src/imaging/gopro.cpp src/imaging/gopro.h)
add_dependencies(shotviewcore shotview-gpr)
if(APPLE)
    set_property(TARGET ShotView APPEND PROPERTY LINK_DEPENDS "$<TARGET_FILE:shotview-gpr>")
    add_custom_command(TARGET ShotView POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:shotview-gpr>"
                "$<TARGET_FILE_DIR:ShotView>/shotview-gpr"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${gopro_SOURCE_DIR}/LICENSE-MIT"
                "$<TARGET_FILE_DIR:ShotView>/../Resources/GoPro-LICENSE-MIT.txt"
        VERBATIM)
else()
    install(TARGETS shotview-gpr RUNTIME DESTINATION bin)
    install(FILES "${gopro_SOURCE_DIR}/LICENSE-MIT" DESTINATION bin RENAME GoPro-LICENSE-MIT.txt)
    if(UNIX)
        target_link_libraries(shotview-gpr PRIVATE m)
    endif()
endif()
