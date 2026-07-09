CL65 = cl65
Z88DK = zcc

OUTDIR = output
OUT6502 = $(OUTDIR)/6502
OUTZ80 = $(OUTDIR)/z80
OUT6502APPS = $(OUT6502)/apps
OUTZ80APPS = $(OUTZ80)/apps
SYSTEM_BIOS_ADDR_6502 ?= 0xFF80
SYSTEM_BIOS_ADDR_Z80 ?= 0x7E00
SYSTEM_LOAD_ADDR_6502 ?= 0x3000
SYSTEM_LOAD_ADDR_Z80 ?= 0x9000
SYSTEM_LOAD_ORG_Z80 ?= 36864
TRANSIENT_BIOS_ADDR_6502 ?= $(SYSTEM_BIOS_ADDR_6502)
TRANSIENT_BIOS_ADDR_Z80 ?= $(SYSTEM_BIOS_ADDR_Z80)
TRANSIENT_LOAD_ORG_Z80 ?= 49152

ifeq ($(OS),Windows_NT)     # is Windows_NT on XP, 2000, 7, Vista, 10...
    MKDIR := powershell -NoProfile -Command New-Item -ItemType Directory -Force -Path
    MKDIR_QUIET := > NUL
else
    MKDIR := mkdir -p
    MKDIR_QUIET := >/dev/null
endif

all: directories 6502 z80 z80_load

system: directories apps_6502 apps_z80

directories: ${OUTDIR} ${OUT6502} ${OUTZ80} ${OUT6502APPS} ${OUTZ80APPS}

${OUTDIR}:
	${MKDIR} ${OUTDIR} ${MKDIR_QUIET}

${OUT6502}: ${OUTDIR}
	${MKDIR} ${OUT6502} ${MKDIR_QUIET}

${OUTZ80}: ${OUTDIR}
	${MKDIR} ${OUTZ80} ${MKDIR_QUIET}

${OUT6502APPS}: ${OUT6502}
	${MKDIR} ${OUT6502APPS} ${MKDIR_QUIET}

${OUTZ80APPS}: ${OUTZ80}
	${MKDIR} ${OUTZ80APPS} ${MKDIR_QUIET}

6502: directories
	$(CL65) --cpu 65C02 -t none \
		-D _6502 \
		-I include \
		src/main.c src/console.c src/jre_console.c src/commands.c \
		drivers/driver_6551.c drivers/driver_hd44780.c drivers/driver_led_bank.c drivers/driver_vera_text.c drivers/agfa_font_code437.c drivers/spi_gpio.c drivers/sd_spi.c drivers/block_device.c drivers/fat_read.c \
		platform/6502/bios_vectors.s \
		platform/6502//system/interupt.s platform/6502//system/vectors.s platform/6502//system/wait.s platform/6502/system/sbc.lib \
		platform/6502/platform_6502.c \
		platform/6502/system_6502.s \
		-C platform/6502/rom.cfg \
		-l $(OUT6502)/jre8bos.lst \
		-m $(OUT6502)/jre8bos.map \
		-o $(OUT6502)/jre8bos.bin
	del *.o

z80: directories
	$(Z88DK) +z80 --no-crt \
		-D_Z80 \
		-Iinclude \
		platform/z80/memory_z80.asm \
		src/main.c src/console.c src/jre_console.c src/commands.c \
		drivers/driver_16550.c drivers/driver_hd44780.c drivers/driver_led_bank.c \
		drivers/driver_vera_text.c drivers/agfa_font_code437.c \
		drivers/driver_vera_sd.c drivers/spi_gpio.c drivers/sd_spi.c drivers/block_device.c drivers/fat_read.c \
		platform/z80/bios_vectors.asm \
		platform/z80/platform_z80.c \
		platform/z80/system_z80.asm \
		platform/z80/io_z80.asm \
		-bn $(OUTZ80)/jre8bos.bin \
		-create-app -m -Cz--romsize=32768 
	powershell -NoProfile -Command "$$rom=[IO.File]::ReadAllBytes('$(OUTZ80)/jre8bos.rom'); $$vec=[IO.File]::ReadAllBytes('$(OUTZ80)/jre8bos_code_biosvec.bin'); [Array]::Copy($$vec,0,$$rom,$(SYSTEM_BIOS_ADDR_Z80),$$vec.Length); [IO.File]::WriteAllBytes('$(OUTZ80)/jre8bos.rom',$$rom)"

