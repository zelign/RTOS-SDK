# clock.c contains both the optional public clock device and the STM32 clock
# primitives required by the board boot path.
set(SOURCE_FILES ${CMAKE_CURRENT_SOURCE_DIR}/clock.c)
set(INCLUDE_DIRS ${CMAKE_CURRENT_SOURCE_DIR})
target_sources(${CUR_LIB} PRIVATE ${SOURCE_FILES})
target_include_directories(${CUR_LIB} PUBLIC ${INCLUDE_DIRS})
add_link_objs(${SOURCE_FILES})
