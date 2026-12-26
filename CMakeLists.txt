# cmakelist for beckpy
# To Make, in "x86 Native Tools Command Prompt for VS2022" console,
#   cmake -B build
#   cmake --build build --config Release
#   cmake --install build

cmake_minimum_required(VERSION 3.15)
if(POLICY CMP0177)
  cmake_policy(SET CMP0177 NEW)
endif()
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CMAKE_GENERATOR_PLATFORM "Win32" CACHE STRING "" FORCE)
project(beckpy LANGUAGES CXX)

add_compile_options("$<$<C_COMPILER_ID:MSVC>:/utf-8>")
add_compile_options("$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")

add_library(beckpy SHARED
    src/beckpy.cpp
    src/pyapi.cpp
    src/pycallback.cpp
    src/BeckyAPI.cpp
    src/BkCommon.cpp
    src/beckpy.def
)

execute_process(
    COMMAND py -0p
    OUTPUT_VARIABLE PY_LIST_OUTPUT
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
string(REGEX MATCH "[0-9\\.]+-32[ \t\*]+([^\r\n]+python\\.exe)" MATCH_LINE "${PY_LIST_OUTPUT}")
if(MATCH_LINE)
    set(PYTHON32_EXE "${CMAKE_MATCH_1}")
    get_filename_component(PYTHON32_DIR "${PYTHON32_EXE}" DIRECTORY)
    message(STATUS "Found 32-bit Python Directory: ${PYTHON32_DIR}")
    set(PYTHON32_INCLUDE_DIR "${PYTHON32_DIR}/include")
    set(PYTHON32_LIBS_DIR "${PYTHON32_DIR}/libs")
    target_include_directories(beckpy PRIVATE "${PYTHON32_INCLUDE_DIR}")
    target_link_directories(beckpy PRIVATE "${PYTHON32_LIBS_DIR}")
else()
    message(FATAL_ERROR "32-bit Python が見つかりませんでした。")
endif()

target_link_libraries(beckpy PRIVATE
    user32.lib
    python3.lib
)

file(READ src/version.h BECKPYSRC)
string(REGEX MATCH "#define[ \t]+BECKPY_VERSION[ \t\"]+([0-9\\.]+)" MATCH_LINE "${BECKPYSRC}")
set(BECKPY_VERSION "${CMAKE_MATCH_1}")
message(STATUS "beckpy Version = ${BECKPY_VERSION}")

file(GLOB MD_TARGET_FILES "${CMAKE_SOURCE_DIR}/*.md")

add_custom_target(makezip
    DEPENDS beckpy
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/py_src" "${CMAKE_BINARY_DIR}/Release/beckpy"
    COMMAND ${CMAKE_COMMAND} -E copy ${MD_TARGET_FILES} "${CMAKE_BINARY_DIR}/Release/beckpy/"
    COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_SOURCE_DIR}/LICENSE" "${CMAKE_BINARY_DIR}/Release/beckpy/"
    COMMAND ${CMAKE_COMMAND} -E tar "cfv" "${CMAKE_BINARY_DIR}/Release/beckpy-${BECKPY_VERSION}.zip" --format=zip
        "$<TARGET_FILE:beckpy>"
        "${CMAKE_BINARY_DIR}/Release/beckpy"
    WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/Release"
    COMMENT "Creating release zip file ${CMAKE_BINARY_DIR}/Release/beckpy-${BECKPY_VERSION}.zip"
)

cmake_host_system_information(
    RESULT BECKY_DATADIR
    QUERY WINDOWS_REGISTRY HKCU/Software/RimArts/B2/Settings
    VALUE DataDir
)

message(STATUS "Becky DataDir = ${BECKY_DATADIR}")

install(TARGETS beckpy
    RUNTIME DESTINATION ${BECKY_DATADIR}/PlugIns
)
install(FILES py_src/logger.py py_src/beckpy_ical.py
    DESTINATION ${BECKY_DATADIR}/PlugIns/beckpy
)
install(FILES py_src/bkstartup/beckpy_sample.py
    DESTINATION ${BECKY_DATADIR}/PlugIns/beckpy/bkstartup
)
