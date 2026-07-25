cmake_minimum_required(VERSION 3.16)
project(TrueHeight CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(TrueHeight src/main.cpp)
target_include_directories(TrueHeight PRIVATE ${CMAKE_SOURCE_DIR}/openvr/headers)

if(MSVC)
    target_link_libraries(TrueHeight PRIVATE
        ${CMAKE_SOURCE_DIR}/openvr/lib/win64/openvr_api.lib user32 winmm)
else()
    # MinGW: link directly against the DLL
    target_link_libraries(TrueHeight PRIVATE
        ${CMAKE_SOURCE_DIR}/openvr/bin/win64/openvr_api.dll user32 winmm)
    target_link_options(TrueHeight PRIVATE -static-libgcc -static-libstdc++ -static)
endif()

add_custom_command(TARGET TrueHeight POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy
        ${CMAKE_SOURCE_DIR}/openvr/bin/win64/openvr_api.dll
        $<TARGET_FILE_DIR:TrueHeight>)
