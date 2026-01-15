set(CUR_LIB "lib__libc")
add_library(${CUR_LIB} STATIC)
set_target_properties(${CUR_LIB} PROPERTIES CUR_LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR})

set(SM_LIBC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/sm_libc")
add_subdirectory("${SM_LIBC_DIR}")

# Link the SDK include interface so arch sources can find SDK headers
target_link_libraries(${CUR_LIB} PUBLIC arch__${ARCH})
