#!/usr/bin/env python3
"""Generate clean vector-style PNG figures for the SDK manual."""

from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

OUT = Path(__file__).resolve().parent / "figures"
OUT.mkdir(parents=True, exist_ok=True)
FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
BOLD = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
W, H = 1600, 900
BG = "white"
INK = "#1f2933"
BLUE = "#dbeafe"
BLUE_B = "#2563eb"
GRAY = "#f3f4f6"
GRAY_B = "#6b7280"
GREEN = "#dcfce7"
GREEN_B = "#16a34a"
ORANGE = "#ffedd5"
ORANGE_B = "#ea580c"
PURPLE = "#ede9fe"
PURPLE_B = "#7c3aed"


def font(size, bold=False):
    return ImageFont.truetype(BOLD if bold else FONT, size)


def box(d, xy, text, fill, outline, size=24, bold=False):
    d.rounded_rectangle(xy, radius=14, fill=fill, outline=outline, width=3)
    x0, y0, x1, y1 = xy
    lines = text.split("\n")
    f = font(size, bold)
    total = sum(d.textbbox((0, 0), ln, font=f)[3] for ln in lines) + (len(lines) - 1) * 6
    y = y0 + (y1 - y0 - total) / 2
    for ln in lines:
        bbox = d.textbbox((0, 0), ln, font=f)
        w = bbox[2] - bbox[0]
        d.text(((x0 + x1 - w) / 2, y), ln, font=f, fill=INK)
        y += bbox[3] + 6


def arrow(d, start, end, color=GRAY_B, width=4):
    d.line([start, end], fill=color, width=width)
    import math
    ang = math.atan2(end[1] - start[1], end[0] - start[0])
    L = 16
    for s in (-0.5, 0.5):
        d.line([end, (end[0] - L * math.cos(ang + s), end[1] - L * math.sin(ang + s))],
               fill=color, width=width)


def title(d, text, sub=None):
    d.text((60, 40), text, font=font(34, True), fill=INK)
    if sub:
        d.text((60, 86), sub, font=font(20), fill=GRAY_B)


def arch():
    im = Image.new("RGB", (W, H), BG); d = ImageDraw.Draw(im)
    title(d, "Figure 1. Layered RTOS-SDK architecture", "Applications use stable framework APIs; board and SoC data are isolated from portable drivers.")
    box(d, (80, 150, 1520, 230), "Application products (z100mini, f407t100, 8051)", ORANGE, ORANGE_B, 28, True)
    box(d, (80, 270, 1520, 360), "Middleware: POSIX layer | USB stacks | littlefs / FatFs / FileX | settings + FlashDB", PURPLE, PURPLE_B, 24)
    box(d, (80, 400, 1520, 500), "Device model and portable drivers\nGPIO, LED, KEY, UART, SPI, I2C, NOR flash, SDIO, nRF24L01, LCD, touch, RTC, USB DC", BLUE, BLUE_B, 24)
    box(d, (80, 540, 1520, 630), "SoC hardware abstraction (soc.h): clock, GPIO, UART, SPI, SDIO, FSMC, RTC, USB", GREEN, GREEN_B, 24)
    box(d, (80, 670, 760, 800), "STM32F1 / STM32F4\nCMSIS + register backends", GRAY, GRAY_B, 24)
    box(d, (840, 670, 1520, 800), "STC89C52 (8051)\nSDCC board package", GRAY, GRAY_B, 24)
    box(d, (1180, 270, 1520, 360), "Kernels: FreeRTOS, uC/OS-II, uC/OS-III, RT-Thread", GREEN, GREEN_B, 20)
    arrow(d, (800, 230), (800, 270)); arrow(d, (800, 360), (800, 400))
    arrow(d, (800, 500), (800, 540)); arrow(d, (800, 630), (760, 670)); arrow(d, (800, 630), (1180, 670))
    im.save(OUT / "architecture.png")


def boot():
    im = Image.new("RGB", (W, H), BG); d = ImageDraw.Draw(im)
    title(d, "Figure 2. Boot and scheduler-start flow", "Reset executes board clock setup, device initcalls and then enters the application main().")
    steps = [("Reset vector", 70), ("Copy .data\nzero .bss", 210), ("board clock\n(BOOT_INIT_1)", 350),
             ("device initcalls\n(BOOT_INIT_2/3)", 490), ("main()", 630), ("app_init()", 770),
             ("rtos_kernel_init()", 910), ("rtos_kernel_run(entry)", 1050), ("scheduler +\napplication", 1190)]
    for text, x in steps:
        box(d, (x, 330, x + 120, 470), text, BLUE, BLUE_B, 19)
    for i in range(len(steps) - 1):
        arrow(d, (steps[i][1] + 120, 400), (steps[i+1][1], 400))
    box(d, (430, 570, 1170, 660), "Device model: .device section + initialization levels\n(PRE_KERNEL, POST_KERNEL, APPLICATION)", GRAY, GRAY_B, 20)
    arrow(d, (800, 470), (800, 570))
    box(d, (480, 710, 1120, 800), "POSIX / USB / filesystem / settings services", PURPLE, PURPLE_B, 22)
    arrow(d, (800, 660), (800, 710))
    im.save(OUT / "boot_flow.png")


