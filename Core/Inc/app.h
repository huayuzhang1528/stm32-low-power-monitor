#ifndef APP_H
#define APP_H

/* What the board does between two readings. Pick one here, or on the command
 * line with `make POWER_MODE=...`. */
#define POWER_MODE_ACTIVE           0 /* CPU busy-waits */
#define POWER_MODE_SLEEP            1 /* CPU stopped, clocks running */
#define POWER_MODE_STOP             2 /* clocks stopped, RTC wakes the board */
#define POWER_MODE_STOP_SLOW_CLOCK  3 /* STOP, entered from a 24 MHz bus clock */
#define POWER_MODE_STOP_DISPLAY_OFF 4 /* STOP, with the display and I2C off */

#ifndef POWER_MODE
#define POWER_MODE POWER_MODE_STOP_DISPLAY_OFF
#endif

/* Runs the monitor. Called once from main() after the peripherals are set up;
 * never returns. */
void App_Run(void);

#endif
