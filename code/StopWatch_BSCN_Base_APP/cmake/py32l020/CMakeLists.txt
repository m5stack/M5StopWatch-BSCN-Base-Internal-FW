cmake_minimum_required(VERSION 3.22)

enable_language(C ASM)

set(PY32L020_DRIVERS_DIR "${CMAKE_SOURCE_DIR}/Drivers")

if(NOT EXISTS "${PY32L020_DRIVERS_DIR}/PY32L020_HAL_Driver/Inc/py32l020_ll_utils.h")
    message(FATAL_ERROR "PY32L020 drivers not found: ${PY32L020_DRIVERS_DIR}")
endif()

set(PY32L020_Defines
    PY32L020x5
    USE_FULL_LL_DRIVER
    $<$<CONFIG:Debug>:DEBUG>
)

set(PY32L020_Include_Dirs
    ${CMAKE_SOURCE_DIR}/Core/Inc
    ${CMAKE_SOURCE_DIR}/Core/User/gpio
    ${CMAKE_SOURCE_DIR}/Core/User/iwdg
    ${CMAKE_SOURCE_DIR}/Core/User/protocol
    ${CMAKE_SOURCE_DIR}/Core/User/sys
    ${CMAKE_SOURCE_DIR}/Core/User/uart
    ${PY32L020_DRIVERS_DIR}/BSP/PY32L020xx_Start_Kit
    ${PY32L020_DRIVERS_DIR}/PY32L020_HAL_Driver/Inc
    ${PY32L020_DRIVERS_DIR}/CMSIS/Device/PY32L0xx/Include
    ${PY32L020_DRIVERS_DIR}/CMSIS/Include
)

set(PY32L020_Application_Src
    ${CMAKE_SOURCE_DIR}/Core/Src/main.c
    ${CMAKE_SOURCE_DIR}/Core/Src/py32l020_it.c
    ${CMAKE_SOURCE_DIR}/Core/Src/system_py32l020.c
    ${CMAKE_SOURCE_DIR}/Core/User/gpio/gpio.c
    ${CMAKE_SOURCE_DIR}/Core/User/iwdg/iwdg.c
    ${CMAKE_SOURCE_DIR}/Core/User/protocol/protocol.c
    ${CMAKE_SOURCE_DIR}/Core/User/sys/sys_timer.c
    ${CMAKE_SOURCE_DIR}/Core/User/uart/uart.c
    ${CMAKE_SOURCE_DIR}/startup_py32l020xx.s
)

set(PY32L020_Drivers_Src
    ${PY32L020_DRIVERS_DIR}/PY32L020_HAL_Driver/Src/py32l020_ll_gpio.c
    ${PY32L020_DRIVERS_DIR}/PY32L020_HAL_Driver/Src/py32l020_ll_usart.c
    ${PY32L020_DRIVERS_DIR}/PY32L020_HAL_Driver/Src/py32l020_ll_utils.c
    ${PY32L020_DRIVERS_DIR}/PY32L020_HAL_Driver/Src/py32l020_ll_rcc.c
)

add_library(py32l020 INTERFACE)
target_include_directories(py32l020 INTERFACE ${PY32L020_Include_Dirs})
target_compile_definitions(py32l020 INTERFACE ${PY32L020_Defines})

add_library(PY32L020_Drivers OBJECT)
target_sources(PY32L020_Drivers PRIVATE ${PY32L020_Drivers_Src})
target_link_libraries(PY32L020_Drivers PUBLIC py32l020)

target_sources(${CMAKE_PROJECT_NAME} PRIVATE ${PY32L020_Application_Src})
target_link_libraries(${CMAKE_PROJECT_NAME}
    py32l020
    PY32L020_Drivers
    ${TOOLCHAIN_LINK_LIBRARIES}
)

set_target_properties(${CMAKE_PROJECT_NAME} PROPERTIES
    ADDITIONAL_CLEAN_FILES ${CMAKE_PROJECT_NAME}.map
)

if((CMAKE_C_STANDARD EQUAL 90) OR (CMAKE_C_STANDARD EQUAL 99))
    message(FATAL_ERROR "Generated code requires C11 or higher")
endif()
