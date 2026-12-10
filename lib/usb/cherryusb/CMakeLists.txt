set(CUR_LIB lib__cherryusb)
add_library(${CUR_LIB} STATIC)
set_target_properties(${CUR_LIB} PROPERTIES CUR_LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR})

set(CHERRY_DIR ${SDK_DIR}/lib/usb/cherryusb/upstream)
set(SOURCE_FILES
	${CHERRY_DIR}/core/usbd_core.c
	${CHERRY_DIR}/class/cdc/usbd_cdc_acm.c
	${CHERRY_DIR}/port/fsdev/usb_dc_fsdev.c
	${CMAKE_CURRENT_SOURCE_DIR}/cherryusb_port.c
)

target_sources(${CUR_LIB} PRIVATE ${SOURCE_FILES})
target_include_directories(${CUR_LIB} PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}
	${CHERRY_DIR}
	${CHERRY_DIR}/common
	${CHERRY_DIR}/core
	${CHERRY_DIR}/class/cdc
	${CHERRY_DIR}/port/fsdev
	${SDK_DIR}/lib/usb/include
)

target_link_libraries(${CUR_LIB}
	PUBLIC arch__${ARCH}
	PUBLIC boards__${BOARD}__${CHIP}
	PUBLIC drivers
)

add_link_libs("${CUR_LIB}")
add_link_objs("${SOURCE_FILES}")
