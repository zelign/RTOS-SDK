# STC-ISP programming

The 8051 products generate Intel HEX firmware:

```
output/8051-{board}-{kernel}-{soc}/firmware.hex
```

Download with the STC-ISP tool:

1. Open STC-ISP and select the exact MCU (STC89C51RC/STC89C52RC).
2. Select the USB-serial COM port and the 11.0592 MHz clock.
3. Click **Open Code File** and choose `firmware.hex`.
4. Power-cycle the board while STC-ISP is waiting for the ISP handshake.

`west flash` prints the same path and instructions for 8051 builds. If you use
a command-line programmer such as `stcgal`, set `STC_ISP_CMD` to the command
prefix, for example:

```sh
STC_ISP_CMD="stcgal -P stc89" west flash
```

The SDK's validation scope is build/link only; actual STC-ISP programming was
not performed in the development environment.
