/* board.h - SEL protection board v1.0 pin map (STM32L431CCT6)
 *
 *  Signal       Pin   Use
 *  -----------  ----  ------------------------------------------------------------
 *  ISENSE_ADC   PA0   ADC1_IN5   load current: 2.5 V per A (50 mOhm x INA240A2 gain 50)
 *  MCU_TX/RX    PA2/3 USART2     to the CP2102N -> USB virtual COM port, 115200 8N1
 *  ITHR         PA4   DAC1_OUT1  trip threshold voltage (same 2.5 V/A scale)
 *  VOUT_SNS     PA5   ADC1_IN10  output voltage / 2
 *  TRIP         PA6   in, EXTI6  latch output: 1 = latch-up detected (power already cut by hardware)
 *  CLR_N        PA7   out        pulse low to clear the latch
 *  OUT_EN       PB0   out        1 = output allowed ON
 *  INJ          PB1   out        1 = connect the 10 ohm "latch-up" load
 *  LED_ON       PB12  out        green: output ON
 *  LED_TRIP     PB13  out        red: latch-up seen
 *  BTN_INJ      PB14  in         push-button to GND (internal pull-up)
 */
#ifndef BOARD_H
#define BOARD_H
#include "stm32l4xx.h"
#include <stdint.h>
#include <stdbool.h>

#define SYSCLK_HZ  16000000UL
#define MV_PER_A   2500U          /* sense chain gain: 0.050 ohm x 50 */

#define PIN_TRIP      GPIOA, 6
#define PIN_CLR_N     GPIOA, 7
#define PIN_OUT_EN    GPIOB, 0
#define PIN_INJ       GPIOB, 1
#define PIN_LED_ON    GPIOB, 12
#define PIN_LED_TRIP  GPIOB, 13
#define PIN_BTN       GPIOB, 14

void     bsp_init(void);
uint32_t millis(void);
void     delay_ms(uint32_t ms);
void     pin_set(GPIO_TypeDef *port, uint32_t pin, bool on);
bool     pin_get(GPIO_TypeDef *port, uint32_t pin);
void     uart_puts(const char *s);
int      uart_getc(void);
uint16_t adc_read_mv(uint32_t channel);
void     dac_set_mv(uint16_t mv);

extern volatile uint32_t g_trip_time_ms;     /* set by the EXTI interrupt */
extern volatile bool     g_trip_flag;
#endif
