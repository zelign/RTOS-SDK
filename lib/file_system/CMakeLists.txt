set(CUR_LIB "lib__FileX")
add_library(${CUR_LIB} STATIC)
set_target_properties(${CUR_LIB} PROPERTIES CUR_LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR})

set(FILEX_LIBC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/FileX")
add_subdirectory("${FILEX_LIBC_DIR}")

# Link the SDK include interface so arch sources can find SDK headers
target_link_libraries(${CUR_LIB} PUBLIC arch__${ARCH})
