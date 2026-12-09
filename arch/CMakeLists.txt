set(CUR_LIB "arch__${ARCH}")
add_library(${CUR_LIB} STATIC)
set_target_properties(${CUR_LIB} PROPERTIES CUR_LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR})

add_subdirectory(${ARCH})

add_link_libs(${CUR_LIB})
