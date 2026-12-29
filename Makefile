# Command-line build. The project also opens in STM32CubeIDE.
#
#   make POWER_MODE=STOP      ACTIVE, SLEEP, STOP, STOP_SLOW_CLOCK or STOP_DISPLAY_OFF
#   make all-modes            build every mode
#   make test                 run the tests on the computer, no board needed

POWER_MODE ?= STOP_DISPLAY_OFF
PREFIX     ?= arm-none-eabi-
CC         := $(PREFIX)gcc
HOST_CC    ?= gcc
MODES      := ACTIVE SLEEP STOP STOP_SLOW_CLOCK STOP_DISPLAY_OFF

BUILD := build/$(POWER_MODE)
ELF   := $(BUILD)/monitor.elf

APP_SOURCES := $(wildcard Core/Src/*.c)
HAL_SOURCES := $(wildcard Drivers/STM32F7xx_HAL_Driver/Src/*.c)
STARTUP     := Core/Startup/startup_stm32f767zitx.s
OBJECTS     := $(APP_SOURCES:%.c=$(BUILD)/%.o) $(HAL_SOURCES:%.c=$(BUILD)/%.o) \
               $(STARTUP:%.s=$(BUILD)/%.o)

CPU    := -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard
CFLAGS := $(CPU) -std=gnu11 -O0 -g3 -Wall -ffunction-sections -fdata-sections \
          --specs=nano.specs -MMD -MP -DUSE_HAL_DRIVER -DSTM32F767xx \
          -DPOWER_MODE=POWER_MODE_$(POWER_MODE) -ICore/Inc \
          -IDrivers/STM32F7xx_HAL_Driver/Inc -IDrivers/STM32F7xx_HAL_Driver/Inc/Legacy \
          -IDrivers/CMSIS/Device/ST/STM32F7xx/Include -IDrivers/CMSIS/Include
LDFLAGS := $(CPU) -TSTM32F767ZITX_FLASH.ld --specs=nosys.specs --specs=nano.specs \
           -Wl,--gc-sections -static

.PHONY: all all-modes test clean

all: $(ELF)

all-modes:
	@for mode in $(MODES); do $(MAKE) --no-print-directory POWER_MODE=$$mode || exit 1; done

$(ELF): $(OBJECTS)
	$(CC) $(LDFLAGS) $^ -o $@
	$(PREFIX)size $@

$(BUILD)/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: %.s
	@mkdir -p $(@D)
	$(CC) $(CPU) -x assembler-with-cpp -c $< -o $@

test:
	@HOST_CC="$(HOST_CC)" sh tests/run.sh

clean:
	rm -rf build

-include $(OBJECTS:.o=.d)
