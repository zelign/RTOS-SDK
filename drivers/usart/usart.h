#ifndef __USART_H__
#define __USART_H__
#include "device.h"
#include "driver_api.h"
#include "driver_config.h"
extern const struct uart_api uart_api;
int uart_device_init(const struct device *dev);
#endif
