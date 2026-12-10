cmake_minimum_required(VERSION 3.21)

########################################################################################################################
## Growl_transformFix
##
## Audit and gate relaxation for Growl's Beast Form magic effect (0x00092C45).
## Growl adds five conditions to that effect, vanilla has none, and two of them block
## vampires. A failed magic effect condition is silent, which is why the power "does nothing".
##
## This plugin touches no Papyrus script, installs no hook and patches no code bytes.
## It evaluates the five conditions and logs which one failed, and behind an off-by-default
## switch it rewrites one opCode byte so gates 1 and 3 can no longer fail.
########################################################################################################################

project(
    Growl_transformFix
    VERSION 0.1.0
    DESCRIPTION "Growl Beast Form gate audit and vampire gate relaxer"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(SKYRIM_SE "Build for Skyrim SE (1.5.97)" ON)
option(SKYRIM_AE "Build for Skyrim AE (1.6.x / 1.7.x)" OFF)
option(SKYRIM_VR "Build for Skyrim VR" OFF)

set(ENABLE_SKYRIM_SE ${SKYRIM_SE} CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_AE ${SKYRIM_AE} CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_VR ${SKYRIM_VR} CACHE BOOL "" FORCE)

set(BUILD_TESTS OFF CACHE BOOL "Disable CommonLibSSE tests in consumer builds." FORCE)

add_subdirectory(lib/commonlibsse-ng CommonLibSSE EXCLUDE_FROM_ALL)

include("${CMAKE_CURRENT_SOURCE_DIR}/lib/commonlibsse-ng/cmake/CommonLibSSE.cmake")
set(CommonLibSSE_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/lib/commonlibsse-ng/include")

set(headers
    src/pch.h
    src/Settings.h
    src/GateAudit.h)

set(sources
    src/Settings.cpp
    src/GateAudit.cpp
    src/main.cpp)

add_commonlibsse_plugin(${PROJECT_NAME}
    SOURCES ${headers} ${sources}
    AUTHOR "VR3039x"
    USE_ADDRESS_LIBRARY)

target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src")

target_precompile_headers(${PROJECT_NAME} PRIVATE src/pch.h)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_SOURCE_DIR}/dist"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:${PROJECT_NAME}>"
            "${CMAKE_CURRENT_SOURCE_DIR}/dist/${PROJECT_NAME}.dll"
    COMMENT "Copying ${PROJECT_NAME}.dll to dist/")