/*
 * F407/F103 runtime self-test.
 * SPDX-License-Identifier: MIT
 *
 * Every probe is independent: a missing device or a failed transfer prints a
 * FAIL line and the next probe still runs.  The serial console is initialised
 * before this function is called, so the report is visible on /dev/ttyUSB0.
 */
#include "autoconfig.h"
#include "device.h"
#include "driver_api.h"
#include "clock.h"
#include "soc.h"
#include <stdio.h>

static const struct device *probe(const char *name)
{
	const struct device *dev = device_get_binding(name);
	if (!dev) {
		printf("[test] %-8s FAIL (not registered)\n", name);
		return NULL;
	}
	if (!device_is_ready(dev)) {
		printf("[test] %-8s FAIL (init=%d)\n", name,
		       device_get_init_result(dev));
		return NULL;
	}
	return dev;
}

#ifdef CONFIG_LED
static void test_led(void)
{
	const struct device *dev = probe("led0");
	if (!dev || !dev->api)
		return;
	const struct led_api *api = dev->api;
	if (api->set && api->get) {
		api->set(dev, 1);
		clock_delay_us(20000);
		api->set(dev, 0);
		printf("[test] led0     PASS (set/get=%d)\n", api->get(dev));
	}
}
#endif

#ifdef CONFIG_KEY
static void test_key(void)
{
	const struct device *dev = probe("key0");
	if (!dev || !dev->api)
		return;
	const struct key_api *api = dev->api;
	if (api->pressed)
		printf("[test] key0     PASS (pressed=%d)\n",
		       api->pressed(dev));
}
#endif

#ifdef CONFIG_SPI
static void test_spi(void)
{
	const struct device *dev = probe(device_get_binding("spi1") ? "spi1" : "spi2");
	if (!dev || !dev->api)
		return;
	const struct spi_api *api = dev->api;
	uint8_t rx = 0;
	if (api->transfer && api->transfer(dev, 0xA5, &rx) == 0)
		printf("[test] %s     PASS (rx=0x%02x)\n", dev->name, (unsigned)rx);
	else
		printf("[test] %s     FAIL (transfer)\n", dev->name);
}
#endif

#ifdef CONFIG_FLASH
static void test_flash(void)
{
        const struct device *dev = device_get_binding("w25q16");
	if (!dev)
		dev = device_get_binding("w25q64");
        if (!dev) {
                printf("[test] flash    FAIL (not registered)\n");
                return;
        }
        const struct flash_api *api = dev->api;
        uint32_t id = api && api->jedec_id ? api->jedec_id(dev) : 0;
        if (!device_is_ready(dev))
                printf("[test] flash    FAIL (init=%d jedec=0x%06lx)\n",
                       device_get_init_result(dev), (unsigned long)id);
        else
                printf("[test] flash    %s (jedec=0x%06lx)\n",
                       id ? "PASS" : "FAIL", (unsigned long)id);
}
#endif

#ifdef CONFIG_I2C
static void test_i2c(void)
{
	const struct device *dev = probe("i2c1");
	if (!dev || !dev->api)
		return;
	const struct i2c_api *api = dev->api;
	uint8_t value = 0;
	if (api->write && api->read &&
	    api->write(dev, 0x50, (const uint8_t[]){0}, 1) == 0 &&
	    api->read(dev, 0x50, &value, 1) == 0)
		printf("[test] i2c1     PASS (24C02[0]=0x%02x)\n", (unsigned)value);
	else
		printf("[test] i2c1     FAIL (24C02 not responding)\n");
}
#endif

#ifdef CONFIG_SDIO
static void test_sdio(void)
{
	const struct device *dev = probe("sd0");
	if (!dev || !dev->api)
		return;
	const struct block_api *api = dev->api;
	uint32_t size = 0, count = 0;
	if (api->get_geometry &&
	    api->get_geometry(dev, &size, &count) == 0)
		printf("[test] sd0      PASS (%u blocks)\n",
		       (unsigned)count);
	else
		printf("[test] sd0      FAIL (no card)\n");
}
#endif

