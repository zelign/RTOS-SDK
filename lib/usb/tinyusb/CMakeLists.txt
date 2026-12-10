set(CUR_LIB lib__tinyusb)
add_library(${CUR_LIB} STATIC)
set_target_properties(${CUR_LIB} PROPERTIES CUR_LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR})

set(TINYUSB_DIR ${SDK_DIR}/lib/usb/tinyusb/upstream)
set(SOURCE_FILES
	${TINYUSB_DIR}/src/tusb.c
	${TINYUSB_DIR}/src/common/tusb_fifo.c
	${TINYUSB_DIR}/src/device/usbd.c
	${TINYUSB_DIR}/src/class/cdc/cdc_device.c
	${TINYUSB_DIR}/src/portable/st/stm32_fsdev/dcd_stm32_fsdev.c
	${TINYUSB_DIR}/src/portable/st/stm32_fsdev/fsdev_common.c
	${CMAKE_CURRENT_SOURCE_DIR}/usb_device.c
)

target_sources(${CUR_LIB} PRIVATE ${SOURCE_FILES})
target_include_directories(${CUR_LIB} PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}
	${TINYUSB_DIR}/src
	${SDK_DIR}/lib/usb/include
)

target_link_libraries(${CUR_LIB}
	PUBLIC arch__${ARCH}
	PUBLIC boards__${BOARD}__${CHIP}
	PUBLIC drivers
)

add_link_libs("${CUR_LIB}")
add_link_objs("${SOURCE_FILES}")
