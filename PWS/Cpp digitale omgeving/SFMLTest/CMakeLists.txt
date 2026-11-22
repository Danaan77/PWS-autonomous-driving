
cmake_minimum_required(VERSION 3.20)
project(SFMLTest LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SFML_ROOT "C:/Users/danie/OneDrive/Documents/PWS-autonomous-driving/PWS/Cpp digitale omgeving/sorcecode/SFML-2.6.2-windows-vc17-64-bit/SFML-2.6.2")

set(SOURCE_FILE "my_code/Code_Joyce.cpp" CACHE FILEPATH "Source file")

get_filename_component(TARGET_NAME "${SOURCE_FILE}" NAME_WE)

add_executable(${TARGET_NAME} "${SOURCE_FILE}")

target_include_directories(${TARGET_NAME} PRIVATE "${SFML_ROOT}/include")

target_link_libraries(${TARGET_NAME} PRIVATE

    debug "${SFML_ROOT}/lib/sfml-graphics-d.lib"
    optimized "${SFML_ROOT}/lib/sfml-graphics.lib"

    debug "${SFML_ROOT}/lib/sfml-window-d.lib"
    optimized "${SFML_ROOT}/lib/sfml-window.lib"

    debug "${SFML_ROOT}/lib/sfml-system-d.lib"
    optimized "${SFML_ROOT}/lib/sfml-system.lib"

)

add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${SFML_ROOT}/bin"
    "$<TARGET_FILE_DIR:${TARGET_NAME}>"
)
