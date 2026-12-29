/* The few HAL names the application and the two drivers use, for tests on a
 * computer. test_app.c implements the functions. */
#ifndef FAKE_HAL_H
#define FAKE_HAL_H

#include <stdint.h>

typedef enum { HAL_OK, HAL_ERROR } HAL_StatusTypeDef;
typedef enum { GPIO_PIN_RESET, GPIO_PIN_SET } GPIO_PinState;
typedef struct { int unused; } I2C_HandleTypeDef;
typedef struct { int unused; } RTC_HandleTypeDef;
typedef struct
{
  uint32_t ClockType, SYSCLKSource, AHBCLKDivider, APB1CLKDivider, APB2CLKDivider;
} RCC_ClkInitTypeDef;

#define GPIOB 0
#define GPIO_PIN_0 0x0001
#define GPIO_PIN_7 0x0080

#define RCC_CLOCKTYPE_SYSCLK 1
#define RCC_CLOCKTYPE_HCLK 2
#define RCC_CLOCKTYPE_PCLK1 4
#define RCC_CLOCKTYPE_PCLK2 8
#define RCC_SYSCLKSOURCE_PLLCLK 2
#define RCC_SYSCLK_DIV4 4
#define RCC_HCLK_DIV1 1
#define RCC_HCLK_DIV2 2
#define FLASH_LATENCY_0 0
#define PWR_FLAG_WU 1
#define PWR_MAINREGULATOR_ON 0
#define PWR_SLEEPENTRY_WFI 1
#define PWR_STOPENTRY_WFI 1
#define __HAL_PWR_CLEAR_FLAG(flag) ((void)(flag))

void __disable_irq(void);
void __enable_irq(void);
uint32_t HAL_GetTick(void);
void HAL_Delay(uint32_t ms);
void HAL_SuspendTick(void);
void HAL_ResumeTick(void);
void HAL_GPIO_WritePin(int port, uint16_t pin, GPIO_PinState state);
void HAL_GPIO_TogglePin(int port, uint16_t pin);
void HAL_PWR_EnterSLEEPMode(uint32_t regulator, uint8_t entry);
void HAL_PWR_EnterSTOPMode(uint32_t regulator, uint8_t entry);
void HAL_RTCEx_WakeUpTimerIRQHandler(RTC_HandleTypeDef *rtc);
void HAL_RTCEx_WakeUpTimerEventCallback(RTC_HandleTypeDef *rtc);
HAL_StatusTypeDef HAL_RCC_ClockConfig(RCC_ClkInitTypeDef *clocks, uint32_t latency);
HAL_StatusTypeDef HAL_I2C_DeInit(I2C_HandleTypeDef *bus);
HAL_StatusTypeDef HAL_I2C_IsDeviceReady(I2C_HandleTypeDef *bus, uint16_t address,
                                        uint32_t trials, uint32_t timeout);
HAL_StatusTypeDef HAL_I2C_Master_Transmit(I2C_HandleTypeDef *bus, uint16_t address,
                                          uint8_t *data, uint16_t size, uint32_t timeout);
HAL_StatusTypeDef HAL_I2C_Master_Receive(I2C_HandleTypeDef *bus, uint16_t address,
                                         uint8_t *data, uint16_t size, uint32_t timeout);

#endif
