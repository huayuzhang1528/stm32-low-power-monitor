/* Runs the real app.c and both drivers against a fake board, and checks the
 * order of what they do around a power-down. Compiled once per power mode. */
#include "app.h"
#include "check.h"
#include "main.h"

#include <setjmp.h>
#include <stdbool.h>
#include <string.h>

#define DISPLAY 0x78
#define SENSOR 0x8A /* 0x45, shifted left for the read/write bit */
#define CYCLES 5
#define RTC_PERIOD_MS 5120U
#define IS_STOP (POWER_MODE >= POWER_MODE_STOP)

I2C_HandleTypeDef hi2c1;
RTC_HandleTypeDef hrtc;
void RTC_WKUP_IRQHandler(void);

static jmp_buf finished;
static uint32_t now_ms, next_rtc_ms = RTC_PERIOD_MS;
static int stops, sleeps, readings, screen_updates, delays;
static bool i2c_on = true, pll_on = true, tick_on = true, irq_masked, display_on;
static bool slow_clock, reads_fail;
static uint8_t last_command[2];
static int stray_wakeups; /* wake-ups that do not come from the RTC */

static void use_bus(void)
{
  CHECK(i2c_on);
  CHECK(pll_on);
  CHECK(!slow_clock);
}

static void advance(uint32_t ms)
{
  now_ms += ms;
  if (now_ms >= next_rtc_ms)
  {
    next_rtc_ms += RTC_PERIOD_MS;
    RTC_WKUP_IRQHandler();
  }
}

void HAL_RTCEx_WakeUpTimerIRQHandler(RTC_HandleTypeDef *rtc)
{
  HAL_RTCEx_WakeUpTimerEventCallback(rtc);
}

void __disable_irq(void) { irq_masked = true; }

static bool rtc_pending;
void __enable_irq(void)
{
  irq_masked = false;
  if (rtc_pending)
  {
    rtc_pending = false;
    RTC_WKUP_IRQHandler();
  }
}

uint32_t HAL_GetTick(void) { return now_ms; }

void HAL_Delay(uint32_t ms)
{
  CHECK(tick_on); /* would never return */
  advance(ms);
  if (!IS_STOP && ++delays > 200) longjmp(finished, 1);
}

void HAL_SuspendTick(void) { tick_on = false; }
void HAL_ResumeTick(void) { tick_on = true; }
void HAL_GPIO_WritePin(int port, uint16_t pin, GPIO_PinState s) { (void)port; (void)pin; (void)s; }
void HAL_GPIO_TogglePin(int port, uint16_t pin) { (void)port; (void)pin; }

void HAL_PWR_EnterSLEEPMode(uint32_t regulator, uint8_t entry)
{
  (void)regulator; (void)entry;
  CHECK(tick_on); /* SysTick is what ends the sleep */
  advance(1);
  if (++sleeps > 20000) longjmp(finished, 1);
}

void HAL_PWR_EnterSTOPMode(uint32_t regulator, uint8_t entry)
{
  (void)regulator; (void)entry;
  CHECK(!tick_on);
  CHECK(irq_masked);
  CHECK(display_on == (POWER_MODE != POWER_MODE_STOP_DISPLAY_OFF));
  CHECK(i2c_on == (POWER_MODE != POWER_MODE_STOP_DISPLAY_OFF));
  CHECK(slow_clock == (POWER_MODE == POWER_MODE_STOP_SLOW_CLOCK));
  pll_on = false;
  if (stray_wakeups > 0)
  {
    stray_wakeups--;
    return;
  }
  CHECK(readings == stops + 1); /* exactly one reading per wake-up */
  if (++stops == CYCLES) longjmp(finished, 1);
  now_ms = next_rtc_ms;
  next_rtc_ms += RTC_PERIOD_MS;
  rtc_pending = true;
}

void Error_Handler(void) { CHECK(!"Error_Handler called"); }

void SystemClock_Config(void)
{
  CHECK(tick_on); /* its timeouts count ticks */
  pll_on = true;
  slow_clock = false;
}

HAL_StatusTypeDef HAL_RCC_ClockConfig(RCC_ClkInitTypeDef *clocks, uint32_t latency)
{
  (void)latency;
  slow_clock = clocks->AHBCLKDivider == RCC_SYSCLK_DIV4;
  return HAL_OK;
}

void I2C1_Restart(void)
{
  CHECK(pll_on);
  i2c_on = true;
}

HAL_StatusTypeDef HAL_I2C_DeInit(I2C_HandleTypeDef *bus)
{
  (void)bus;
  i2c_on = false;
  return HAL_OK;
}

HAL_StatusTypeDef HAL_I2C_IsDeviceReady(I2C_HandleTypeDef *bus, uint16_t address,
                                        uint32_t trials, uint32_t timeout)
{
  (void)bus; (void)trials; (void)timeout;
  use_bus();
  return address == DISPLAY ? HAL_OK : HAL_ERROR;
}

HAL_StatusTypeDef HAL_I2C_Master_Transmit(I2C_HandleTypeDef *bus, uint16_t address,
                                          uint8_t *data, uint16_t size, uint32_t timeout)
{
  (void)bus; (void)timeout;
  use_bus();
  if (address == DISPLAY)
  {
    if (size == 2 && data[0] == 0x00 && data[1] == 0xAF) display_on = true;
    if (size == 2 && data[0] == 0x00 && data[1] == 0xAE) display_on = false;
    if (size > 2)
    {
      CHECK(display_on);
      screen_updates++; /* one of the 8 pages of a full redraw */
    }
    return HAL_OK;
  }
  CHECK(address == SENSOR);
  CHECK(size == 2);
  memcpy(last_command, data, 2);
  return HAL_OK;
}

HAL_StatusTypeDef HAL_I2C_Master_Receive(I2C_HandleTypeDef *bus, uint16_t address,
                                         uint8_t *data, uint16_t size, uint32_t timeout)
{
  /* 0xBEEF with its checksum 0x92 is the example in the SHT3x datasheet. */
  static const uint8_t measurement[6] = {0xBE, 0xEF, 0x92, 0xBE, 0xEF, 0x92};
  static const uint8_t status[2] = {0x80, 0x10};

  (void)bus; (void)timeout;
  use_bus();
  CHECK(address == (SENSOR | 1));
  if (last_command[0] == 0xF3 && last_command[1] == 0x2D)
  {
    CHECK(size == 2);
    memcpy(data, status, 2);
    return HAL_OK;
  }
  CHECK(last_command[0] == 0x2C && last_command[1] == 0x06);
  CHECK(size == 6);
  readings++;
  memcpy(data, measurement, 6);
  if (reads_fail) data[2] ^= 1;
  return HAL_OK;
}

int main(int argc, char **argv)
{
  (void)argv;
  reads_fail = argc > 1;
  stray_wakeups = 2;
  if (setjmp(finished) == 0) App_Run();

  CHECK(readings > 1);
#if POWER_MODE == POWER_MODE_ACTIVE
  CHECK(sleeps == 0 && stops == 0);
#elif POWER_MODE == POWER_MODE_SLEEP
  CHECK(sleeps > 0 && stops == 0);
  CHECK(readings >= 200 && readings <= 202); /* one per 100 ms for 20 s */
#else
  CHECK(sleeps == 0 && stops == CYCLES && stray_wakeups == 0);
#endif
  if (!IS_STOP && !reads_fail)
  {
    /* Steady temperature: drawn at power-up, then every 5 s, not every 100 ms. */
    CHECK(screen_updates / 8 <= 8);
  }
  return 0;
}
