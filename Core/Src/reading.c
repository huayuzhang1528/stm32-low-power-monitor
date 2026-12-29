#include "reading.h"

#include <stdio.h>

#define REDRAW_THRESHOLD 10    /* hundredths of a degree */
#define REDRAW_PERIOD_MS 5000U

void Reading_FormatTemperature(char *text, size_t size, int32_t centi_celsius)
{
  /* The sign is printed on its own: -50 / 100 is 0, which would lose it. */
  const char *sign = centi_celsius < 0 ? "-" : "";
  long magnitude = centi_celsius < 0 ? -(long)centi_celsius : (long)centi_celsius;

  snprintf(text, size, "T %s%ld.%02ld C", sign, magnitude / 100, magnitude % 100);
}

void Reading_FormatHumidity(char *text, size_t size, uint32_t percent)
{
  snprintf(text, size, "H %lu %%RH", (unsigned long)percent);
}

bool Reading_NeedsRedraw(int32_t shown, int32_t now, uint32_t ms_since_redraw)
{
  int32_t change = now - shown;

  return change > REDRAW_THRESHOLD || change < -REDRAW_THRESHOLD ||
         ms_since_redraw >= REDRAW_PERIOD_MS;
}
