# Build one milestone:   make M=m1        -> m1/m1.bin  (+ m1/m1.lst disassembly)
# Clean it:              make M=m1 clean
# Run from the MSYS2 MINGW64 shell inside IRIS-TV-lab/os.

M      ?= m1
CROSS  := arm-none-eabi-
CC     := $(CROSS)gcc
OBJCOPY:= $(CROSS)objcopy
OBJDUMP:= $(CROSS)objdump

# -marm / -march: 32-bit ARM instructions the Cortex-A55 runs in AArch32 mode
# -ffreestanding -nostdlib -fno-builtin: no OS, no C library, no hidden printf/memcpy
# -ffunction-sections: every function in its own section, so link.ld can put entry first
CFLAGS := -marm -march=armv7-a -ffreestanding -fno-builtin -nostdlib \
          -O2 -Wall -Wextra -ffunction-sections -g
LDFLAGS:= -nostdlib -T link.ld -Wl,--gc-sections -Wl,-Map=$(M)/$(M).map

SRCS := $(wildcard $(M)/*.c) $(wildcard $(M)/*.S)
OBJS := $(patsubst %.c,%.o,$(patsubst %.S,%.o,$(SRCS)))

all: $(M)/$(M).bin $(M)/$(M).lst
	@ls -l $(M)/$(M).bin

$(M)/%.o: $(M)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

$(M)/%.o: $(M)/%.S
	$(CC) $(CFLAGS) -c $< -o $@

# -lgcc: GCC's helper library (e.g. integer division, which ARMv7-A may lack in hardware)
$(M)/$(M).elf: $(OBJS) link.ld
	$(CC) $(CFLAGS) $(LDFLAGS) $(OBJS) -lgcc -o $@

$(M)/$(M).bin: $(M)/$(M).elf
	$(OBJCOPY) -O binary $< $@

$(M)/$(M).lst: $(M)/$(M).elf
	$(OBJDUMP) -d $< > $@

clean:
	rm -f $(M)/*.o $(M)/*.elf $(M)/*.bin $(M)/*.lst $(M)/*.map

.PHONY: all clean
