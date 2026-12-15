# Retained for compatibility with existing SDK CMake files.
#
# Products link ${LINK_LIBS} with --whole-archive, so source objects belonging
# to SDK libraries (including initcall/device sections) are always pulled in.
# Listing individual object files here would be redundant and fragile across
# toolchains that use a different object suffix.
function(add_link_objs para)
	set(_unused "${para} ${ARGN}")
endfunction()

function(add_link_libs para)
	get_target_property(_type ${para} TYPE)
	message(STATUS "${_type}: ${para}")
	list(FIND LINK_LIBS "${para}" _idx)
	if(_idx EQUAL -1)
		set(LINK_LIBS "${LINK_LIBS};${para}" CACHE INTERNAL "")
	endif()
endfunction()

function(add_link_ifs para)
	get_target_property(_type ${para} TYPE)
	message(STATUS "${_type}: ${para}")
	get_target_property(CUR_LIB_DIR ${para} CUR_LIB_DIR)
	target_include_directories(${CUR_LIB} INTERFACE ${CUR_LIB_DIR})
	get_target_property(_iface ${CUR_LIB} INTERFACE_LINK_LIBRARIES)
	message(STATUS "${CUR_LIB} INTERFACE_LINK_LIBRARIES = ${_iface}")
endfunction()