system_6502: directories
	$(CL65) --cpu 65C02 -t none \
		-D _6502 \
		-D SYSTEM_IMAGE \
		-D SYSTEM_CORE_ONLY \
		-D SYSTEM_BIOS_ADDR=$(SYSTEM_BIOS_ADDR_6502) \
		-D SYSTEM_LOAD_ADDR=$(SYSTEM_LOAD_ADDR_6502) \
		-I include \
		platform/6502/system_image_start.s \
		src/system_main.c src/system_support.c src/jre_console.c src/jre_string.c src/commands.c \
		-C platform/6502/system_image.cfg \
		-l $(OUT6502)/sys.lst \
		-m $(OUT6502)/sys.map \
		-o $(OUT6502)/sys.bin
	del *.o

apps_6502: app_6502_hello app_6502_led app_6502_lcd app_6502_vera app_6502_debug app_6502_media app_6502_sd

app_6502_hello: system_6502
	$(CL65) --cpu 65C02 -t none \
		-D _6502 \
		-D SYSTEM_IMAGE \
		-D SYSTEM_BIOS_ADDR=$(TRANSIENT_BIOS_ADDR_6502) \
		-I include \
		-I apps \
		platform/6502/transient_start.s \
		src/jre_console.c apps/hello.c \
		-C platform/6502/transient.cfg \
		-l $(OUT6502APPS)/hello.lst \
		-m $(OUT6502APPS)/hello.map \
		-o $(OUT6502APPS)/HELLO.COM
	del *.o

app_6502_led: system_6502
	$(CL65) --cpu 65C02 -t none \
		-D _6502 \
		-D SYSTEM_IMAGE \
		-D SYSTEM_BIOS_ADDR=$(TRANSIENT_BIOS_ADDR_6502) \
		-I include \
		-I apps \
		platform/6502/transient_start.s \
		src/jre_console.c src/jre_string.c src/jre_parse.c apps/led.c \
		-C platform/6502/transient.cfg \
		-l $(OUT6502APPS)/led.lst \
		-m $(OUT6502APPS)/led.map \
		-o $(OUT6502APPS)/LED.COM
	del *.o

app_6502_lcd: system_6502
	$(CL65) --cpu 65C02 -t none \
		-D _6502 \
		-D SYSTEM_IMAGE \
		-D SYSTEM_BIOS_ADDR=$(TRANSIENT_BIOS_ADDR_6502) \
		-I include \
		-I apps \
		platform/6502/transient_start.s \
		src/jre_console.c src/jre_string.c src/jre_parse.c apps/lcd.c \
		-C platform/6502/transient.cfg \
		-l $(OUT6502APPS)/lcd.lst \
		-m $(OUT6502APPS)/lcd.map \
		-o $(OUT6502APPS)/LCD.COM
	del *.o

app_6502_vera: system_6502
	$(CL65) --cpu 65C02 -t none \
		-D _6502 \
		-D SYSTEM_IMAGE \
		-D SYSTEM_BIOS_ADDR=$(TRANSIENT_BIOS_ADDR_6502) \
		-I include \
		-I apps \
		platform/6502/transient_start.s \
		src/jre_console.c src/jre_string.c src/jre_parse.c apps/vera.c \
		-C platform/6502/transient.cfg \
		-l $(OUT6502APPS)/vera.lst \
		-m $(OUT6502APPS)/vera.map \
		-o $(OUT6502APPS)/VERA.COM
	del *.o

