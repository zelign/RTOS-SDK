# 6. Kernels and POSIX Compatibility

## 6.1 Kernel selection

Kconfig selects exactly one kernel:

* `CONFIG_FREERTOS`
* `CONFIG_UCOSII`
* `CONFIG_UCOSIII`
* `CONFIG_RT_THREAD`
* `CONFIG_KERNEL_NONE` (bare metal)

The kernel target provides scheduler, tick, context switching, and
synchronization. Kernel sources are vendored under `kernel/`; uC/OS-II and
uC/OS-III use the official Weston Embedded ports for ARMv7-M, and RT-Thread uses
its Cortex-M3 port. uC/CPU and uC/LIB are treated as libraries and live in
`lib/uc_cpu` and `lib/uc_lib`.

## 6.2 POSIX-style API

`lib/posix/include/posix.h` defines the unified interface. All functions use
the `rtos_` prefix to avoid collisions with newlib's reserved POSIX types.

### Threads

```c
rtos_thread_t thread;
int rtos_thread_create(rtos_thread_t *thread, const void *attr,
                       void *(*start_routine)(void *), void *arg);
int rtos_thread_join(rtos_thread_t thread, void **retval);
int rtos_thread_detach(rtos_thread_t thread);
void rtos_thread_exit(void *retval);
```

### Mutexes

```c
rtos_mutex_t mutex;
int rtos_mutex_init(rtos_mutex_t *mutex, const void *attr);
int rtos_mutex_lock(rtos_mutex_t *mutex);
int rtos_mutex_unlock(rtos_mutex_t *mutex);
int rtos_mutex_destroy(rtos_mutex_t *mutex);
```

### Semaphores

```c
rtos_sem_t sem;
int rtos_sem_init(rtos_sem_t *sem, int pshared, unsigned int value);
int rtos_sem_wait(rtos_sem_t *sem);
int rtos_sem_trywait(rtos_sem_t *sem);
int rtos_sem_post(rtos_sem_t *sem);
int rtos_sem_destroy(rtos_sem_t *sem);
```

### Message queues

```c
rtos_mqd_t mq = rtos_mq_open("demo", 0);
int rtos_mq_send(rtos_mqd_t mq, const char *msg, size_t len, unsigned prio);
long rtos_mq_receive(rtos_mqd_t mq, char *msg, size_t len, unsigned *prio);
int rtos_mq_close(rtos_mqd_t mq);
```

### Time

```c
struct rtos_timespec ts;
rtos_clock_gettime(RTOS_CLOCK_MONOTONIC, &ts);
rtos_usleep(2000);
```

## 6.3 Kernel lifecycle

```c
void rtos_kernel_init(void);
void rtos_kernel_run(int (*entry)(void));
```

`rtos_kernel_init()` performs kernel-specific initialization:

* FreeRTOS: no-op (the scheduler is started by `rtos_kernel_run`).
* uC/OS-II: `OSInit()`.
* uC/OS-III: `CPU_Init()` and `OSInit()`.
* RT-Thread: board init, timer init, scheduler init.

`rtos_kernel_run()` creates a kernel thread for `entry()` and starts the
scheduler. The SysTick/DWT time base is initialized before the application
thread begins.

## 6.4 Port mapping

| POSIX operation | FreeRTOS | uC/OS-II | uC/OS-III | RT-Thread |
| --- | --- | --- | --- | --- |
| thread | `xTaskCreate` | `OSTaskCreate` | `OSTaskCreate` | `rt_thread_create` |
| mutex | `xSemaphoreCreateMutex` | `OSMutexCreate` | `OSMutexCreate` | `rt_mutex_create` |
| semaphore | counting semaphore | `OSSemCreate` | `OSSemCreate` | `rt_sem_create` |
| message queue | `xQueueCreate` | `OSQCreate` | `OSQCreate` | `rt_mq_create` |
| delay | `vTaskDelay` | `OSTimeDly` | `OSTimeDly` | `rt_thread_mdelay` |
| tick | `xTaskGetTickCount` | `OSTimeGet` | `OSTimeGet` | `rt_tick_get` |

## 6.5 Application example

```c
static rtos_mutex_t lock;
static rtos_sem_t ready;

static void *worker(void *arg)
{
    rtos_mutex_lock(&lock);
    rtos_usleep(2000);
    rtos_mutex_unlock(&lock);
    rtos_sem_post(&ready);
    return NULL;
}

static int app(void)
{
    rtos_thread_t t;
    rtos_mutex_init(&lock, NULL);
    rtos_sem_init(&ready, 0, 0);
    rtos_thread_create(&t, NULL, worker, NULL);
    rtos_sem_wait(&ready);
    rtos_thread_join(t, NULL);
    return 0;
}

int main(void)
{
    app_init();
    rtos_kernel_init();
    rtos_kernel_run(app);
}
```

## 6.7 8051 kernel ports

The 8051 product compiles four kernel configurations:

* **FreeRTOS** — the official SDCC/Cygnal 8051 port, adapted to the STC Timer 2
  register names through `freertos_cygnal_compat.h`.
* **uC/OS-II** — portable kernel sources with a project-side 8051 port.
* **uC/OS-III** — portable kernel sources with a minimal uC/CPU-compatible
  8051 header and project-side port.
* **RT-Thread Nano** — a project-side 8051 libcpu/compiler adapter.

The FreeRTOS port contains the upstream context-switch logic. The uC/OS-II,
uC/OS-III and RT-Thread 8051 ports provide build-compatible context-switch,
timer and heap stubs; they are validated for compilation/linking only. Real
8051 scheduling and STC-ISP execution are not hardware-validated in this
environment.

## 6.6 Constraints

* uC/OS-II and uC/OS-III priorities are mapped to fixed task priority ranges;
  the POSIX API does not expose priority attributes yet.
* Message queues use a fixed message size (`CONFIG_POSIX_MQ_MSGSIZE`).
* FreeRTOS uses a static `heap_4` heap; RT-Thread uses its own heap region,
  while the SDK libc heap starts after it.
