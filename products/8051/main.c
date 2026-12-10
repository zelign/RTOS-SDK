/*
 * 8051 product entry point: bare-metal blink or a minimal kernel task.
 * SPDX-License-Identifier: MIT
 */
#include "autoconfig.h"
#include "board.h"

#if defined(CONFIG_FREERTOS)
#include "FreeRTOS.h"
#include "task.h"
static void app_task(void *arg)
{
	(void)arg;
	for (;;) {
		board_led_set(1);
		vTaskDelay(50);
		board_led_set(0);
		vTaskDelay(50);
	}
}
int main(void)
{
	board_init();
	xTaskCreate(app_task, "app", 32, 0, 0, 0);
	vTaskStartScheduler();
	for (;;)
		;
}
#elif defined(CONFIG_UCOSII)
#include "ucos_ii.h"
static OS_STK app_stk[64];
static void app_task(void *arg)
{
	(void)arg;
	for (;;) {
		board_led_set(1);
		OSTimeDly(50);
		board_led_set(0);
		OSTimeDly(50);
	}
}
int main(void)
{
	board_init();
	OSInit();
	OSTaskCreate(app_task, 0, &app_stk[63], 2);
	OSStart();
	for (;;)
		;
}
#elif defined(CONFIG_UCOSIII)
#include <os.h>
static OS_TCB app_tcb;
static CPU_STK app_stk[64];
static void app_task(void *arg)
{
	(void)arg;
	for (;;) {
		board_led_set(1);
		OSTimeDly(50, OS_OPT_TIME_DLY, 0);
		board_led_set(0);
		OSTimeDly(50, OS_OPT_TIME_DLY, 0);
	}
}
int main(void)
{
	OS_ERR err;
	board_init();
	CPU_Init();
	OSInit(&err);
	OSTaskCreate(&app_tcb, "app", app_task, 0, 2, app_stk, 0, 64,
		     0, 0, 0, 0, &err);
	OSStart(&err);
	for (;;)
		;
}
#elif defined(CONFIG_RT_THREAD)
#include <rtthread.h>
void rt_hw_board_init(void);
static void app_thread(void *arg)
{
	(void)arg;
	for (;;) {
		board_led_set(1);
		board_delay_ms(50);
		board_led_set(0);
		board_delay_ms(50);
	}
}
int main(void)
{
	rt_thread_t t;
	board_init();
	rt_hw_board_init();
	rt_system_timer_init();
	rt_system_scheduler_init();
	t = rt_thread_create("app", app_thread, 0, 128, 2, 10);
	if (t)
		rt_thread_startup(t);
	rt_system_scheduler_start();
	for (;;)
		;
}
#else
int main(void)
{
	board_init();
	for (;;) {
		board_led_set(1);
		board_delay_ms(500);
		board_led_set(0);
		board_delay_ms(500);
	}
}
#endif