app_6502_debug: system_6502
	$(CL65) --cpu 65C02 -t none \
		-D _6502 \
		-D SYSTEM_IMAGE \
		-D SYSTEM_BIOS_ADDR=$(TRANSIENT_BIOS_ADDR_6502) \
		-I include \
		-I apps \
		platform/6502/transient_start.s \
		src/jre_console.c src/jre_string.c src/jre_parse.c src/jre_dump.c apps/debug.c \
		-C platform/6502/transient.cfg \
		-l $(OUT6502APPS)/debug.lst \
		-m $(OUT6502APPS)/debug.map \
		-o $(OUT6502APPS)/DEBUG.COM
	del *.o

app_6502_media: system_6502
	$(CL65) --cpu 65C02 -t none \
		-D _6502 \
		-D SYSTEM_IMAGE \
		-D SYSTEM_BIOS_ADDR=$(TRANSIENT_BIOS_ADDR_6502) \
		-I include \
		-I apps \
		platform/6502/transient_start.s \
		src/jre_console.c src/jre_string.c src/jre_parse.c src/jre_dump.c apps/media.c \
		-C platform/6502/transient.cfg \
		-l $(OUT6502APPS)/media.lst \
		-m $(OUT6502APPS)/media.map \
		-o $(OUT6502APPS)/MEDIA.COM
	del *.o

app_6502_sd: system_6502
	$(CL65) --cpu 65C02 -t none \
		-D _6502 \
		-D SYSTEM_IMAGE \
		-D SYSTEM_BIOS_ADDR=$(TRANSIENT_BIOS_ADDR_6502) \
		-I include \
		-I apps \
		platform/6502/transient_start.s \
		src/jre_console.c src/jre_string.c src/jre_parse.c apps/sd.c \
		-C platform/6502/transient.cfg \
		-l $(OUT6502APPS)/sd.lst \
		-m $(OUT6502APPS)/sd.map \
		-o $(OUT6502APPS)/SD.COM
	del *.o

system_z80: directories
	$(Z88DK) +z80 --no-crt \
		-D_Z80 \
		-DSYSTEM_IMAGE \
		-DSYSTEM_CORE_ONLY \
		-DSYSTEM_BIOS_ADDR=$(SYSTEM_BIOS_ADDR_Z80) \
		-DSYSTEM_LOAD_ADDR=$(SYSTEM_LOAD_ADDR_Z80) \
		-Iinclude \
		platform/z80/system_image_memory.asm \
		platform/z80/system_image_start.asm \
		src/system_main.c src/system_support.c src/jre_console.c src/jre_string.c src/commands.c \
		-bn $(OUTZ80)/sys.bin \
		-create-app -m -zorg=$(SYSTEM_LOAD_ORG_Z80)

apps_z80: app_z80_hello app_z80_led app_z80_lcd app_z80_vera app_z80_debug app_z80_media app_z80_sd

app_z80_hello: system_z80
	$(Z88DK) +z80 --no-crt \
		-D_Z80 \
		-DSYSTEM_IMAGE \
		-DSYSTEM_BIOS_ADDR=$(TRANSIENT_BIOS_ADDR_Z80) \
		-Iinclude \
		-Iapps \
		platform/z80/transient_memory.asm \
		platform/z80/transient_start.asm \
		src/jre_console.c apps/hello.c \
		-bn $(OUTZ80APPS)/HELLO.COM \
		-create-app -m -zorg=$(TRANSIENT_LOAD_ORG_Z80)

app_z80_led: system_z80
	$(Z88DK) +z80 --no-crt \
		-D_Z80 \
		-DSYSTEM_IMAGE \
		-DSYSTEM_BIOS_ADDR=$(TRANSIENT_BIOS_ADDR_Z80) \
		-Iinclude \
		-Iapps \
		platform/z80/transient_memory.asm \
		platform/z80/transient_start.asm \
		src/jre_console.c src/jre_string.c src/jre_parse.c apps/led.c \
		-bn $(OUTZ80APPS)/LED.COM \
		-create-app -m -zorg=$(TRANSIENT_LOAD_ORG_Z80)

