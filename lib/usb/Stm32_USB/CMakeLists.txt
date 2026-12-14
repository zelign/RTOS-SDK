set(SOURCE_FILES
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Core/Src/usbd_conf_template.c
	${CMAKE_CURRENT_SOURCE_DIR}/device/Core/Src/usbd_ioreq.c
	${CMAKE_CURRENT_SOURCE_DIR}/device/Core/Src/usbd_core.c
	${CMAKE_CURRENT_SOURCE_DIR}/device/Core/Src/usbd_ctlreq.c
	${CMAKE_CURRENT_SOURCE_DIR}/device/Core/Src/usbd_desc_template.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/DFU/Src/usbd_dfu.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/DFU/Src/usbd_dfu_media_template.c
	${CMAKE_CURRENT_SOURCE_DIR}/device/Class/CDC/Src/usbd_cdc_if_template.c
	${CMAKE_CURRENT_SOURCE_DIR}/device/Class/CDC/Src/usbd_cdc.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/VIDEO/Src/usbd_video_if_template.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/VIDEO/Src/usbd_video.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/HID/Src/usbd_hid.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/MSC/Src/usbd_msc_bot.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/MSC/Src/usbd_msc_storage_template.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/MSC/Src/usbd_msc_data.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/MSC/Src/usbd_msc.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/MSC/Src/usbd_msc_scsi.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/CCID/Src/usbd_ccid.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/CCID/Src/usbd_ccid_if_template.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/CCID/Src/usbd_ccid_cmd.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/CCID/Src/usbd_ccid_smartcard_template.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/CCID/Src/usbd_ccid_sc_if_template.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/CDC_ECM/Src/usbd_cdc_ecm.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/CDC_ECM/Src/usbd_cdc_ecm_if_template.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/MTP/Src/usbd_mtp_if_template.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/MTP/Src/usbd_mtp_opt.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/MTP/Src/usbd_mtp_storage.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/MTP/Src/usbd_mtp.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/Template/Src/usbd_template.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/CompositeBuilder/Src/usbd_composite_builder.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/AUDIO/Src/usbd_audio_if_template.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/AUDIO/Src/usbd_audio.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/Printer/Src/usbd_printer.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/Printer/Src/usbd_printer_if_template.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/CDC_RNDIS/Src/usbd_cdc_rndis.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/CDC_RNDIS/Src/usbd_cdc_rndis_if_template.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/CustomHID/Src/usbd_customhid_if_template.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/CustomHID/Src/usbd_customhid.c
	# ${CMAKE_CURRENT_SOURCE_DIR}/device/Class/BillBoard/Src/usbd_billboard.c
)

set(INCLUDE_DIRS
	${CMAKE_CURRENT_SOURCE_DIR}/device/Core/Inc
	${CMAKE_CURRENT_SOURCE_DIR}/device/Class/DFU/Inc
	${CMAKE_CURRENT_SOURCE_DIR}/device/Class/CDC/Inc
	${CMAKE_CURRENT_SOURCE_DIR}/device/Class/VIDEO/Inc
	${CMAKE_CURRENT_SOURCE_DIR}/device/Class/HID/Inc
	${CMAKE_CURRENT_SOURCE_DIR}/device/Class/MSC/Inc
	${CMAKE_CURRENT_SOURCE_DIR}/device/Class/CCID/Inc
	${CMAKE_CURRENT_SOURCE_DIR}/device/Class/CDC_ECM/Inc
	${CMAKE_CURRENT_SOURCE_DIR}/device/Class/MTP/Inc
	${CMAKE_CURRENT_SOURCE_DIR}/device/Class/Template/Inc
	${CMAKE_CURRENT_SOURCE_DIR}/device/Class/CompositeBuilder/Inc
	${CMAKE_CURRENT_SOURCE_DIR}/device/Class/AUDIO/Inc
	${CMAKE_CURRENT_SOURCE_DIR}/device/Class/Printer/Inc
	${CMAKE_CURRENT_SOURCE_DIR}/device/Class/CDC_RNDIS/Inc
	${CMAKE_CURRENT_SOURCE_DIR}/device/Class/CustomHID/Inc
	${CMAKE_CURRENT_SOURCE_DIR}/device/Class/BillBoard/Inc
)

target_sources(${CUR_LIB} PRIVATE ${SOURCE_FILES})
target_include_directories(${CUR_LIB} PUBLIC ${INCLUDE_DIRS})

add_link_objs("${SOURCE_FILES}")
add_link_libs(${CUR_LIB})
