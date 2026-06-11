cmake_minimum_required(VERSION 3.20)
project(school_bus_stm32n6_platform C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
option(ENABLE_SANITIZERS "Enable host sanitizers" ON)

if(ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

add_compile_options(-Wall -Wextra -Wpedantic -Werror)

add_library(school_bus_core
    src/ai/ai_person_detector.c
    src/app/actuator_arbitrator.c
    src/app/safety_state_machine.c
    src/drivers/can_transceiver.c
    src/drivers/door_switch.c
    src/drivers/fsr406.c
    src/drivers/tmp117.c
    src/services/distance_filter.c
    src/services/dtc_service.c
    src/services/health_monitor.c
    src/services/protocol.c
    src/services/sensor_freshness.c
    src/services/speed_estimator.c
    src/services/upgrade_manager.c)

target_include_directories(school_bus_core PUBLIC
    include/ai include/application include/devices include/platform include/services)

add_executable(host_sim host_sim/main.c)
target_link_libraries(host_sim PRIVATE school_bus_core m)

enable_testing()
add_executable(unit_tests tests/test_main.c)
target_link_libraries(unit_tests PRIVATE school_bus_core m)
add_test(NAME unit_tests COMMAND unit_tests)

