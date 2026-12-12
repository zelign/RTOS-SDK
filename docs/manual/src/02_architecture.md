# 2. System Architecture

## 2.1 Layer model

The SDK is organized into five functional layers (Figure 1):

1. **Application products** (`products/`): board-independent application logic.
2. **Middleware** (`lib/`): POSIX services, USB stacks, file systems, settings,
   FlashDB, and the C library.
3. **Portable drivers** (`drivers/`): device model and board-independent
   peripheral logic.
4. **SoC abstraction** (`soc/`): CMSIS headers and register-level backends.
5. **Hardware** (`boards/`, linker scripts, startup code).

Kernels are a cross-cutting concern: the selected kernel supplies scheduling,
tick, context switching, and synchronization primitives to the POSIX layer.

## 2.2 Boot flow

The reset vector executes the architecture startup file:

1. copy `.data` from flash to SRAM;
2. zero `.bss`;
3. run boot initcalls (level 1–3);
4. switch to the process stack pointer (PSP);
5. call `main()`.

Board clock initialization is a `BOOT_INIT_1` callback. Device initialization
is performed by the device model at the level declared in `DEVICE_DEFINE()`.
The application creates its initial thread with `pthread_create()` and calls
`pthread_exit(NULL)` from `main()`. The POSIX port lazily initializes the
selected kernel and starts its scheduler from that standard POSIX call.

![Boot flow](figures/boot_flow.png)

**Figure 2.** Reset, device initialization, application entry, and scheduler
start.

## 2.3 Device model flow

A board declares a configuration record, for example:

```c
static const struct uart_config uart1_cfg = {
    .base = USART1,
    .tx_port = GPIOA, .tx_pin = 9, .tx_af = 7,
    .rx_port = GPIOA, .rx_pin = 10, .rx_af = 7,
    .pclk_hz = 84000000, .baud = 115200,
};
DEVICE_DEFINE(uart1, "uart1", uart_device_init, &uart1_cfg,
              NULL, &uart_api, DEVICE_INIT_PRE_KERNEL);
```

The `DEVICE_DEFINE()` macro places a pointer to the device in the `.device`
linker section and creates an initcall at the requested level. Drivers do not
contain board pin numbers; they read `dev->config`.

![Driver model](figures/driver_model.png)

**Figure 3.** Board configuration, device registration, portable driver, SoC
API, and SoC backend.

## 2.4 Kernel-neutral execution

The application uses `posix.h` for threads and synchronization. Only one kernel
port is compiled. The sequence is:

```c
pthread_t thread;
pthread_create(&thread, NULL, application_entry, NULL);
pthread_exit(NULL);   /* the POSIX port starts the scheduler */
```

The initial thread executes `application_entry()` after the scheduler starts.
Further threads and synchronization use only `pthread_*`, `sem_*`, `mq_*` and
`clock_*` calls.

![Kernel layer](figures/kernel_layer.png)

**Figure 6.** The POSIX API and the four kernel ports.

## 2.5 Memory layout

The F103 linker maps 512 KiB flash and 64 KiB SRAM. The F407 linker maps 1 MiB
flash, 128 KiB SRAM, and 64 KiB CCM. The 8051 product uses SDCC's code/XDATA
model. `.init_call` and `.device` sections are retained by `KEEP()` so that
link-time garbage collection does not remove registration records.

![Memory layout](figures/memory_map.png)

**Figure 5.** Default memory regions and retained metadata sections.
