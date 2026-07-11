CL65 = cl65
Z88DK = zcc

OUTDIR = output
OUT6502 = $(OUTDIR)/6502
OUTZ80 = $(OUTDIR)/z80
SDDIR = $(OUTDIR)/sd
SD6502 = $(SDDIR)/6502
SDZ80 = $(SDDIR)/z80
SYSTEM_BIOS_ADDR_6502 ?= 0xFF80
SYSTEM_BIOS_ADDR_Z80 ?= 0x7E00
SYSTEM_LOAD_ADDR_6502 ?= 0x3000
SYSTEM_LOAD_ADDR_Z80 ?= 0x9000
SYSTEM_LOAD_ORG_Z80 ?= 36864
TRANSIENT_BIOS_ADDR_6502 ?= $(SYSTEM_BIOS_ADDR_6502)
TRANSIENT_BIOS_ADDR_Z80 ?= $(SYSTEM_BIOS_ADDR_Z80)
TRANSIENT_LOAD_ORG_Z80 ?= 49152

TRACE_DEFS_6502 ?= -D JRE_TRACE
TRACE_DEFS_Z80 ?= -DJRE_TRACE
ROM_DEFS_6502 ?= -D ROM_MINIMAL

ROM_SRCS_6502 = \
	src/main.c src/console.c src/jre_console.c src/commands.c \
	drivers/driver_6551.c drivers/driver_hd44780.c drivers/driver_vera_text.c drivers/agfa_font_code437.c \
	drivers/driver_vera_sd.c drivers/block_device.c drivers/fat_read.c \
	platform/6502/platform_6502.c

APP_NAMES = hello led lcd vera debug media sd

APP_COM_hello = HELLO.COM
APP_COM_led = LED.COM
APP_COM_lcd = LCD.COM
APP_COM_vera = VERA.COM
APP_COM_debug = DEBUG.COM
APP_COM_media = MEDIA.COM
APP_COM_sd = SD.COM

APP_SRCS_hello = apps/hello.c
APP_SRCS_led = src/jre_string.c src/jre_parse.c apps/app_args.c apps/led.c
APP_SRCS_lcd = src/jre_string.c src/jre_parse.c apps/app_args.c apps/lcd.c
APP_SRCS_vera = src/jre_string.c src/jre_parse.c apps/app_args.c apps/vera.c
APP_SRCS_debug = src/jre_string.c src/jre_parse.c apps/app_args.c apps/app_dump.c apps/debug.c
APP_SRCS_media = src/jre_string.c src/jre_parse.c apps/app_args.c apps/app_dump.c apps/media.c
APP_SRCS_sd = src/jre_string.c src/jre_parse.c apps/app_args.c apps/sd.c

ifeq ($(OS),Windows_NT)     # is Windows_NT on XP, 2000, 7, Vista, 10...
    MKDIR := powershell -NoProfile -Command New-Item -ItemType Directory -Force -Path
    MKDIR_QUIET := > NUL
    COPY_SD_6502 := powershell -NoProfile -Command "Remove-Item -Force -ErrorAction SilentlyContinue '$(SD6502)/*.COM','$(SD6502)/SYS.BIN'; Copy-Item -Force '$(OUT6502)/sys.bin' '$(SD6502)/SYS.BIN'; Copy-Item -Force '$(OUT6502)/*.COM' '$(SD6502)'"
    COPY_SD_Z80 := powershell -NoProfile -Command "Remove-Item -Force -ErrorAction SilentlyContinue '$(SDZ80)/*.COM','$(SDZ80)/SYS.BIN'; Copy-Item -Force '$(OUTZ80)/sys.bin' '$(SDZ80)/SYS.BIN'; Copy-Item -Force '$(OUTZ80)/*.COM' '$(SDZ80)'"