app_z80_lcd: system_z80
	$(Z88DK) +z80 --no-crt \
		-D_Z80 \
		-DSYSTEM_IMAGE \
		-DSYSTEM_BIOS_ADDR=$(TRANSIENT_BIOS_ADDR_Z80) \
		-Iinclude \
		-Iapps \
		platform/z80/transient_memory.asm \
		platform/z80/transient_start.asm \
		src/jre_console.c src/jre_string.c src/jre_parse.c apps/lcd.c \
		-bn $(OUTZ80APPS)/LCD.COM \
		-create-app -m -zorg=$(TRANSIENT_LOAD_ORG_Z80)

app_z80_vera: system_z80
	$(Z88DK) +z80 --no-crt \
		-D_Z80 \
		-DSYSTEM_IMAGE \
		-DSYSTEM_BIOS_ADDR=$(TRANSIENT_BIOS_ADDR_Z80) \
		-Iinclude \
		-Iapps \
		platform/z80/transient_memory.asm \
		platform/z80/transient_start.asm \
		src/jre_console.c src/jre_string.c src/jre_parse.c apps/vera.c \
		-bn $(OUTZ80APPS)/VERA.COM \
		-create-app -m -zorg=$(TRANSIENT_LOAD_ORG_Z80)

app_z80_debug: system_z80
	$(Z88DK) +z80 --no-crt \
		-D_Z80 \
		-DSYSTEM_IMAGE \
		-DSYSTEM_BIOS_ADDR=$(TRANSIENT_BIOS_ADDR_Z80) \
		-Iinclude \
		-Iapps \
		platform/z80/transient_memory.asm \
		platform/z80/transient_start.asm \
		src/jre_console.c src/jre_string.c src/jre_parse.c src/jre_dump.c apps/debug.c \
		-bn $(OUTZ80APPS)/DEBUG.COM \
		-create-app -m -zorg=$(TRANSIENT_LOAD_ORG_Z80)

app_z80_media: system_z80
	$(Z88DK) +z80 --no-crt \
		-D_Z80 \
		-DSYSTEM_IMAGE \
		-DSYSTEM_BIOS_ADDR=$(TRANSIENT_BIOS_ADDR_Z80) \
		-Iinclude \
		-Iapps \
		platform/z80/transient_memory.asm \
		platform/z80/transient_start.asm \
		src/jre_console.c src/jre_string.c src/jre_parse.c src/jre_dump.c apps/media.c \
		-bn $(OUTZ80APPS)/MEDIA.COM \
		-create-app -m -zorg=$(TRANSIENT_LOAD_ORG_Z80)

app_z80_sd: system_z80
	$(Z88DK) +z80 --no-crt \
		-D_Z80 \
		-DSYSTEM_IMAGE \
		-DSYSTEM_BIOS_ADDR=$(TRANSIENT_BIOS_ADDR_Z80) \
		-Iinclude \
		-Iapps \
		platform/z80/transient_memory.asm \
		platform/z80/transient_start.asm \
		src/jre_console.c src/jre_string.c src/jre_parse.c apps/sd.c \
		-bn $(OUTZ80APPS)/SD.COM \
		-create-app -m -zorg=$(TRANSIENT_LOAD_ORG_Z80)

z80_load: directories
	del $(OUTZ80)\testload__.ihx
	zcc +z80 --no-crt load/lcdtest.asm -m -o $(OUTZ80)\testload
	z88dk-appmake +glue -b $(OUTZ80)\testload --ihex

install:
	minipro -p AT28C256 -w ./$(OUTZ80)/jre8bos.rom

clean:
	rm -rf $(OUTDIR)/*
