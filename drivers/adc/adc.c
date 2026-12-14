/*
 * Portable ADC driver backed by the selected SoC.
 * SPDX-License-Identifier: MIT
 *
 * Channels 16 (temperature) and 17 (VREFINT) are useful for a self-test
 * because they need no board wiring.  External channels 0..15 are supported
 * as well when the board routes them.
 */
#include "adc.h"
#include "soc.h"

#define ADC_TIMEOUT 100000U
#define ADC_SAMPLE_7 7U

static void adc_delay(void)
{
	for (volatile uint32_t i = 0; i < 1000U; i++)
		;
}

static int adc_clock_enable(const struct adc_config *cfg)
{
	if (!cfg || !cfg->base)
		return -1;
#if defined(STM32F103xE) || defined(STM32F407xx)
	RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
	(void)RCC->APB2ENR;
	return 0;
#else
	return -1;
#endif
}

static void adc_sample_time(ADC_TypeDef *adc, uint8_t channel)
{
	if (channel >= 10U) {
		uint32_t shift = (channel - 10U) * 3U;
		adc->SMPR1 = (adc->SMPR1 & ~(7U << shift)) |
			     (ADC_SAMPLE_7 << shift);
	} else {
		uint32_t shift = channel * 3U;
		adc->SMPR2 = (adc->SMPR2 & ~(7U << shift)) |
			     (ADC_SAMPLE_7 << shift);
	}
}

#if defined(STM32F103xE)
static int adc_calibrate(ADC_TypeDef *adc)
{
	uint32_t timeout;

	adc->CR2 |= ADC_CR2_RSTCAL;
	for (timeout = ADC_TIMEOUT; timeout; timeout--)
		if (!(adc->CR2 & ADC_CR2_RSTCAL))
			break;
	if (!timeout)
		return -1;
	adc->CR2 |= ADC_CR2_CAL;
	for (timeout = ADC_TIMEOUT; timeout; timeout--)
		if (!(adc->CR2 & ADC_CR2_CAL))
			break;
	return timeout ? 0 : -1;
}
#endif

int adc_device_init(const struct device *dev)
{
	const struct adc_config *cfg;
	ADC_TypeDef *adc;

	if (!dev || !dev->config)
		return -1;
	cfg = (const struct adc_config *)dev->config;
	if (adc_clock_enable(cfg) != 0)
		return -1;
	adc = (ADC_TypeDef *)cfg->base;
#if defined(STM32F407xx)
	/* PCLK2 / 4 keeps the ADC clock within its 36 MHz limit. */
	ADC->CCR = (ADC->CCR & ~ADC_CCR_ADCPRE) | ADC_CCR_ADCPRE_0 |
		   ADC_CCR_TSVREFE;
	adc->CR1 = 0;
	adc->CR2 = ADC_CR2_ADON;
	adc_delay();
	return 0;
#elif defined(STM32F103xE)
	RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_ADCPRE) | RCC_CFGR_ADCPRE_DIV6;
	adc->CR1 = 0;
	adc->CR2 = ADC_CR2_ADON | ADC_CR2_TSVREFE;
	adc_delay();
	if (adc_calibrate(adc) != 0)
		return -1;
	return 0;
#else
	return -1;
#endif
}

static int adc_read(const struct device *dev, uint8_t channel, uint16_t *value)
{
	const struct adc_config *cfg;
	ADC_TypeDef *adc;
	uint32_t timeout;

	if (!dev || !dev->config || !value || channel > 18U)
		return -1;
	cfg = (const struct adc_config *)dev->config;
	adc = (ADC_TypeDef *)cfg->base;
	if (!adc)
		return -1;
#if defined(STM32F407xx)
	if (channel == 18U) {
		ADC->CCR |= ADC_CCR_VBATE;
		adc_delay();
	} else {
		ADC->CCR &= ~ADC_CCR_VBATE;
	}
#else
	if (channel > 17U)
		return -1;
#endif
	adc_sample_time(adc, channel);
	adc->SQR1 = 0;
	adc->SQR2 = 0;
	adc->SQR3 = channel;
	(void)adc->DR;
#if defined(STM32F103xE)
	adc->CR2 |= (7U << ADC_CR2_EXTSEL_Pos) | ADC_CR2_EXTTRIG;
#endif
	adc->CR2 |= ADC_CR2_SWSTART;
	for (timeout = ADC_TIMEOUT; timeout; timeout--)
		if (adc->SR & ADC_SR_EOC)
			break;
#if defined(STM32F407xx)
	if (channel == 18U)
		ADC->CCR &= ~ADC_CCR_VBATE;
#endif
	if (!timeout)
		return -1;
	*value = (uint16_t)(adc->DR & 0xFFFFU);
	return 0;
}

const struct adc_api adc_api = {
	.init = adc_device_init,
	.read = adc_read,
};
