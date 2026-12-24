# PC tests for the Glyph modules that make no hardware calls.
#
#   cmake -S tests/glyph -B build/tests -DHAYBOX_DIR=<HayBox checkout> -DFW_GLYPH_DIR=<official Glyph firmware checkout>
#   cmake --build build/tests && ctest --test-dir build/tests -j4 --output-on-failure
#
# The parity tests compile the original firmware's own mode sources. Without a
# checkout they are left out, with a warning.
cmake_minimum_required(VERSION 3.10...4.0)
project(glyph_tests LANGUAGES C CXX)
enable_testing()

set(CMAKE_CXX_STANDARD 17)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()
get_filename_component(REPO ${CMAKE_CURRENT_LIST_DIR}/../.. ABSOLUTE)

# Reuse the firmware's protobuf step, which finds its inputs from these
set(CMAKE_SOURCE_DIR ${REPO})
set(PICO_PLATFORM rp2040)
include(${REPO}/compile_proto.cmake)
compile_proto()

add_library(glyph
    ${REPO}/src/glyph/profiles.cpp
    ${PROTO_OUTPUT_DIR}/config.pb.c
    ${PROTO_OUTPUT_DIR}/enums.pb.c
    ${REPO}/lib/nanopb/pb_common.c
    ${REPO}/lib/nanopb/pb_decode.c
    ${REPO}/lib/nanopb/pb_encode.c
)
target_include_directories(glyph PUBLIC ${REPO}/headers ${REPO}/headers/gamepad ${REPO}/lib/nanopb ${PROTO_OUTPUT_DIR})
target_compile_options(glyph PRIVATE -Wall -Wextra)

add_executable(profiles_test profiles_test.cpp)
target_link_libraries(profiles_test glyph)
add_test(NAME profiles COMMAND profiles_test)

function(add_parity_test NAME DIR GLYPH_FIRMWARE)
    if(NOT EXISTS "${DIR}/src/modes/Melee20Button.cpp")
        message(WARNING "${NAME} is left out: no checkout at '${DIR}'")
        return()
    endif()
    add_executable(${NAME}
        haybox_parity_test.cpp
        ${DIR}/src/modes/Melee20Button.cpp
        ${DIR}/src/modes/ProjectM.cpp
        ${DIR}/src/modes/Ultimate.cpp
        ${DIR}/src/modes/RivalsOfAether.cpp
        ${DIR}/src/core/ControllerMode.cpp
        ${DIR}/src/core/InputMode.cpp
        ${DIR}/src/core/socd.cpp
    )
    # The stand-in config.pb.h must only be seen by this directory's sources
    target_include_directories(${NAME} PRIVATE haybox ${DIR}/include ${DIR}/HAL/pico/include)
    target_compile_definitions(${NAME} PRIVATE GLYPH_FIRMWARE=${GLYPH_FIRMWARE})
    add_library(${NAME}_ours parity_ours.cpp)
    target_link_libraries(${NAME}_ours PRIVATE glyph)
    target_link_libraries(${NAME} ${NAME}_ours)
    foreach(PROFILE 0 1 2 3)
        add_test(NAME ${NAME}_${PROFILE} COMMAND ${NAME} ${PROFILE})
    endforeach()
endfunction()

add_parity_test(haybox_parity "${HAYBOX_DIR}" 0)
add_parity_test(glyph_firmware_parity "${FW_GLYPH_DIR}" 1)