else
    MKDIR := mkdir -p
    MKDIR_QUIET := >/dev/null
    COPY_SD_6502 := rm -f $(SD6502)/*.COM $(SD6502)/SYS.BIN && cp $(OUT6502)/sys.bin $(SD6502)/SYS.BIN && cp $(OUT6502)/*.COM $(SD6502)/
    COPY_SD_Z80 := rm -f $(SDZ80)/*.COM $(SDZ80)/SYS.BIN && cp $(OUTZ80)/sys.bin $(SDZ80)/SYS.BIN && cp $(OUTZ80)/*.COM $(SDZ80)/
endif

all: directories 6502 z80 z80_load

system: directories apps_6502 apps_z80

sd: sd_6502 sd_z80

.PHONY: all system sd directories 6502 z80 system_6502 system_z80 apps_6502 apps_z80 sd_6502 sd_z80 z80_load install clean $(addprefix app_6502_,$(APP_NAMES)) $(addprefix app_z80_,$(APP_NAMES))

directories: ${OUTDIR} ${OUT6502} ${OUTZ80} ${SDDIR} ${SD6502} ${SDZ80}

${OUTDIR}:
	${MKDIR} ${OUTDIR} ${MKDIR_QUIET}

${OUT6502}: ${OUTDIR}
	${MKDIR} ${OUT6502} ${MKDIR_QUIET}

${OUTZ80}: ${OUTDIR}
	${MKDIR} ${OUTZ80} ${MKDIR_QUIET}

${SDDIR}: ${OUTDIR}
	${MKDIR} ${SDDIR} ${MKDIR_QUIET}

${SD6502}: ${SDDIR}
	${MKDIR} ${SD6502} ${MKDIR_QUIET}

${SDZ80}: ${SDDIR}
	${MKDIR} ${SDZ80} ${MKDIR_QUIET}

6502: directories
	$(CL65) --cpu 65C02 -t none \
		-D _6502 \
		$(TRACE_DEFS_6502) \
		$(ROM_DEFS_6502) \
		-I include \
		$(ROM_SRCS_6502) \
		platform/6502/bios_vectors.s \
		platform/6502//system/interupt.s platform/6502//system/vectors.s platform/6502//system/wait.s platform/6502/system/sbc.lib \
		platform/6502/run_program.s \
		platform/6502/system_6502.s \
		-C platform/6502/rom.cfg \
		-l $(OUT6502)/jre8bos.lst \
		-m $(OUT6502)/jre8bos.map \
		-o $(OUT6502)/jre8bos.bin
	del *.o

z80: directories
	$(Z88DK) +z80 --no-crt \
		-D_Z80 \
		$(TRACE_DEFS_Z80) \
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
		$(TRACE_DEFS_6502) \
		-D SYSTEM_IMAGE \
		-D SYSTEM_CORE_ONLY \
		-D SYSTEM_BIOS_ADDR=$(SYSTEM_BIOS_ADDR_6502) \
		-D SYSTEM_LOAD_ADDR=$(SYSTEM_LOAD_ADDR_6502) \
		-I include \
		platform/6502/system_image_start.s \
		platform/6502/os_call_entry.s \
		src/system_main.c src/system_support.c src/os_services.c src/jre_console.c src/jre_string.c src/commands.c \
		-C platform/6502/system_image.cfg \
		-l $(OUT6502)/sys.lst \
		-m $(OUT6502)/sys.map \
		-o $(OUT6502)/sys.bin
	del *.o

apps_6502: $(addprefix app_6502_,$(APP_NAMES))

define APP_6502_RULE
app_6502_$(1): system_6502
	$(CL65) --cpu 65C02 -t none \
		-D _6502 \
		$(TRACE_DEFS_6502) \
		-D SYSTEM_IMAGE \
		-D SYSTEM_BIOS_ADDR=$(TRANSIENT_BIOS_ADDR_6502) \
		-I include \
		-I apps \
		platform/6502/transient_start.s \
		platform/6502/app_syscall.s $$(APP_SRCS_$(1)) \
		-C platform/6502/transient.cfg \
		-l $(OUT6502)/$(1).lst \
		-m $(OUT6502)/$(1).map \
		-o $(OUT6502)/$$(APP_COM_$(1))
	del *.o
endef

$(foreach app,$(APP_NAMES),$(eval $(call APP_6502_RULE,$(app))))

sd_6502: apps_6502 ${SD6502}
	$(COPY_SD_6502)

system_z80: directories
	$(Z88DK) +z80 --no-crt \
		-D_Z80 \
		$(TRACE_DEFS_Z80) \
		-DSYSTEM_IMAGE \
		-DSYSTEM_CORE_ONLY \
		-DSYSTEM_BIOS_ADDR=$(SYSTEM_BIOS_ADDR_Z80) \
		-DSYSTEM_LOAD_ADDR=$(SYSTEM_LOAD_ADDR_Z80) \
		-Iinclude \
		platform/z80/system_image_memory.asm \
		platform/z80/system_image_start.asm \
		platform/z80/os_call_entry.asm \
	src/system_main.c src/system_support.c src/os_services.c src/jre_console.c src/jre_string.c src/commands.c \
		-bn $(OUTZ80)/sys.bin \
		-create-app -m -zorg=$(SYSTEM_LOAD_ORG_Z80)

apps_z80: $(addprefix app_z80_,$(APP_NAMES))

define APP_Z80_RULE
app_z80_$(1): system_z80
	$(Z88DK) +z80 --no-crt \
		-D_Z80 \
		$(TRACE_DEFS_Z80) \
		-DSYSTEM_IMAGE \
		-DSYSTEM_BIOS_ADDR=$(TRANSIENT_BIOS_ADDR_Z80) \
		-Iinclude \
		-Iapps \
		platform/z80/transient_memory.asm \
		platform/z80/transient_start.asm \
		platform/z80/app_syscall.asm $$(APP_SRCS_$(1)) \
		-bn $(OUTZ80)/$$(APP_COM_$(1)) \
		-create-app -m -zorg=$(TRANSIENT_LOAD_ORG_Z80)
endef

$(foreach app,$(APP_NAMES),$(eval $(call APP_Z80_RULE,$(app))))

sd_z80: apps_z80 ${SDZ80}
	$(COPY_SD_Z80)

z80_load: directories
	del $(OUTZ80)\testload__.ihx
	zcc +z80 --no-crt load/lcdtest.asm -m -o $(OUTZ80)\testload
	z88dk-appmake +glue -b $(OUTZ80)\testload --ihex

install:
	minipro -p AT28C256 -w ./$(OUTZ80)/jre8bos.rom

clean:
	rm -rf $(OUTDIR)/*
