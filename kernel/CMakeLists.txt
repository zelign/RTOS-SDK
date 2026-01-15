# Provide FreeRTOS with the board config directory so it can find FreeRTOSConfig.h
set(FREERTOS_CONFIG_FILE_DIRECTORY "${SDK_DIR}/boards/${ARCH}/${BOARD}" CACHE STRING "")
set(FREERTOS_PORT GCC_ARM_CM4F CACHE STRING "")
add_subdirectory("FreeRTOS")
