# PC tests for the Glyph modules that make no hardware calls.
#
#   cmake -S tests/glyph -B build/tests -DHAYBOX_DIR=<HayBox checkout> -DFW_GLYPH_DIR=<official Glyph firmware checkout> \
#       -DCARVAC_DIR=<CarVac's HayBox checkout>
#   cmake --build build/tests && ctest --test-dir build/tests -j4 --output-on-failure
#
# The parity tests compile the original firmware's own mode sources. Without a
# checkout they are left out, with a warning. CARVAC_DIR defaults to
# HayBox-CarVac beside HAYBOX_DIR; any branch will do, as the two release
# commits are read from its history.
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

# The same release as the firmware's
include(FetchContent)
FetchContent_Declare(ArduinoJson GIT_REPOSITORY https://github.com/bblanchon/ArduinoJson.git GIT_TAG v6.21.2)
FetchContent_MakeAvailable(ArduinoJson)

add_library(glyph
    ${REPO}/src/glyph/controllers.cpp
    ${REPO}/src/glyph/profiles.cpp
    ${REPO}/src/glyph/save_timing.cpp
    ${REPO}/src/glyph/glyph_web.cpp
    ${REPO}/src/glyph/melee_ruleset.cpp
    ${REPO}/src/glyph/menu_buttons.cpp
    ${REPO}/src/glyph/stick_output.cpp
    ${REPO}/src/drivers/gamecube/gamecube_protocol.cpp
    ${PROTO_OUTPUT_DIR}/config.pb.c
    ${PROTO_OUTPUT_DIR}/enums.pb.c
    ${REPO}/lib/nanopb/pb_common.c
    ${REPO}/lib/nanopb/pb_decode.c
    ${REPO}/lib/nanopb/pb_encode.c
)
target_include_directories(glyph PUBLIC ${REPO}/headers ${REPO}/headers/gamepad ${REPO}/lib/nanopb ${PROTO_OUTPUT_DIR})
target_link_libraries(glyph PRIVATE ArduinoJson)
target_compile_options(glyph PRIVATE -Wall -Wextra)

add_executable(profiles_test profiles_test.cpp)
target_link_libraries(profiles_test glyph)
add_test(NAME profiles COMMAND profiles_test)

add_executable(stick_output_test stick_output_test.cpp)
target_link_libraries(stick_output_test glyph)
target_compile_definitions(stick_output_test PRIVATE SWITCH_PRO_DRIVER="${REPO}/headers/drivers/switchpro/SwitchProDriver.h")
target_compile_options(stick_output_test PRIVATE -Wno-non-c-typedef-for-linkage) # in that driver's own header
add_test(NAME stick_output COMMAND stick_output_test)

add_executable(web_test web_test.cpp)
target_link_libraries(web_test glyph ArduinoJson)
target_compile_definitions(web_test PRIVATE REPO="${REPO}")
add_test(NAME web COMMAND web_test)
add_executable(web_dev web_dev.cpp) # for the web config's development server
target_link_libraries(web_dev glyph)

add_executable(gamecube_test gamecube_test.cpp)
target_link_libraries(gamecube_test glyph)
add_test(NAME gamecube COMMAND gamecube_test)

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

# Rivals 2 of the official firmware 1.0.8b (7054f8a-DIRTY), whose source was never
# published: this commit of ours builds to the same file
function(add_rivals2_test NAME COMMIT)
    set(SOURCE ${CMAKE_BINARY_DIR}/${NAME}_source)
    file(MAKE_DIRECTORY ${SOURCE})
    execute_process(COMMAND git -C "${FW_GLYPH_DIR}" archive -o ${SOURCE}.tar ${COMMIT} include src HAL/pico/include
        RESULT_VARIABLE FAILED ERROR_QUIET)
    if(FAILED)
        message(WARNING "${NAME} is left out: no commit ${COMMIT} at '${FW_GLYPH_DIR}'")
        return()
    endif()
    execute_process(COMMAND ${CMAKE_COMMAND} -E tar xf ${SOURCE}.tar WORKING_DIRECTORY ${SOURCE})
    add_executable(${NAME}
        rivals2_parity_test.cpp
        ${SOURCE}/src/modes/Rivals2.cpp
        ${SOURCE}/src/core/ControllerMode.cpp
        ${SOURCE}/src/core/InputMode.cpp
        ${SOURCE}/src/core/socd.cpp
    )
    target_include_directories(${NAME} PRIVATE haybox ${SOURCE}/include ${SOURCE}/HAL/pico/include)
    target_compile_definitions(${NAME} PRIVATE GLYPH_FIRMWARE=1)
    add_library(${NAME}_ours parity_ours.cpp)
    target_link_libraries(${NAME}_ours PRIVATE glyph)
    target_link_libraries(${NAME} ${NAME}_ours)
    add_test(NAME ${NAME} COMMAND ${NAME})
endfunction()

add_rivals2_test(rivals2_parity 60726d2)

# The Melee mode of the build Genesis allows, for both of its wavedash angles
if(NOT CARVAC_DIR AND HAYBOX_DIR)
    get_filename_component(CARVAC_DIR "${HAYBOX_DIR}-CarVac" ABSOLUTE)
endif()

function(add_genesis_test NAME COMMIT WIDER)
    set(SOURCE ${CMAKE_BINARY_DIR}/${NAME}_source)
    file(MAKE_DIRECTORY ${SOURCE})
    execute_process(COMMAND git -C "${CARVAC_DIR}" archive -o ${SOURCE}.tar ${COMMIT} include src HAL/pico/include
        RESULT_VARIABLE FAILED ERROR_QUIET)
    if(FAILED)
        message(WARNING "${NAME} is left out: no commit ${COMMIT} at '${CARVAC_DIR}'")
        return()
    endif()
    execute_process(COMMAND ${CMAKE_COMMAND} -E tar xf ${SOURCE}.tar WORKING_DIRECTORY ${SOURCE})
    add_library(${NAME}_theirs
        ${SOURCE}/src/modes/Melee20Button.cpp
        ${SOURCE}/src/modes/MeleeLimits.cpp
        ${SOURCE}/src/core/ControllerMode.cpp
        ${SOURCE}/src/core/InputMode.cpp
        ${SOURCE}/src/core/socd.cpp
    )
    target_include_directories(${NAME}_theirs PUBLIC haybox ${SOURCE}/include ${SOURCE}/HAL/pico/include)
    target_compile_definitions(${NAME}_theirs PUBLIC WIDER=${WIDER})
    add_library(${NAME}_ours parity_ours.cpp)
    target_link_libraries(${NAME}_ours PRIVATE glyph)

    add_executable(${NAME} genesis_parity_test.cpp)
    target_link_libraries(${NAME} ${NAME}_theirs ${NAME}_ours)
    add_test(NAME ${NAME} COMMAND ${NAME})

    add_executable(${NAME}_limiter genesis_limiter_test.cpp)
    target_link_libraries(${NAME}_limiter ${NAME}_theirs ${NAME}_ours)
    foreach(SEED 1 2 3 4 5 6)
        add_test(NAME ${NAME}_limiter_${SEED} COMMAND ${NAME}_limiter ${SEED})
    endforeach()
endfunction()

add_genesis_test(genesis_parity_legacy 4c0c1d87 false)
add_genesis_test(genesis_parity_wider 31430bd3 true)

# The limiter test must notice every one of these small changes to our limiter
function(add_changed_test RELEASE NAME FROM TO)
    file(READ ${REPO}/src/glyph/melee_ruleset.cpp TEXT)
    string(REPLACE "${FROM}" "${TO}" CHANGED "${TEXT}")
    if(CHANGED STREQUAL TEXT)
        message(FATAL_ERROR "'${FROM}' is not in melee_ruleset.cpp")
    endif()
    file(CONFIGURE OUTPUT ${CMAKE_BINARY_DIR}/changed_${NAME}.cpp CONTENT "${CHANGED}" @ONLY)
    add_library(changed_${NAME}_ours parity_ours.cpp ${CMAKE_BINARY_DIR}/changed_${NAME}.cpp)
    target_link_libraries(changed_${NAME}_ours PRIVATE glyph)
    add_executable(changed_${NAME} genesis_limiter_test.cpp)
    target_link_libraries(changed_${NAME} genesis_parity_${RELEASE}_theirs changed_${NAME}_ours)
    add_test(NAME changed_${NAME} COMMAND changed_${NAME} 1)
    set_tests_properties(changed_${NAME} PROPERTIES PASS_REGULAR_EXPRESSION "ours differs")
endfunction()

if(TARGET genesis_parity_legacy_theirs AND TARGET genesis_parity_wider_theirs)
    add_changed_test(legacy travel_time "return 12;" "return 13;")
    add_changed_test(legacy rim_travel_time "? 8 : radius2" "? 9 : radius2")
    add_changed_test(legacy random "0xD9F5u" "0xD9F1u")
    # Only Wider has airdodge angles this rule changes
    add_changed_test(wider airdodge_angle "height * 157" "height * 175")
    add_changed_test(wider airdodge_rim "atLimit(70, 36)" "atLimit(70, 37)")
    add_changed_test(legacy sdi_tap "< 22000)\n            found |= last" "< 22125)\n            found |= last")
    add_changed_test(legacy sdi_quarter_circle "between(3, 0) < 22000" "between(3, 0) < 22125")
    add_changed_test(legacy sdi_diagonal "between(4, 0) < 32000" "between(4, 0) < 32125")
    add_changed_test(legacy sdi_slowdown "4 * 16 * kMs;" "4 * 16 * kMs + kSample;")
    add_changed_test(legacy pivot_length "kFrame + kHalfFrame" "kFrame + kHalfFrame + kSample")
    add_changed_test(legacy pivot_age "> 8 * 16 * kMs" "> 8 * 16 * kMs + kSample")
    add_changed_test(legacy pivot_stale "> 15 * 16 * kMs / 2" "> 15 * 16 * kMs / 2 + kSample")
    add_changed_test(legacy tap_jump_shutoff "> 4 * 16 * kMs)" "> 4 * 16 * kMs + kSample)")
    add_changed_test(legacy crouch_window "< 3 * 16 * kMs" "< 3 * 16 * kMs + kSample")
    add_changed_test(legacy jump_length "< 2 * 16 * kMs" "< 2 * 16 * kMs + kSample")
    add_changed_test(legacy change_waits "pressed != sampled" "false")
    add_changed_test(legacy change_adds_a_sample "limiter = before;" "")
    add_changed_test(legacy wrapping_time "now - change.time > 256" "uint16_t(now - change.time) > 256")
endif()
