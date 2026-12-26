/* Replacement of the STM32 headers for the tests on the PC */
#ifndef FAKE_STM32F4XX_H
#define FAKE_STM32F4XX_H
#include <stdint.h>
#include <stdbool.h>

typedef struct {
	uint32_t MODER;
	union { uint32_t IDR; uint32_t ODR; };			// outputs read back what has been written
} GPIO_TypeDef;
extern GPIO_TypeDef simPort[5];
#define GPIOA (&simPort[0])
#define GPIOB (&simPort[1])
#define GPIOC (&simPort[2])
#define GPIOD (&simPort[3])
#define GPIOE (&simPort[4])
#define GPIO_Pin_10 0x0400
#define GPIO_MODER_MODER8     0x00030000u
#define GPIO_MODER_MODER8_0   0x00010000u
#define GPIO_MODER_MODER10    0x00300000u
#define GPIO_MODER_MODER10_0  0x00100000u
#define GPIO_MODER_MODER11    0x00C00000u
#define GPIO_MODER_MODER11_0  0x00400000u
#define GPIO_MODER_MODER12    0x03000000u
#define GPIO_MODER_MODER12_0  0x01000000u
#define GPIO_MODER_MODER13    0x0C000000u
#define GPIO_MODER_MODER13_0  0x04000000u
#define GPIO_MODER_MODER14    0x30000000u
#define GPIO_MODER_MODER14_0  0x10000000u
#define GPIO_MODER_MODER15    0xC0000000u
#define GPIO_MODER_MODER15_0  0x40000000u
static inline void GPIO_ResetBits(GPIO_TypeDef* p, uint16_t b){ p->ODR &= ~b; }
static inline void GPIO_WriteBit(GPIO_TypeDef* p, uint16_t b, int v){ if (v) p->ODR |= b; else p->ODR &= ~b; }

typedef struct { uint32_t KR, PR, RLR, SR; } IWDG_TypeDef;
typedef struct { uint32_t APB1FZ; } DBGMCU_TypeDef;
extern IWDG_TypeDef simIwdg;
extern DBGMCU_TypeDef simDbg;
#define IWDG (&simIwdg)
#define DBGMCU (&simDbg)
#define DBGMCU_APB1_FZ_DBG_IWDG_STOP 0x1000

static inline uint32_t __get_PRIMASK(void){ return 0; }
static inline void __set_PRIMASK(uint32_t v){ (void)v; }
static inline void __disable_irq(void){}
static inline void __NOP(void){}

#define ENABLE 1
#define DISABLE 0
#define RESET 0
enum { TIM2_IRQn, TIM_IT_Update, RCC_APB1Periph_TIM2, TIM_CKD_DIV1, TIM_CounterMode_Up };
#define TIM2 0
typedef struct { int NVIC_IRQChannel, NVIC_IRQChannelPreemptionPriority, NVIC_IRQChannelSubPriority, NVIC_IRQChannelCmd; } NVIC_InitTypeDef;
typedef struct { int TIM_Period, TIM_Prescaler, TIM_ClockDivision, TIM_CounterMode, TIM_RepetitionCounter; } TIM_TimeBaseInitTypeDef;
static inline int TIM_GetITStatus(int t, int i){ (void)t; (void)i; return 1; }
#define TIM_ClearITPendingBit(t,i) ((void)0)
#define TIM_TimeBaseInit(t,s) ((void)(s))
#define TIM_ITConfig(t,i,e) ((void)0)
#define TIM_Cmd(t,e) ((void)0)
#define NVIC_Init(s) ((void)(s))
#define RCC_APB1PeriphClockCmd(p,e) ((void)0)
static inline void SystemInit(void){}
#endif