def driver():
    im = Image.new("RGB", (W, H), BG); d = ImageDraw.Draw(im)
    title(d, "Figure 3. Device registration and portable driver model", "Board files own pin and register data; the driver implementation is shared by every board.")
    box(d, (60, 150, 400, 280), "Board configuration\nboard_cfg.h + board_devices.c", ORANGE, ORANGE_B, 21)
    box(d, (470, 150, 810, 280), "DEVICE_DEFINE(name,\ninit, config, api, level)", BLUE, BLUE_B, 21)
    box(d, (880, 150, 1220, 280), ".device linker section\n+ initcall level", GREEN, GREEN_B, 21)
    box(d, (1290, 150, 1540, 280), "device_get_binding()", PURPLE, PURPLE_B, 21)
    box(d, (470, 380, 810, 500), "Portable driver implementation\n(led.c, usart.c, nor_flash.c ...)", BLUE, BLUE_B, 21)
    box(d, (880, 380, 1220, 500), "soc.h API\n(clock, GPIO, UART, SPI ...)", GREEN, GREEN_B, 21)
    box(d, (1290, 380, 1540, 500), "SoC backends (drivers)\nSTM32F1/F4", GRAY, GRAY_B, 21)
    arrow(d, (400, 215), (470, 215)); arrow(d, (810, 215), (880, 215)); arrow(d, (1220, 215), (1290, 215))
    arrow(d, (640, 280), (640, 380)); arrow(d, (810, 440), (880, 440)); arrow(d, (1220, 440), (1290, 440))
    box(d, (470, 590, 1220, 710), "Multiple instances supported: callbacks receive struct device *\nand read dev->config; no global per-driver state is required.", GRAY, GRAY_B, 20)
    im.save(OUT / "driver_model.png")


def west():
    im = Image.new("RGB", (W, H), BG); d = ImageDraw.Draw(im)
    title(d, "Figure 4. West-driven configuration and build flow", "The selected defconfig and its identity are the single source of truth for west build.")
    steps = [("west config\nsingle-level list", 60), (".west/config", 260), ("west build", 460),
             ("sdk_build.py\nKconfig merge", 660), ("autoconfig.h\nautoconfig.cmake", 860),
             ("CMake + Ninja", 1060), ("output/\narch-board-kernel-soc", 1260)]
    for text, x in steps:
        box(d, (x, 300, x + 170, 440), text, BLUE if x < 1200 else GREEN, BLUE_B if x < 1200 else GREEN_B, 19)
    for i in range(len(steps) - 1):
        arrow(d, (steps[i][1] + 170, 370), (steps[i+1][1], 370))
    box(d, (260, 560, 740, 660), "west validate\nmatrix build + logs", PURPLE, PURPLE_B, 21)
    box(d, (860, 560, 1340, 660), "west flash\nst-flash + board/soc identity", ORANGE, ORANGE_B, 21)
    arrow(d, (600, 440), (600, 560)); arrow(d, (1140, 440), (1140, 560))
    im.save(OUT / "west_flow.png")


def memory():
    im = Image.new("RGB", (W, H), BG); d = ImageDraw.Draw(im)
    title(d, "Figure 5. Default memory layout", "The linker scripts reserve vectors, initcalls, device records, data/bss, PSP, heap and MSP.")
    box(d, (80, 150, 520, 800), "STM32F103ZET6\nFLASH 512 KiB @ 0x08000000\nRAM 64 KiB @ 0x20000000", BLUE, BLUE_B, 24)
    box(d, (580, 150, 1020, 800), "STM32F407ZGT6\nFLASH 1 MiB @ 0x08000000\nSRAM 128 KiB + CCM 64 KiB", GREEN, GREEN_B, 24)
    box(d, (1080, 150, 1520, 800), "STC89C52\nCODE 8 KiB\nXDATA 256 B / IDATA 256 B", ORANGE, ORANGE_B, 24)
    for x in (150, 650, 1150):
        for i, label in enumerate([".vector", ".text/.rodata", ".init_call", ".device", ".data/.bss", ".psp/.heap/.msp"]):
            y = 230 + i * 85
            d.rounded_rectangle((x, y, x + 330, y + 62), radius=8, fill=GRAY, outline=GRAY_B, width=2)
            d.text((x + 16, y + 18), label, font=font(19), fill=INK)
    im.save(OUT / "memory_map.png")


def kernels():
    im = Image.new("RGB", (W, H), BG); d = ImageDraw.Draw(im)
    title(d, "Figure 6. Kernel-neutral POSIX layer", "One application binary contract; four kernel ports.")
    box(d, (80, 150, 1520, 240), "Application: pthread / mutex / semaphore / message queue / clock / delay", ORANGE, ORANGE_B, 26)
    box(d, (80, 290, 1520, 390), "Unified rtos_* API and POSIX-style semantics (lib/posix/include/posix.h)", PURPLE, PURPLE_B, 24)
    ks = ["FreeRTOS port", "uC/OS-II port", "uC/OS-III port", "RT-Thread port"]
    for i, k in enumerate(ks):
        x = 80 + i * 365
        box(d, (x, 470, x + 330, 590), k, BLUE, BLUE_B, 22)
        arrow(d, (x + 165, 390), (x + 165, 470))
    box(d, (80, 690, 1520, 800), "Kernel runtime: scheduler, tick, context switch, interrupt masking", GREEN, GREEN_B, 24)
    for i in range(4):
        arrow(d, (245 + i * 365, 590), (245 + i * 365, 690))
    im.save(OUT / "kernel_layer.png")


if __name__ == "__main__":
    arch(); boot(); driver(); west(); memory(); kernels()
    print("figures written to", OUT)
