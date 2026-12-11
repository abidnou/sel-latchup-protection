/* Minimal C startup + vector table for STM32L431 (no HAL). Only the interrupts used by this firmware are named. */
#include <stdint.h>
#include "stm32l4xx.h"

extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss, _estack;
extern int main(void);
uint32_t SystemCoreClock = 4000000UL;   /* MSI 4 MHz after reset, updated in bsp_init() */

void SystemInit(void) { SCB->CPACR |= (0xFU << 20); }   /* enable the FPU */

void Reset_Handler(void)
{
    uint32_t *s = &_sidata, *d = &_sdata;
    while (d < &_edata) *d++ = *s++;
    for (d = &_sbss; d < &_ebss; ) *d++ = 0;
    SystemInit();
    main();
    for (;;) { }
}

void Default_Handler(void) { for (;;) { } }
#define W __attribute__((weak, alias("Default_Handler")))
void NMI_Handler(void) W;        void HardFault_Handler(void) W;  void MemManage_Handler(void) W;
void BusFault_Handler(void) W;   void UsageFault_Handler(void) W; void SVC_Handler(void) W;
void DebugMon_Handler(void) W;   void PendSV_Handler(void) W;     void SysTick_Handler(void) W;
void EXTI9_5_IRQHandler(void) W;

#define D Default_Handler
__attribute__((section(".isr_vector"), used))
void (*const g_vectors[16 + 24])(void) = {
    (void (*)(void))&_estack, Reset_Handler, NMI_Handler, HardFault_Handler, MemManage_Handler,
    BusFault_Handler, UsageFault_Handler, 0, 0, 0, 0, SVC_Handler, DebugMon_Handler, 0,
    PendSV_Handler, SysTick_Handler,
    /* IRQ 0..23 (IRQ 23 = EXTI9_5) */
    D, D, D, D, D, D, D, D, D, D, D, D, D, D, D, D, D, D, D, D, D, D, D, EXTI9_5_IRQHandler,
};
