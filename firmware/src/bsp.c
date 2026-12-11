/* bsp.c - register-level drivers (CMSIS only): clock, GPIO, SysTick, USART2, ADC1, DAC1, EXTI6 */
#include "board.h"

static volatile uint32_t s_ms;
volatile uint32_t g_trip_time_ms;
volatile bool     g_trip_flag;

void SysTick_Handler(void) { s_ms++; }
uint32_t millis(void) { return s_ms; }
void delay_ms(uint32_t ms) { uint32_t t = s_ms; while (s_ms - t < ms) { } }

/* The hardware has already switched the output off when this runs: we only time-stamp the event. */
void EXTI9_5_IRQHandler(void)
{
    if (EXTI->PR1 & EXTI_PR1_PIF6) {
        EXTI->PR1 = EXTI_PR1_PIF6;
        g_trip_time_ms = s_ms;
        g_trip_flag = true;
    }
}

static void gpio_mode(GPIO_TypeDef *p, uint32_t pin, uint32_t mode, uint32_t af)
{
    p->MODER = (p->MODER & ~(3U << (pin * 2))) | (mode << (pin * 2));
    if (mode == 2U) {
        volatile uint32_t *afr = &p->AFR[pin >> 3];
        *afr = (*afr & ~(0xFU << ((pin & 7U) * 4))) | (af << ((pin & 7U) * 4));
    }
}
void pin_set(GPIO_TypeDef *p, uint32_t pin, bool on) { p->BSRR = on ? (1U << pin) : (1U << (pin + 16U)); }
bool pin_get(GPIO_TypeDef *p, uint32_t pin)          { return (p->IDR >> pin) & 1U; }

void bsp_init(void)
{
    RCC->CR |= RCC_CR_HSION;
    while (!(RCC->CR & RCC_CR_HSIRDY)) { }
    FLASH->ACR = FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN | FLASH_ACR_LATENCY_0WS;
    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_HSI;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI) { }
    SystemCoreClock = SYSCLK_HZ;
    SysTick_Config(SYSCLK_HZ / 1000U);

    RCC->AHB2ENR  |= RCC_AHB2ENR_GPIOAEN | RCC_AHB2ENR_GPIOBEN | RCC_AHB2ENR_ADCEN;
    RCC->APB1ENR1 |= RCC_APB1ENR1_USART2EN | RCC_APB1ENR1_DAC1EN;
    RCC->APB2ENR  |= RCC_APB2ENR_SYSCFGEN;
    RCC->CCIPR = (RCC->CCIPR & ~RCC_CCIPR_USART2SEL) | RCC_CCIPR_USART2SEL_1;

    /* outputs: everything OFF, latch clear line idle high */
    pin_set(PIN_OUT_EN, false); pin_set(PIN_INJ, false); pin_set(PIN_CLR_N, true);
    pin_set(PIN_LED_ON, false); pin_set(PIN_LED_TRIP, false);
    gpio_mode(PIN_OUT_EN, 1, 0); gpio_mode(PIN_INJ, 1, 0); gpio_mode(PIN_CLR_N, 1, 0);
    gpio_mode(PIN_LED_ON, 1, 0); gpio_mode(PIN_LED_TRIP, 1, 0);
    gpio_mode(PIN_TRIP, 0, 0);
    gpio_mode(PIN_BTN, 0, 0);
    GPIOB->PUPDR = (GPIOB->PUPDR & ~(3U << 28)) | (1U << 28);            /* PB14 pull-up */

    /* EXTI6 <- PA6, rising edge (latch set) */
    SYSCFG->EXTICR[1] = (SYSCFG->EXTICR[1] & ~SYSCFG_EXTICR2_EXTI6) | SYSCFG_EXTICR2_EXTI6_PA;
    EXTI->RTSR1 |= EXTI_RTSR1_RT6;
    EXTI->IMR1  |= EXTI_IMR1_IM6;
    NVIC_EnableIRQ(EXTI9_5_IRQn);

    /* USART2 115200 8N1 */
    gpio_mode(GPIOA, 2, 2, 7); gpio_mode(GPIOA, 3, 2, 7);
    USART2->BRR = (SYSCLK_HZ + 115200U / 2U) / 115200U;
    USART2->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;

    /* DAC1 channel 1 on PA4, output buffer on */
    gpio_mode(GPIOA, 4, 3, 0);
    DAC1->CR |= DAC_CR_EN1;

    /* ADC1: PA0 (IN5), PA5 (IN10) */
    gpio_mode(GPIOA, 0, 3, 0); gpio_mode(GPIOA, 5, 3, 0);
    ADC1_COMMON->CCR = (ADC1_COMMON->CCR & ~ADC_CCR_CKMODE) | ADC_CCR_CKMODE_0;
    ADC1->CR &= ~ADC_CR_DEEPPWD;
    ADC1->CR |= ADC_CR_ADVREGEN;
    for (volatile uint32_t i = 0; i < 2000U; i++) { }
    ADC1->CR |= ADC_CR_ADCAL;
    while (ADC1->CR & ADC_CR_ADCAL) { }
    ADC1->SMPR1 = (4U << ADC_SMPR1_SMP5_Pos);                            /* 47.5 cycles: low-impedance source */
    ADC1->SMPR2 = (7U << ADC_SMPR2_SMP10_Pos);                           /* 640.5 cycles: 10k divider */
    ADC1->ISR = ADC_ISR_ADRDY;
    ADC1->CR |= ADC_CR_ADEN;
    while (!(ADC1->ISR & ADC_ISR_ADRDY)) { }
}

void uart_puts(const char *s)
{
    while (*s) { while (!(USART2->ISR & USART_ISR_TXE)) { } USART2->TDR = (uint8_t)*s++; }
}
int uart_getc(void)
{
    if (USART2->ISR & USART_ISR_ORE) USART2->ICR = USART_ICR_ORECF;
    return (USART2->ISR & USART_ISR_RXNE) ? (int)(USART2->RDR & 0xFFU) : -1;
}

uint16_t adc_read_mv(uint32_t channel)
{
    ADC1->SQR1 = channel << ADC_SQR1_SQ1_Pos;
    ADC1->CR |= ADC_CR_ADSTART;
    while (!(ADC1->ISR & ADC_ISR_EOC)) { }
    return (uint16_t)((ADC1->DR * 3300U) / 4095U);
}

void dac_set_mv(uint16_t mv)
{
    if (mv > 3200U) mv = 3200U;
    DAC1->DHR12R1 = (uint32_t)mv * 4095U / 3300U;
}
