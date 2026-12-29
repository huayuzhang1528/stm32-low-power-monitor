#include "check.h"
#include "reading.h"

#include <string.h>

static const char *temperature(int32_t value)
{
  static char text[READING_TEXT_SIZE];
  Reading_FormatTemperature(text, sizeof text, value);
  return text;
}

static const char *humidity(uint32_t value)
{
  static char text[READING_TEXT_SIZE];
  Reading_FormatHumidity(text, sizeof text, value);
  return text;
}

int main(void)
{
  CHECK(strcmp(temperature(2350), "T 23.50 C") == 0);
  CHECK(strcmp(temperature(5), "T 0.05 C") == 0);
  CHECK(strcmp(temperature(-50), "T -0.50 C") == 0);
  CHECK(strcmp(temperature(-1050), "T -10.50 C") == 0);
  CHECK(strcmp(temperature(13000), "T 130.00 C") == 0); /* sensor maximum */
  CHECK(strcmp(humidity(100), "H 100 %RH") == 0);

  CHECK(!Reading_NeedsRedraw(2350, 2360, 100));
  CHECK(Reading_NeedsRedraw(2350, 2361, 100));
  CHECK(Reading_NeedsRedraw(2350, 2339, 100));
  CHECK(!Reading_NeedsRedraw(2350, 2350, 4999));
  CHECK(Reading_NeedsRedraw(2350, 2350, 5000));
  return 0;
}
