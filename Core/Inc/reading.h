#ifndef READING_H
#define READING_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* A display line holds 11 characters of the 11x18 font. */
#define READING_TEXT_SIZE 12

/* 2350 -> "T 23.50 C". The input is in hundredths of a degree Celsius. */
void Reading_FormatTemperature(char *text, size_t size, int32_t centi_celsius);

/* 45 -> "H 45 %RH" */
void Reading_FormatHumidity(char *text, size_t size, uint32_t percent);

/* True when the temperature moved by more than 0.1 C since the last redraw, or
 * the last redraw is at least 5 s old. */
bool Reading_NeedsRedraw(int32_t shown, int32_t now, uint32_t ms_since_redraw);

#endif
