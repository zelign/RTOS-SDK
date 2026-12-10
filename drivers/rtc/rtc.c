/*
 * Portable RTC driver backed by the selected SoC.
 * SPDX-License-Identifier: MIT
 */
#include "rtc.h"
#include "soc.h"

int rtc_device_init(const struct device *dev)
{
	const struct rtc_config *cfg = dev->config;
	return soc_rtc_init(cfg->base);
}
static uint32_t rtc_get(const struct device *dev)
{
	const struct rtc_config *cfg = dev->config;
	return soc_rtc_get(cfg->base);
}
static void rtc_set(const struct device *dev, uint32_t v)
{
	const struct rtc_config *cfg = dev->config;
	soc_rtc_set(cfg->base, v);
}
const struct rtc_api rtc_api = {
	.init = rtc_device_init,
	.get = rtc_get,
	.set = rtc_set,
};
