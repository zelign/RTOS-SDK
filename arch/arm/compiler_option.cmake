
set(TARGET_OUTPUT "${SDK_DIR}/output/${ARCH}-${BOARD}-${PRODUCT}")
set(LD_SCRIPT "${SDK_DIR}/boards/${ARCH}/${BOARD}/lscript.ld")
set(LD_OPTIONS \
	"-Wl,-Map=${TARGET_OUTPUT}/${BOARD}-${CHIP}.map,
	--cref,--gc-sections,-lgcc,
	-T${LD_SCRIPT},--print-memory-usage,-nostdlib")