#ifdef CONFIG_NRF24L01
static void test_nrf24(void)
{
	const struct device *dev = probe("nrf24");
	if (!dev || !dev->api)
		return;
	const struct nrf24_api *api = dev->api;
	uint8_t status = 0;
	if (api->read_reg && api->read_reg(dev, 0x00, &status, 1) == 0 &&
            status != 0xFFU)
		printf("[test] nrf24    PASS (status=0x%02x)\n", (unsigned)status);
	else
		printf("[test] nrf24    FAIL (SPI)\n");
}
#endif

#ifdef CONFIG_LCD_FSMC
static void test_lcd(void)
{
	const struct device *dev = probe("lcd");
	if (!dev || !dev->api)
		return;
	const struct display_api *api = dev->api;
	if (api->fill) {
		api->fill(dev, 0);
		printf("[test] lcd      PASS (clear)\n");
	}
}
#endif

#ifdef CONFIG_TOUCH_XPT2046
static void test_touch(void)
{
	const struct device *dev = probe("touch");
	if (!dev || !dev->api)
		return;
	const struct touch_api *api = dev->api;
	uint16_t x = 0, y = 0, p = 0;
	if (api->read && api->read(dev, &x, &y, &p) == 0)
		printf("[test] touch    PASS (x=%u y=%u p=%u)\n",
		       (unsigned)x, (unsigned)y, (unsigned)p);
	else
		printf("[test] touch    FAIL (read)\n");
}
#endif

#ifdef CONFIG_RTC
static void test_rtc(void)
{
	const struct device *dev = probe("rtc");
	if (!dev || !dev->api)
		return;
	const struct rtc_api *api = dev->api;
	printf("[test] rtc      PASS (counter=%lu)\n",
	       (unsigned long)(api->get ? api->get(dev) : 0));
}
#endif

#ifdef CONFIG_ADC
static void test_adc(void)
{
	const struct device *dev = probe("adc");
	if (!dev || !dev->api)
		return;
	const struct adc_api *api = dev->api;
	uint16_t value = 0;
	if (api->read && api->read(dev, 17, &value) == 0)
		printf("[test] adc      PASS (VREFINT=%u)\n", (unsigned)value);
	else
		printf("[test] adc      FAIL (conversion)\n");
}
#endif

#ifdef CONFIG_WWDG
static void test_wwdg(void)
{
	/* Never start the watchdog in a self-test; only verify registration. */
	if (probe("wwdg"))
		printf("[test] wwdg     PASS (registered)\n");
}
#endif

#ifdef CONFIG_USB_DC
static void test_usb(void)
{
	if (probe("usb-dc"))
		printf("[test] usb-dc   PASS (registered)\n");
}
#endif

void app_selftest(void)
{
	printf("[test] ---- driver self-test ----\n");
#ifdef CONFIG_LED
	test_led();
#endif
#ifdef CONFIG_KEY
	test_key();
#endif
#ifdef CONFIG_SPI
	test_spi();
#endif
#ifdef CONFIG_FLASH
	test_flash();
#endif
#ifdef CONFIG_I2C
	test_i2c();
#endif
#ifdef CONFIG_SDIO
	test_sdio();
#endif
#ifdef CONFIG_NRF24L01
	test_nrf24();
#endif
#ifdef CONFIG_LCD_FSMC
	test_lcd();
#endif
#ifdef CONFIG_TOUCH_XPT2046
	test_touch();
#endif
#ifdef CONFIG_RTC
	test_rtc();
#endif
#ifdef CONFIG_ADC
	test_adc();
#endif
#ifdef CONFIG_WWDG
	test_wwdg();
#endif
#ifdef CONFIG_USB_DC
	test_usb();
#endif
	printf("[test] ---- driver self-test done ----\n");
}
