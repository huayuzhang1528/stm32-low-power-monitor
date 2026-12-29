#include "app.h"

#include "fonts.h"
#include "main.h"
#include "reading.h"
#include "sht3x.h"
#include "ssd1306.h"

#define POLL_PERIOD_MS 100U
#define SHOW_READING_MS 1000U
#define SHOW_STARTUP_MS 1000U

#define USES_STOP_MODE (POWER_MODE >= POWER_MODE_STOP)

/* Defined in main.c, next to the code CubeMX generates. */
extern I2C_HandleTypeDef hi2c1;
extern RTC_HandleTypeDef hrtc;
void SystemClock_Config(void);
void I2C1_Restart(void);

/* Set by the RTC interrupt every 5 s. */
static volatile bool rtc_fired = false;

static void show_message(char *line1, char *line2)
{
  SSD1306_Fill(SSD1306_COLOR_BLACK);
  SSD1306_GotoXY(0, 0);
  SSD1306_Puts(line1, &Font_11x18, SSD1306_COLOR_WHITE);
  SSD1306_GotoXY(0, 30);
  SSD1306_Puts(line2, &Font_11x18, SSD1306_COLOR_WHITE);
  SSD1306_UpdateScreen();
}

static bool read_sensor(int32_t *temperature, uint32_t *humidity)
{
  return sht3x_one_shot_measurement_clock_stretching(
      &hi2c1, SHT3X_ADDRESS_DEFAULT, SHT3X_CLOCK_STRETCH_HIGH, temperature, humidity);
}

static void show_reading(int32_t temperature, uint32_t humidity)
{
  char line1[READING_TEXT_SIZE];
  char line2[READING_TEXT_SIZE];

  Reading_FormatTemperature(line1, sizeof line1, temperature);
  Reading_FormatHumidity(line2, sizeof line2, humidity);
  show_message(line1, line2);
}

#if !USES_STOP_MODE

/* ACTIVE burns the time in a loop. SLEEP stops the CPU clock until the next
 * interrupt, which is the 1 ms SysTick at the latest. */
static void wait_ms(uint32_t ms)
{
#if POWER_MODE == POWER_MODE_SLEEP
  uint32_t start = HAL_GetTick();
  while (HAL_GetTick() - start < ms)
  {
    HAL_PWR_EnterSLEEPMode(PWR_MAINREGULATOR_ON, PWR_SLEEPENTRY_WFI);
  }
#else
  HAL_Delay(ms);
#endif
}

static void run_polling(void)
{
  int32_t shown = 0;
  uint32_t drawn_at = 0;
  bool have_reading = false;

  while (1)
  {
    int32_t temperature = 0;
    uint32_t humidity = 0;
    uint32_t now = HAL_GetTick();

    if (!read_sensor(&temperature, &humidity))
    {
      show_message("Read failed", "");
      have_reading = false;
    }
    else if (!have_reading || Reading_NeedsRedraw(shown, temperature, now - drawn_at))
    {
      show_reading(temperature, humidity);
      shown = temperature;
      drawn_at = now;
      have_reading = true;
    }
    wait_ms(POLL_PERIOD_MS);
  }
}

#else

#if POWER_MODE == POWER_MODE_STOP_SLOW_CLOCK
/* Divides the 96 MHz system clock by 4 for the CPU and the buses. The core
 * voltage does not change: every mode already runs at voltage scale 3. */
static void slow_bus_clock(void)
{
  RCC_ClkInitTypeDef clocks = {0};

  clocks.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                     RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  clocks.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  clocks.AHBCLKDivider = RCC_SYSCLK_DIV4;
  clocks.APB1CLKDivider = RCC_HCLK_DIV2;
  clocks.APB2CLKDivider = RCC_HCLK_DIV1;
  if (HAL_RCC_ClockConfig(&clocks, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}
#endif

static void prepare_for_stop(void)
{
#if POWER_MODE == POWER_MODE_STOP_DISPLAY_OFF
  /* Order matters: the display is switched off over I2C. */
  SSD1306_OFF();
  HAL_I2C_DeInit(&hi2c1);
#else
  show_message("STOP MODE", "");
#if POWER_MODE == POWER_MODE_STOP_SLOW_CLOCK
  slow_bus_clock();
#endif
#endif
}

static void stop_until_rtc(void)
{
  rtc_fired = false;
  __HAL_PWR_CLEAR_FLAG(PWR_FLAG_WU);
  HAL_SuspendTick();

  while (!rtc_fired)
  {
    /* With interrupts masked, a pending one still ends WFI. This closes the gap
     * in which the RTC could fire after the check but before WFI. */
    __disable_irq();
    if (!rtc_fired)
    {
      HAL_PWR_EnterSTOPMode(PWR_MAINREGULATOR_ON, PWR_STOPENTRY_WFI);
    }
    __enable_irq();
  }
}

/* The chip leaves STOP on its 16 MHz internal oscillator. The PLL has to be back
 * before I2C is used, because the I2C timing is computed for the full clock. */
static void restore_after_stop(void)
{
  HAL_ResumeTick();
  SystemClock_Config();
  I2C1_Restart();
#if POWER_MODE == POWER_MODE_STOP_DISPLAY_OFF
  SSD1306_ON();
#endif
}

static void run_with_stop(void)
{
  while (1)
  {
    int32_t temperature = 0;
    uint32_t humidity = 0;

    HAL_GPIO_TogglePin(LD1_GPIO_Port, LD1_Pin);
    if (read_sensor(&temperature, &humidity))
    {
      show_reading(temperature, humidity);
    }
    else
    {
      show_message("Read failed", "");
    }
    HAL_Delay(SHOW_READING_MS);

    prepare_for_stop();
    stop_until_rtc();
    restore_after_stop();
  }
}

#endif

void App_Run(void)
{
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_SET);
  SSD1306_Init();
  show_message(sht3x_sensor_present(&hi2c1, SHT3X_ADDRESS_DEFAULT) ? "SHT31 found"
                                                                   : "SHT31 error", "");
  HAL_Delay(SHOW_STARTUP_MS);

#if USES_STOP_MODE
  run_with_stop();
#else
  run_polling();
#endif
}

void HAL_RTCEx_WakeUpTimerEventCallback(RTC_HandleTypeDef *rtc)
{
  (void)rtc;
  rtc_fired = true;
}

void RTC_WKUP_IRQHandler(void)
{
  HAL_RTCEx_WakeUpTimerIRQHandler(&hrtc);
}
