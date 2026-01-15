set(CUR_LIB boards__${BOARD}__${CHIP})
set(BOARD_DIR "${CMAKE_CURRENT_SOURCE_DIR}/${ARCH}/${BOARD}")
add_library(${CUR_LIB} STATIC)
set_target_properties(${CUR_LIB} PROPERTIES CUR_LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR})

add_subdirectory(${BOARD_DIR})

# Link the SDK include interface so arch sources can find SDK headers
target_link_libraries(${CUR_LIB}
	PUBLIC arch__${ARCH}
	PUBLIC	drivers
)

add_link_libs(${CUR_LIB})