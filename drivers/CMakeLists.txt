set(CUR_LIB "drivers")

add_library(${CUR_LIB} STATIC)
set_target_properties(${CUR_LIB} PROPERTIES CUR_LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR})

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/clock)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/flash)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/gpio)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/key)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/led)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/spi)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/usart)
#add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/usb)

# Link the SDK include interface so arch sources can find SDK headers
target_link_libraries(${CUR_LIB}
	PUBLIC arch__${ARCH}
	PUBLIC boards__${BOARD}__${CHIP}
	# PUBLIC lib__cli
)
