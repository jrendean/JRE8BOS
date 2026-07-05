CL65 = cl65
Z88DK = zcc

OUTDIR = output

ifeq ($(OS),Windows_NT)     # is Windows_NT on XP, 2000, 7, Vista, 10...
    MKDIR := mkdir 
else
    MKDIR := mkdir -p
endif

all: directories 6502 z80 z80_load

directories: ${OUTDIR}

${OUTDIR}:
	${MKDIR} ${OUTDIR}

6502:
	$(CL65) --cpu 65C02 -t none \
		-D _6502 \
		-I include \
		src/main.c src/console.c src/commands.c \
		drivers/driver_6551.c drivers/driver_hd44780.c drivers/driver_led_bank.c drivers/driver_vera_text.c drivers/agfa_font_code437.c drivers/spi_gpio.c drivers/sd_spi.c drivers/block_device.c drivers/fat_read.c \
		platform/6502//system/interupt.s platform/6502//system/vectors.s platform/6502//system/wait.s platform/6502/system/sbc.lib \
		platform/6502/platform_6502.c \
		platform/6502/system_6502.s \
		-C platform/6502/rom.cfg \
		-l $(OUTDIR)/jre8bos_6502.lst \
		-m $(OUTDIR)/jre8bos_6502.map \
		-o $(OUTDIR)/jre8bos_6502.bin
	del *.o

z80:
	$(Z88DK) +z80 --no-crt \
		-D_Z80 \
		-Iinclude \
		platform/z80/memory_z80.asm \
		src/main.c src/console.c src/commands.c \
		drivers/driver_16550.c drivers/driver_hd44780.c drivers/driver_led_bank.c \
		drivers/driver_vera_text.c drivers/agfa_font_code437.c \
		drivers/driver_vera_sd.c drivers/spi_gpio.c drivers/sd_spi.c drivers/block_device.c drivers/fat_read.c \
		platform/z80/platform_z80.c \
		platform/z80/system_z80.asm \
		platform/z80/io_z80.asm \
		-bn $(OUTDIR)/jre8bos_z80.bin \
		-create-app -m -Cz--romsize=32768 

z80_load:
	del $(OUTDIR)\testload__.ihx
	zcc +z80 --no-crt load/lcdtest.asm -m -o $(OUTDIR)\testload
	z88dk-appmake +glue -b $(OUTDIR)\testload --ihex

install:
	minipro -p AT28C256 -w ./$(OUTDIR)/jre8bos_z80.rom

clean:
	rm -rf $(OUTDIR)/*
