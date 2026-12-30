ifeq ($(OS),Windows_NT)
DEFAULT_TOOLROOT := C:/JRE8BOS-Tools
TOOL_EXE := .exe
POWERSHELL ?= C:/Windows/System32/WindowsPowerShell/v1.0/powershell.exe
else
DEFAULT_TOOLROOT := $(HOME)/.local/jre8bos-tools
TOOL_EXE :=
POWERSHELL ?= pwsh
endif

TOOLROOT ?= $(if $(JRE8BOS_TOOLROOT),$(subst \,/,$(JRE8BOS_TOOLROOT)),$(DEFAULT_TOOLROOT))
CL65 ?= $(or $(wildcard $(TOOLROOT)/cc65/bin/cl65$(TOOL_EXE)),cl65)
Z88DK ?= $(or $(wildcard $(TOOLROOT)/z88dk/bin/zcc$(TOOL_EXE)),zcc)
AVR_GCC ?= $(or $(wildcard $(TOOLROOT)/avr8-gnu-toolchain/bin/avr-gcc$(TOOL_EXE)),avr-gcc)
AVR_OBJCOPY ?= $(or $(wildcard $(TOOLROOT)/avr8-gnu-toolchain/bin/avr-objcopy$(TOOL_EXE)),avr-objcopy)
AVR_SIZE ?= $(or $(wildcard $(TOOLROOT)/avr8-gnu-toolchain/bin/avr-size$(TOOL_EXE)),avr-size)
AVRDUDE ?= $(or $(wildcard $(TOOLROOT)/avrdude/avrdude$(TOOL_EXE)),avrdude)
MINIPRO ?= $(or $(wildcard $(TOOLROOT)/minipro/minipro$(TOOL_EXE)),minipro)
ATTINY_MCU ?= attiny861a
ATTINY_AVRDUDE_PART ?= t861
ATTINY_AVRDUDE_PROGRAMMER ?= usbasp
ATTINY_CFLAGS ?= -Os -Wall -Wextra -std=c99
ATTINY_MOUSE_WHEEL ?= 1
ATTINY_FLASH_MAX ?= 8192
ATTINY_IMAGE ?= input_adapter_$(ATTINY_MCU)
ATTINY_INPUT_ADAPTER_SRCS = src/firmware/Input/input_adapter_attiny861.c \
	src/firmware/Input/ps2_keymap_us.c src/firmware/Input/ps2_mouse.c
PS = $(POWERSHELL) -NoProfile
PS_SCRIPT = $(PS) -ExecutionPolicy Bypass -File
CL65_OPT_FLAGS ?= -Os
Z88DK_OPT_FLAGS ?= -SO3 --opt-code-size
Z80_JOBS ?= $(if $(NUMBER_OF_PROCESSORS),$(NUMBER_OF_PROCESSORS),8)
DEBUGOUTPUT ?= 0
Z80_VERA_SD_FAST_READ_SRC = src/platform/z80/common/vera_sd_read_z80.asm
Z80_VERA_SD_FAST_WRITE_SRC = src/platform/z80/common/vera_sd_write_z80.asm
MOS6502_VERA_SD_FAST_READ_SRC = src/platform/6502/common/vera_sd_read_6502.s
MOS6502_VERA_SD_FAST_WRITE_SRC = src/platform/6502/common/vera_sd_write_6502.s

OUTDIR = output
LOGDIR = $(OUTDIR)/logs
EXPERIMENTDIR = $(OUTDIR)/experiments
OUT6502 = $(OUTDIR)/6502
OUTZ80 = $(OUTDIR)/z80
OUTATTINY = $(OUTDIR)/attiny
ROMDIR = $(OUTDIR)/rom
ROM6502 = $(ROMDIR)/6502
ROMZ80 = $(ROMDIR)/z80
SDDIR = $(OUTDIR)/sd
SD6502 = $(SDDIR)/6502
SDZ80 = $(SDDIR)/z80
BOOT_SERVICES_ADDR_Z80 ?= 0x7E00
SYS_LOAD_ADDR_6502 ?= 0x1000
RESIDENT_LOAD_ADDR_6502 ?= 0x8100
SYS_LOAD_ADDR_Z80 ?= 0xE700
RESIDENT_LOAD_ADDR_Z80 ?= 0x8400
SYS_LOAD_ORG_Z80 ?= 33792
BOOT_HANDOFF_PARAM_ADDR_Z80 ?= 0x8800
BOOT_HANDOFF_SECTOR_LIST_ADDR_Z80 ?= 0x8810
MEMORY_FULL_RAM_CONTROL_ADDR_6502 ?= 0xFE00
MEMORY_HIGH_BSS_ADDR_SYS_6502 ?= 0x2600
MEMORY_HIGH_BSS_SIZE_SYS_6502 ?= 0x0700
MEMORY_HIGH_BSS_ADDR_STAGE0_6502 ?= 0x2600
MEMORY_HIGH_BSS_SIZE_STAGE0_6502 ?= 0x0600
TRANSIENT_LOAD_ORG_Z80 ?= 11520

DEBUG_DEFS =
ifeq ($(DEBUGOUTPUT),1)
DEBUG_DEFS = -DDEBUGOUTPUT
endif

APP_OS_NAMES = HELP TAB TYPE LOAD LABEL PWD DIR DATE TOUCH DEL REN ECHO MKDIR RMDIR COPY MOVE ATTRIB BASIC VI EDIT
APP_UTILS_NAMES = HELLO LED LCD VERA DEBUG SD BANK HEXDUMP CRC32 MEM INPUT I2C MODPLAY GAMECFG SDRECV
APP_DIAG_NAMES = VERADUMP VERACOMP VERAFX BENCH SIEVE
APP_GAME_NAMES = GAME TEXTDEMO SFXDEMO BRICKRUN RAYCAST
APP_NAMES = $(APP_OS_NAMES) $(APP_UTILS_NAMES) $(APP_DIAG_NAMES) $(APP_GAME_NAMES)
APP_COMS = $(addsuffix .COM,$(APP_NAMES))
APP_OS_COMS = $(addsuffix .COM,$(APP_OS_NAMES))
APP_UTILS_COMS = $(addsuffix .COM,$(APP_UTILS_NAMES))
APP_DIAG_COMS = $(addsuffix .COM,$(APP_DIAG_NAMES))
APP_GAME_COMS = $(addsuffix .COM,$(APP_GAME_NAMES))
APP_FAT_TIMESTAMP_SRCS = src/drivers/fat_timestamp.c
APP_FAT_TIMESTAMP_APPS = LABEL TOUCH DEL REN ECHO MKDIR RMDIR COPY MOVE ATTRIB SDRECV
# These commands use OS read/iterator services, not private FAT readers. Keep
# COPY/MOVE's live copy buffer and LABEL's boot-label fallback independent.
APP_FAT_MUTATION_APPS = TOUCH DEL REN ECHO MKDIR RMDIR ATTRIB SDRECV
$(foreach app,$(APP_FAT_MUTATION_APPS),$(eval APP_DEFS_$(app) += -DFAT_MUTATION_ONLY))
$(foreach app,$(APP_FAT_TIMESTAMP_APPS),$(eval APP_6502_SRCS_$(app) += src/platform/6502/app/rtc_timestamp_6502.s))
$(foreach app,$(APP_FAT_TIMESTAMP_APPS),$(eval APP_Z80_SRCS_$(app) += src/platform/z80/app/rtc_timestamp_z80.asm))
APP_FAT_IO_SRCS = src/apps/common/app_platform_block.c \
	src/drivers/driver_vera_sd.c src/drivers/driver_vera_sd_write.c \
	src/drivers/block_device.c src/drivers/block_device_write.c \
	src/drivers/fat_read.c src/drivers/fat_write_common.c $(APP_FAT_TIMESTAMP_SRCS)
APP_FAT_WRITE_FILE_SRCS = src/apps/common/app_fat_prepare.c src/apps/common/app_fat_file_write.c src/apps/common/app_fat_file_append.c $(APP_FAT_IO_SRCS) \
	src/drivers/fat_file_entry.c src/drivers/fat_file_write.c src/drivers/fat_file_append.c
# Optional write-at clients use FAT_FILE_STREAM and avoid pulling in append or
# the unused buffer/source adapter. This adds no code to existing commands.
APP_FAT_RANGE_SRCS = src/apps/common/app_fat_file_range.c $(filter-out src/apps/common/app_fat_file_write.c src/apps/common/app_fat_file_append.c src/drivers/fat_file_append.c,$(APP_FAT_WRITE_FILE_SRCS))
APP_FAT_INFO_SRCS = src/apps/common/app_fat_info.c
APP_FAT_COPY_SRCS = src/apps/common/app_fat_prepare.c src/apps/common/app_fat_copy.c src/apps/common/app_fat_del.c $(APP_FAT_IO_SRCS) src/drivers/fat_file_entry.c src/drivers/fat_copy.c src/drivers/fat_delete.c src/drivers/fat_entry_reload.c
APP_FAT_MOVE_SRCS = $(APP_FAT_COPY_SRCS)
APP_FAT_TOUCH_SRCS = src/apps/common/app_fat_prepare.c src/apps/common/app_fat_touch.c $(APP_FAT_IO_SRCS) src/drivers/fat_touch.c
APP_FAT_DEL_SRCS = src/apps/common/app_fat_prepare.c src/apps/common/app_fat_del.c $(APP_FAT_IO_SRCS) src/drivers/fat_delete.c src/drivers/fat_entry_reload.c
APP_FAT_REN_SRCS = src/apps/common/app_fat_prepare.c src/apps/common/app_fat_ren.c $(APP_FAT_IO_SRCS) src/drivers/fat_rename.c src/drivers/fat_entry_reload.c
APP_FAT_MKDIR_SRCS = src/apps/common/app_fat_prepare.c src/apps/common/app_fat_mkdir.c $(APP_FAT_IO_SRCS) src/drivers/fat_mkdir.c
APP_FAT_RMDIR_SRCS = src/apps/common/app_fat_prepare.c src/apps/common/app_fat_rmdir.c $(APP_FAT_IO_SRCS) src/drivers/fat_rmdir.c src/drivers/fat_entry_reload.c
# LABEL deliberately inserts its media reader before write_common, preserving
# source/link order and its independent boot-sector lifetime.
APP_FAT_LABEL_SRCS = src/apps/common/app_fat_prepare.c src/apps/common/app_fat_label.c $(subst src/drivers/fat_write_common.c,src/drivers/fat_media.c src/drivers/fat_write_common.c,$(APP_FAT_IO_SRCS)) src/drivers/fat_label.c
APP_FAT_ATTR_SRCS = src/apps/common/app_fat_prepare.c src/apps/common/app_fat_attr.c $(APP_FAT_IO_SRCS) src/drivers/fat_attr.c

APP_SRCS_HELP = src/apps/os/help.c
APP_SRCS_TAB = src/apps/os/tab.c
APP_SRCS_HELLO = src/apps/utils/hello.c
# BASIC has a fixed frontend and separate engine/FAT overlays; see build_basic.ps1.
APP_SRCS_LED = src/apps/utils/led.c src/apps/common/app_platform_led.c src/drivers/driver_led_bank.c
APP_SRCS_LCD = src/apps/utils/lcd.c src/apps/common/app_platform_lcd.c src/drivers/driver_hd44780.c
APP_SRCS_VERA = src/apps/utils/vera.c src/apps/common/app_vera_psg.c src/apps/common/app_status.c src/apps/common/app_platform_block.c
APP_SRCS_DEBUG = src/apps/utils/debug.c src/apps/common/app_dump.c src/apps/common/app_platform_diag.c src/apps/common/app_run_program.c
APP_SRCS_SD = src/apps/utils/sd.c src/apps/common/app_platform_block.c src/drivers/driver_vera_sd.c src/drivers/block_device.c
APP_SRCS_BANK = src/apps/common/app_platform_bank.c src/apps/utils/bank.c
APP_6502_SRCS_BANK = src/platform/6502/app/app_platform_bank_6502.s
APP_SRCS_TYPE = src/apps/os/type.c src/apps/common/app_status.c
APP_SRCS_LOAD = src/apps/os/load.c src/apps/common/app_status.c
APP_SRCS_LABEL = src/apps/os/label.c src/apps/common/app_decimal.c src/apps/common/app_status.c $(APP_FAT_INFO_SRCS) $(APP_FAT_LABEL_SRCS)
APP_SRCS_PWD = src/apps/os/pwd.c
APP_SRCS_DIR = src/apps/os/dir.c src/apps/common/app_file_path.c src/apps/common/app_decimal.c src/apps/common/app_decimal_field.c src/apps/common/app_status.c
APP_SRCS_DATE = src/apps/os/date.c src/apps/common/app_platform_i2c.c \
	src/drivers/i2c.c src/drivers/rtc_mcp7940n.c
APP_SRCS_I2C = src/apps/utils/i2cdiag.c src/apps/common/app_platform_i2c.c src/drivers/i2c.c
APP_SRCS_HEXDUMP = src/apps/utils/hexdump.c src/apps/common/app_status.c src/apps/common/app_dump.c
APP_SRCS_CRC32 = src/apps/utils/crc32.c src/apps/common/app_status.c
APP_SRCS_SDRECV = src/apps/utils/sdrecv.c src/apps/common/app_fat_prepare.c src/apps/common/app_platform_uart.c src/drivers/driver_16550.c $(APP_FAT_IO_SRCS) src/drivers/fat_file_entry.c src/drivers/fat_file_write.c
APP_DEFS_SDRECV = -DFAT_FILE_STREAM -DFAT_FILE_STREAM_NEW -DFAT_MUTATION_ONLY -DAPP_UART_NONBLOCKING
APP_SRCS_VERADUMP = src/apps/diag/veradump.c src/apps/common/app_platform_vera.c src/apps/common/app_platform_uart.c src/drivers/driver_16550.c
APP_SRCS_VERACOMP = src/apps/diag/veracomp.c src/apps/diag/app_vera_probe.c src/apps/common/app_platform_vera.c
APP_SRCS_VERAFX = src/apps/diag/verafx.c src/apps/common/app_platform_vera.c
APP_SRCS_TOUCH = src/apps/os/touch.c src/apps/common/app_status.c $(APP_FAT_TOUCH_SRCS)
APP_SRCS_DEL = src/apps/os/del.c src/apps/common/app_status.c $(APP_FAT_DEL_SRCS)
APP_SRCS_REN = src/apps/os/ren.c src/apps/common/app_status.c $(APP_FAT_REN_SRCS)
APP_SRCS_ECHO = src/apps/os/echo.c src/apps/common/app_status.c $(APP_FAT_WRITE_FILE_SRCS)
APP_SRCS_MKDIR = src/apps/os/mkdir.c src/apps/common/app_status.c $(APP_FAT_MKDIR_SRCS)
APP_SRCS_RMDIR = src/apps/os/rmdir.c src/apps/common/app_status.c $(APP_FAT_RMDIR_SRCS)
APP_SRCS_COPY = src/apps/os/copy.c src/apps/common/app_status.c $(APP_FAT_COPY_SRCS)
APP_SRCS_MOVE = src/apps/os/move.c src/apps/common/app_status.c $(APP_FAT_MOVE_SRCS)
APP_SRCS_ATTRIB = src/apps/os/attrib.c src/apps/common/app_file_path.c src/apps/common/app_status.c $(APP_FAT_ATTR_SRCS)
APP_SRCS_MEM = src/apps/utils/mem.c
# Benchmark-only compiler experiments: never change SYSTEM/other app flags.
ifneq ($(filter command environment,$(origin SIEVE_CC65_FLAGS) $(origin SIEVE_Z80_FLAGS)),)
SIEVE_PROFILE ?= custom
endif
SIEVE_PROFILE ?= baseline
ifeq ($(SIEVE_PROFILE),speed)
SIEVE_CC65_FLAGS ?= -Oirs --codesize 200
SIEVE_Z80_FLAGS ?= -SO3 --opt-code-speed
else
SIEVE_CC65_FLAGS ?= $(CL65_OPT_FLAGS)
SIEVE_Z80_FLAGS ?= $(Z88DK_OPT_FLAGS)
endif
APP_DEFS_SIEVE = -DSIEVE_PROFILE=$(SIEVE_PROFILE)
APP_6502_OPT_SIEVE = $(SIEVE_CC65_FLAGS)
# Cooperative BRICKRUN callbacks capture input without reentering its C helpers.
# Private static locals trade a measured BSS allowance for less stack traffic.
APP_6502_OPT_BRICKRUN = --static-locals -Os
APP_6502_OPT_TAB = $(CL65_OPT_FLAGS) -Wa -DSHELL_EDIT_HELPER
# RAYCAST checkpoints only dispatch retained input; they cannot reenter the
# renderer/model/VERA helpers whose locals this app-specific profile retains.
APP_6502_OPT_RAYCAST = --static-locals -Os
APP_Z80_OPT_RAYCAST = -DAPP_AUX_BYTE_HEADER
APP_Z80_BASE_SIEVE = $(SIEVE_Z80_FLAGS)
APP_SRCS_SIEVE = src/apps/diag/sieve.c src/apps/diag/app_sieve.c src/apps/common/app_platform_bench.c src/apps/common/app_platform_vera.c src/apps/common/app_frame.c src/apps/common/app_frame_next.c src/apps/common/app_control.c
APP_6502_SRCS_SIEVE = src/platform/6502/app/sieve_6502.s
APP_Z80_OPT_SIEVE = --dataseg code_crt_common
APP_Z80_SRCS_SIEVE = src/platform/z80/app/sieve_z80.asm

APP_SRCS_BENCH = src/apps/diag/bench.c src/apps/common/app_decimal.c src/apps/common/app_status.c src/apps/common/app_platform_bench.c \
	src/apps/common/app_platform_block.c src/drivers/driver_vera_sd.c src/drivers/block_device.c
APP_Z80_SRCS_INPUT += src/platform/z80/common/input_adapter_z80.asm
APP_SRCS_INPUT = src/apps/utils/input.c src/apps/common/app_platform_adapter_host.c src/drivers/driver_input_adapter.c
APP_SRCS_GAME = src/apps/games/game.c src/apps/common/app_sprite_load.c src/apps/common/app_input.c \
	src/apps/common/app_input_state.c src/apps/common/app_input_actions.c src/apps/common/app_capabilities.c \
	src/apps/common/app_frame.c \
	src/apps/common/app_graphics_session.c src/apps/common/app_vera_audio.c \
	src/apps/common/app_vera_gfx.c src/apps/common/app_vera_transfer.c src/apps/common/app_vera_sprite.c src/apps/common/app_platform_vera.c

APP_DEFS_BRICKRUN = -DAPP_BITMAP_NO_PIXEL -DAPP_BITMAP_NO_CIRCLE -DAPP_BITMAP_NO_LINE -DBR_NO_REPLAY_HASH -DAPP_VERA_SAVE_COLORS=16 -DAPP_BITMAP_TEXT_PREFETCH
APP_DEFS_RAYCAST = -DAPP_BITMAP_NO_PIXEL -DAPP_BITMAP_EVEN_RECT -DRC_ENGINE_CLIENT -DAPP_BITMAP_NO_CIRCLE -DAPP_BITMAP_NO_LINE -DAPP_VERA_SAVE_COLORS=16 -DAPP_BITMAP_TEXT_PREFETCH
APP_SRCS_RAYCAST = src/apps/games/raycast/raycast.c src/apps/games/raycast/control.c src/apps/games/raycast/audio.c src/apps/games/raycast/geometry.c src/apps/games/raycast/engine_client.c src/apps/common/app_aux_overlay.c src/apps/common/app_bitmap.c src/apps/common/app_bitmap_rect.c src/apps/common/app_bitmap_text.c src/apps/common/app_psg_effect.c src/apps/common/app_graphics_session.c src/apps/common/app_vera_audio.c src/apps/common/app_vera_gfx.c src/apps/common/app_vera_transfer.c src/apps/common/app_vera_sprite.c src/apps/common/app_platform_vera.c src/apps/common/app_control.c
RAYCAST_RAYS ?= cached
ifeq ($(RAYCAST_RAYS),reference)
APP_DEFS_RAYCAST += -DRC_RAY_REFERENCE
endif
RAYCAST_TRANSFER ?= native
ifeq ($(RAYCAST_TRANSFER),native)
APP_6502_SRCS_RAYCAST = src/platform/6502/common/vera_write_span_6502.s
APP_Z80_SRCS_RAYCAST = src/platform/z80/common/vera_write_span_z80.asm
else
APP_SRCS_RAYCAST += src/apps/common/app_platform_vera_write_span.c src/apps/common/app_platform_vera_span.c src/apps/common/app_platform_vera_fill.c
endif
RAYCAST_GEOMETRY ?= native
RAYCAST_6502_CAST ?= fused
ifeq ($(RAYCAST_6502_CAST),fused)
APP_6502_OPT_RAYCAST += -DRC_FUSED_CAST
APP_6502_SRCS_RAYCAST += src/platform/6502/app/raycast_cast_6502.s
endif
RAYCAST_CACHE ?= angle
RAYCAST_6502_RAY ?= native
ifeq ($(RAYCAST_6502_RAY):$(RAYCAST_CACHE):$(RAYCAST_RAYS),native:angle:cached)
APP_6502_OPT_RAYCAST += -DRC_NATIVE_RAY
APP_6502_SRCS_RAYCAST += src/platform/6502/app/raycast_ray_6502.s
endif
RAYCAST_Z80_DIRECTIONS ?= cached
RAYCAST_Z80_RAY ?= native
RAYCAST_Z80_RAY_ADAPTER ?= src/apps/games/raycast/ray_cached_z80.c
ifeq ($(RAYCAST_Z80_RAY):$(RAYCAST_CACHE):$(RAYCAST_RAYS):$(RAYCAST_Z80_DIRECTIONS),native:angle:cached:cached)
APP_Z80_OPT_RAYCAST += -DRC_NATIVE_RAY_Z80
APP_Z80_SRCS_RAYCAST += $(RAYCAST_Z80_RAY_ADAPTER) src/platform/z80/app/raycast_ray_z80.asm
endif
ifeq ($(RAYCAST_Z80_DIRECTIONS),off)
APP_Z80_OPT_RAYCAST += -DRC_RECIPROCAL_ONLY_Z80
endif
ifeq ($(RAYCAST_CACHE),angle)
APP_DEFS_RAYCAST += -DRC_RAY_CACHE
endif
RAYCAST_Z80_CAST ?= fused
ifeq ($(RAYCAST_Z80_CAST),fused)
APP_Z80_OPT_RAYCAST += -DRC_FUSED_CAST
APP_Z80_SRCS_RAYCAST += src/platform/z80/app/raycast_cast_z80.asm
endif
ifeq ($(RAYCAST_GEOMETRY),native)
APP_DEFS_RAYCAST += -DRC_NATIVE_DDA_6502
ifneq ($(RAYCAST_6502_CAST),fused)
APP_6502_SRCS_RAYCAST += src/platform/6502/app/raycast_dda_6502.s
endif
endif
# Opt-in experiment: the Z80 leaf wins in isolation, but its adapter loses
# against the original inline C loop in the current short-ray game scene.
ifeq ($(RAYCAST_GEOMETRY),native-both)
APP_DEFS_RAYCAST += -DRC_NATIVE_DDA
APP_6502_SRCS_RAYCAST += src/platform/6502/app/raycast_dda_6502.s
APP_Z80_SRCS_RAYCAST += src/platform/z80/app/raycast_dda_z80.asm
endif
RAYCAST_ARITHMETIC ?= native
ifeq ($(RAYCAST_ARITHMETIC),native)
APP_6502_SRCS_RAYCAST += src/platform/6502/app/raycast_arithmetic_6502.s
else
APP_6502_SRCS_RAYCAST += src/apps/games/raycast/arithmetic.c
endif
# The earlier general Z80 divider regressed. Compare a thin library-ABI
# adapter separately; the portable C implementation remains selectable.
RAYCAST_Z80_ARITHMETIC ?= native
RAYCAST_Z80_ROWS ?= on
RAYCAST_WALL_STYLE ?= key
RAYCAST_WALL_COLORS ?= auto
ifeq ($(RAYCAST_WALL_COLORS),auto)
RAYCAST_6502_WALL_COLORS ?= table
RAYCAST_Z80_WALL_COLORS ?= branch
else
RAYCAST_6502_WALL_COLORS ?= $(RAYCAST_WALL_COLORS)
RAYCAST_Z80_WALL_COLORS ?= $(RAYCAST_WALL_COLORS)
endif
ifeq ($(RAYCAST_6502_WALL_COLORS),table)
APP_6502_OPT_RAYCAST += -DRC_WALL_COLOR_TABLE
endif
ifeq ($(RAYCAST_Z80_WALL_COLORS),table)
APP_Z80_OPT_RAYCAST += -DRC_WALL_COLOR_TABLE
endif
ifeq ($(RAYCAST_WALL_STYLE),key)
APP_DEFS_RAYCAST += -DRC_WALL_STYLE_KEY
endif
RAYCAST_6502_PAGE_COLUMN ?= on
ifeq ($(RAYCAST_6502_PAGE_COLUMN),on)
RAYCAST_6502_ENGINE_OPTIONS += -PageColumn
endif
RAYCAST_CELL_BYTES ?= on
ifeq ($(RAYCAST_CELL_BYTES),on)
RAYCAST_6502_ENGINE_OPTIONS += -ByteCells
RAYCAST_Z80_ENGINE_OPTIONS += -ByteCells
endif
RAYCAST_6502_SINE ?= native
RAYCAST_Z80_SINE ?= native
ifeq ($(RAYCAST_6502_SINE),native)
RAYCAST_6502_ENGINE_OPTIONS += -NativeSine
endif
ifeq ($(RAYCAST_Z80_SINE),native)
RAYCAST_Z80_ENGINE_OPTIONS += -NativeSine
endif
RAYCAST_6502_ACTOR_LIVE ?= on
ifeq ($(RAYCAST_6502_ACTOR_LIVE),on)
APP_6502_OPT_RAYCAST += -DRC_ACTOR_LIVE
endif
RAYCAST_6502_FRACTION_FAST ?= on
ifeq ($(RAYCAST_6502_FRACTION_FAST),on)
APP_6502_OPT_RAYCAST += --asm-define RC_FRACTION_FAST_6502
endif
RAYCAST_6502_RECIP_WIDE8 ?= on
RAYCAST_6502_VALID_CLEAR ?= on
ifeq ($(RAYCAST_6502_RECIP_WIDE8),on)
APP_6502_OPT_RAYCAST += --asm-define RC_RECIP_WIDE8_6502
endif
ifeq ($(RAYCAST_6502_VALID_CLEAR),on)
APP_6502_OPT_RAYCAST += --asm-define RC_RAY_VALID_CLEAR_6502
endif
RAYCAST_6502_CLOCK ?= native
RAYCAST_6502_FRAME_RAYS ?= on
ifeq ($(RAYCAST_6502_FRAME_RAYS),on)
ifneq ($(RAYCAST_6502_RAY):$(RAYCAST_CACHE):$(RAYCAST_RAYS),native:angle:cached)
$(error 6502 frame rays require the native angle cache)
endif
APP_6502_OPT_RAYCAST += -DRC_FRAME_RAYS --asm-define RC_FRAME_RAYS_6502 --asm-define RC_ENGINE_CLIENT
endif
RAYCAST_6502_HEIGHT ?= native
RAYCAST_6502_HEIGHT_MEMO ?= on
ifneq ($(RAYCAST_6502_HEIGHT),reference)
APP_6502_OPT_RAYCAST += -DRC_WALL_HEIGHT
ifeq ($(RAYCAST_6502_HEIGHT),native)
ifneq ($(RAYCAST_ARITHMETIC),native)
$(error 6502 native height requires native arithmetic)
endif
APP_6502_OPT_RAYCAST += --asm-define RC_HEIGHT_NATIVE
ifeq ($(RAYCAST_6502_HEIGHT_MEMO),on)
APP_6502_OPT_RAYCAST += --asm-define RC_HEIGHT_MEMO_6502
endif
else
APP_6502_SRCS_RAYCAST += src/apps/games/raycast/wall_height.c
endif
endif
RAYCAST_6502_SETUP ?= packet
ifeq ($(RAYCAST_6502_CLOCK),native)
APP_6502_OPT_RAYCAST += -DRC_CLOCK_RAW --asm-define APP_VERA_IRQ_NATIVE
RAYCAST_6502_REGISTER_LEAVES = on
endif
ifeq ($(RAYCAST_6502_CLOCK),fixed)
APP_6502_OPT_RAYCAST += -DRC_CLOCK_RAW
APP_6502_SRCS_RAYCAST += src/apps/common/app_platform_vera_irq.c
endif
ifeq ($(RAYCAST_6502_SETUP),packet)
APP_6502_OPT_RAYCAST += -DRC_COLUMN_REGS8 --asm-define APP_VERA_REGS8_NATIVE
RAYCAST_6502_REGISTER_LEAVES = on
endif
ifeq ($(RAYCAST_6502_REGISTER_LEAVES),on)
APP_6502_SRCS_RAYCAST += src/platform/6502/common/vera_registers_6502.s
endif
RAYCAST_6502_HALF_GROUP ?= 4
RAYCAST_6502_PRODUCT_PAIR ?= on
ifeq ($(RAYCAST_6502_PRODUCT_PAIR),on)
APP_6502_OPT_RAYCAST += --asm-define RC_RAY_PRODUCT_PAIR_6502
endif
RAYCAST_6502_ZERO_PRODUCT ?= on
ifeq ($(RAYCAST_6502_ZERO_PRODUCT),on)
APP_6502_OPT_RAYCAST += --asm-define RC_RAY_ZERO_6502
endif
APP_6502_OPT_RAYCAST += --asm-define RC_COLUMN_HALF_GROUP=$(RAYCAST_6502_HALF_GROUP)
RAYCAST_Z80_ROW_LIMIT ?= 96
APP_Z80_OPT_RAYCAST += -DRC_ROW_LIMIT=$(RAYCAST_Z80_ROW_LIMIT)
RAYCAST_Z80_SHAPES ?= on
RAYCAST_Z80_ACTOR_LIVE ?= on
RAYCAST_Z80_SHAPE_PACK ?= on
RAYCAST_Z80_FRAME_RAYS ?= on
RAYCAST_Z80_READY ?= native
ifeq ($(RAYCAST_Z80_READY),native)
ifneq ($(RAYCAST_Z80_FRAME_RAYS),on)
$(error Native ready rays require frame angle setup)
endif
APP_Z80_OPT_RAYCAST += -DRC_RAY_READY_NATIVE
APP_Z80_SRCS_RAYCAST += src/platform/z80/app/raycast_ready_z80.asm
endif
RAYCAST_Z80_CLOCK ?= native
ifneq ($(RAYCAST_Z80_CLOCK),generic)
APP_Z80_OPT_RAYCAST += -DRC_CLOCK_RAW
ifeq ($(RAYCAST_Z80_CLOCK),native)
APP_Z80_SRCS_RAYCAST += src/platform/z80/common/vera_irq_z80.asm
else
APP_Z80_SRCS_RAYCAST += src/apps/common/app_platform_vera_irq.c
endif
endif
ifeq ($(RAYCAST_Z80_FRAME_RAYS),on)
ifneq ($(RAYCAST_Z80_RAY):$(RAYCAST_CACHE):$(RAYCAST_RAYS):$(RAYCAST_Z80_DIRECTIONS),native:angle:cached:cached)
$(error Frame rays require the native Z80 angle cache adapter)
endif
APP_Z80_OPT_RAYCAST += -DRC_FRAME_RAYS
endif
ifeq ($(RAYCAST_Z80_SHAPE_PACK),on)
APP_Z80_OPT_RAYCAST += -DRC_ACTOR_PACK
endif
RAYCAST_Z80_PRODUCT_PAIR ?= on
RAYCAST_Z80_ABS_CACHE ?= on
ifeq ($(RAYCAST_Z80_ABS_CACHE),on)
ifneq ($(RAYCAST_Z80_FRAME_RAYS),on)
$(error Cached ray magnitudes require frame rays)
endif
APP_Z80_OPT_RAYCAST += -DRC_RAY_ABS_CACHE -Ca-DRC_RAY_ABS_CACHE
endif
ifeq ($(RAYCAST_Z80_PRODUCT_PAIR),on)
APP_Z80_OPT_RAYCAST += -Ca-DRC_RAY_PRODUCT_PAIR
endif
ifeq ($(RAYCAST_Z80_ACTOR_LIVE),on)
APP_Z80_OPT_RAYCAST += -DRC_ACTOR_LIVE
endif
ifeq ($(RAYCAST_Z80_SHAPES),on)
APP_Z80_OPT_RAYCAST += -DRC_ACTOR_SHAPES
APP_Z80_SRCS_RAYCAST += src/apps/games/raycast/actor_shape_tables.c
endif
ifeq ($(RAYCAST_Z80_ROWS),on)
APP_Z80_OPT_RAYCAST += -DRC_COLUMN_ROWS -Ca-DRC_COLUMN_ROWS_NATIVE
else ifeq ($(RAYCAST_Z80_ROWS),c)
APP_Z80_OPT_RAYCAST += -DRC_COLUMN_ROWS
APP_Z80_SRCS_RAYCAST += src/apps/games/raycast/column_rows.c
endif
RAYCAST_Z80_RECIP_TABLE ?= on
ifeq ($(RAYCAST_Z80_RECIP_TABLE),on)
APP_Z80_OPT_RAYCAST += -DRC_RECIP_TABLE -Ca-DRC_RECIP_TABLE
APP_Z80_SRCS_RAYCAST += src/apps/games/raycast/reciprocal_table.c
endif
RAYCAST_Z80_CAST_LOCAL ?= on
RAYCAST_Z80_CAST_ARGS ?= stream
ifeq ($(RAYCAST_Z80_CAST_ARGS),stream)
ifneq ($(RAYCAST_Z80_CAST_LOCAL),on)
$(error Streaming cast arguments require local map storage)
endif
APP_Z80_OPT_RAYCAST += -Ca-DRC_CAST_ARGS_STREAM
endif
ifeq ($(RAYCAST_Z80_CAST_LOCAL),on)
APP_Z80_OPT_RAYCAST += -DRC_CAST_LOCAL -Ca-DRC_CAST_LOCAL
endif
RAYCAST_Z80_SEAM_SPLIT ?= on
ifeq ($(RAYCAST_Z80_SEAM_SPLIT),on)
APP_Z80_OPT_RAYCAST += -DRC_SEAM_SPLIT -Ca-DRC_SEAM_SPLIT
endif
ifeq ($(RAYCAST_Z80_ARITHMETIC),native)
APP_Z80_SRCS_RAYCAST += src/platform/z80/app/raycast_arithmetic_z80.asm
else
APP_Z80_SRCS_RAYCAST += src/apps/games/raycast/arithmetic.c
endif
RAYCAST_WALL ?= native
ifeq ($(RAYCAST_WALL),native)
APP_6502_SRCS_RAYCAST += src/platform/6502/app/raycast_wall_6502.s
APP_Z80_SRCS_RAYCAST += src/platform/z80/app/raycast_wall_z80.asm
else
APP_6502_SRCS_RAYCAST += src/apps/games/raycast/wall.c
APP_Z80_SRCS_RAYCAST += src/apps/games/raycast/wall.c
endif
RAYCAST_ADDRESS ?= native
APP_SRCS_RAYCAST += src/apps/games/raycast/columns.c
APP_SRCS_RAYCAST += src/apps/games/raycast/render_mode.c
APP_6502_SRCS_RAYCAST += src/platform/6502/app/raycast_even_fill_6502.s
APP_Z80_SRCS_RAYCAST += src/platform/z80/app/raycast_fill_z80.asm
ifneq ($(RAYCAST_ADDRESS),native)
APP_SRCS_RAYCAST += src/apps/common/app_platform_vera_address.c
endif
APP_SRCS_RAYCAST += src/apps/games/raycast/render_order.c
APP_DEFS_RAYCAST += -DRC_ORDER_NATIVE_6502
APP_6502_SRCS_RAYCAST += src/platform/6502/app/raycast_order_6502.s
RAYCAST_Z80_ORDER ?= native
ifeq ($(RAYCAST_Z80_ORDER),native)
APP_Z80_OPT_RAYCAST += -DRC_ORDER_NATIVE_Z80 -Ca-DRC_ORDER_NATIVE_Z80
RAYCAST_Z80_RENDER_SUPPORT = on
endif
RAYCAST_COLUMNS ?= paired
RAYCAST_Z80_STREAM ?= outi
ifeq ($(RAYCAST_Z80_STREAM),outi)
ifneq ($(RAYCAST_COLUMNS),paired)
$(error OUTI stream requires paired columns)
endif
APP_Z80_OPT_RAYCAST += -Ca-DRC_COLUMN_OUTI
endif
RAYCAST_Z80_SETUP ?= packet
RAYCAST_Z80_HEIGHT ?= native
RAYCAST_Z80_RATIO ?= native
RAYCAST_Z80_PAGE_COLUMN ?= on
ifeq ($(RAYCAST_Z80_PAGE_COLUMN),on)
RAYCAST_Z80_ENGINE_OPTIONS += -PageColumn
endif
ifeq ($(RAYCAST_Z80_RATIO),native)
APP_Z80_OPT_RAYCAST += -DRC_RATIO_NATIVE
APP_Z80_SRCS_RAYCAST += src/platform/z80/app/raycast_ratio_z80.asm
endif
ifneq ($(RAYCAST_Z80_HEIGHT),reference)
APP_Z80_OPT_RAYCAST += -DRC_WALL_HEIGHT
ifeq ($(RAYCAST_Z80_HEIGHT),native)
APP_Z80_SRCS_RAYCAST += src/platform/z80/app/raycast_height_z80.asm
else
APP_Z80_SRCS_RAYCAST += src/apps/games/raycast/wall_height.c
ifeq ($(RAYCAST_Z80_HEIGHT),memo)
APP_Z80_OPT_RAYCAST += -DRC_HEIGHT_MEMO
endif
endif
endif
RAYCAST_Z80_PACING ?= queue
RAYCAST_INPUT_FILTER ?= on
ifeq ($(RAYCAST_INPUT_FILTER),on)
APP_DEFS_RAYCAST += -DRC_INPUT_FILTER
endif
RAYCAST_LATE_ACTIONS ?= on
ifeq ($(RAYCAST_LATE_ACTIONS),on)
APP_DEFS_RAYCAST += -DRC_LATE_ACTIONS
endif
# Shared algorithm, independently selected after each CPU's memory/timing gate.
RAYCAST_WALL_CACHE ?= auto
RAYCAST_WALL_CACHE_KERNEL ?= auto
RAYCAST_6502_WALL_CACHE_KERNEL ?= $(if $(filter auto,$(RAYCAST_WALL_CACHE_KERNEL)),$(if $(filter native,$(RAYCAST_WALL)),native,c),$(RAYCAST_WALL_CACHE_KERNEL))
RAYCAST_Z80_WALL_CACHE_KERNEL ?= $(if $(filter auto,$(RAYCAST_WALL_CACHE_KERNEL)),renderer,$(RAYCAST_WALL_CACHE_KERNEL))
RAYCAST_6502_WALL_CACHE ?= $(if $(filter auto,$(RAYCAST_WALL_CACHE)),on,$(RAYCAST_WALL_CACHE))
RAYCAST_Z80_WALL_CACHE ?= $(if $(filter auto,$(RAYCAST_WALL_CACHE)),on,$(RAYCAST_WALL_CACHE))
ifeq ($(RAYCAST_6502_WALL_CACHE),on)
APP_6502_OPT_RAYCAST += -DRC_WALL_CACHE --asm-define RC_WALL_CACHE
ifneq ($(RAYCAST_6502_WALL_CACHE_KERNEL),renderer)
APP_6502_OPT_RAYCAST += -DRC_WALL_CACHE_LEAF
ifeq ($(RAYCAST_6502_WALL_CACHE_KERNEL),native)
ifneq ($(RAYCAST_WALL),native)
$(error Native wall cache requires the native wall backend)
endif
APP_6502_OPT_RAYCAST += --asm-define RC_WALL_CACHE_NATIVE
else
APP_6502_SRCS_RAYCAST += src/apps/games/raycast/wall_cache.c
endif
endif
endif
ifeq ($(RAYCAST_Z80_WALL_CACHE),on)
APP_Z80_OPT_RAYCAST += -DRC_WALL_CACHE -Ca-DRC_WALL_CACHE
ifneq ($(RAYCAST_Z80_WALL_CACHE_KERNEL),renderer)
APP_Z80_OPT_RAYCAST += -DRC_WALL_CACHE_LEAF
ifeq ($(RAYCAST_Z80_WALL_CACHE_KERNEL),native)
ifneq ($(RAYCAST_WALL),native)
$(error Native wall cache requires the native wall backend)
endif
APP_Z80_OPT_RAYCAST += -Ca-DRC_WALL_CACHE_NATIVE
else
APP_Z80_SRCS_RAYCAST += src/apps/games/raycast/wall_cache.c
endif
endif
endif
ifeq ($(RAYCAST_Z80_PACING),queue)
APP_Z80_OPT_RAYCAST += -DRC_READY_COMMANDS
endif
ifeq ($(RAYCAST_Z80_SETUP),packet)
APP_Z80_OPT_RAYCAST += -DRC_COLUMN_REGS8
APP_Z80_SRCS_RAYCAST += src/platform/z80/common/vera_regs8_z80.asm
endif
ifeq ($(RAYCAST_COLUMNS),paired)
APP_DEFS_RAYCAST += -DRC_PAIRED_COLUMNS
APP_6502_SRCS_RAYCAST += src/platform/6502/app/raycast_columns_6502.s
APP_Z80_SRCS_RAYCAST += src/platform/z80/app/raycast_columns_z80.asm
endif
RAYCAST_FOREGROUND ?= native
RAYCAST_Z80_FOREGROUND_SKIP ?= on
ifeq ($(RAYCAST_Z80_FOREGROUND_SKIP),on)
APP_Z80_OPT_RAYCAST += -Ca-DRC_FOREGROUND_SKIP
endif
ifeq ($(RAYCAST_FOREGROUND),native)
APP_6502_SRCS_RAYCAST += src/platform/6502/app/raycast_foreground_6502.s
APP_Z80_SRCS_RAYCAST += src/platform/z80/app/raycast_foreground_z80.asm
APP_Z80_SRCS_RAYCAST += src/apps/games/raycast/foreground_coverage.c
RAYCAST_Z80_COVERAGE ?= native
RAYCAST_Z80_WALL_PAIR ?= $(if $(filter on,$(RAYCAST_Z80_WALL_CACHE)),off,on)
RAYCAST_Z80_PAIR_TAG ?= native
RAYCAST_Z80_PAIR_OVERPAINT ?= on
RAYCAST_Z80_STATIC_COLUMN ?= on
ifeq ($(RAYCAST_Z80_STATIC_COLUMN),on)
APP_Z80_OPT_RAYCAST += -DRC_RENDER_STATIC_COLUMN
endif
ifeq ($(RAYCAST_Z80_WALL_PAIR),on)
APP_Z80_OPT_RAYCAST += -DRC_WALL_PAIR
ifeq ($(RAYCAST_Z80_PAIR_OVERPAINT),on)
APP_Z80_OPT_RAYCAST += -DRC_WALL_PAIR_OVERPAINT -Ca-DRC_WALL_PAIR_OVERPAINT
endif
ifneq ($(RAYCAST_Z80_PAIR_TAG),inline)
APP_Z80_OPT_RAYCAST += -DRC_WALL_PAIR_LEAF
ifeq ($(RAYCAST_Z80_PAIR_TAG),native)
APP_Z80_OPT_RAYCAST += -Ca-DRC_WALL_PAIR_LEAF
RAYCAST_Z80_RENDER_SUPPORT = on
else
APP_Z80_SRCS_RAYCAST += src/apps/games/raycast/wall_pair.c
endif
endif
endif
ifeq ($(RAYCAST_Z80_COVERAGE),native)
APP_Z80_OPT_RAYCAST += -DRC_COVERAGE_NATIVE -Ca-DRC_COVERAGE_NATIVE
RAYCAST_Z80_RENDER_SUPPORT = on
endif
APP_Z80_OPT_RAYCAST += -DRC_FOREGROUND_COVERAGE
else
APP_SRCS_RAYCAST += src/apps/games/raycast/foreground.c
endif
ifeq ($(RAYCAST_Z80_RENDER_SUPPORT),on)
APP_Z80_SRCS_RAYCAST += src/platform/z80/app/raycast_render_support_z80.asm
endif
ifeq ($(RAYCAST_ADDRESS),native)
APP_DEFS_RAYCAST += -DAPP_VERA_NATIVE_ADDRESS
APP_6502_SRCS_RAYCAST += src/platform/6502/common/vera_address_6502.s
APP_Z80_SRCS_RAYCAST += src/platform/z80/common/vera_address_z80.asm
endif
APP_SRCS_BRICKRUN = src/apps/common/app_game_settings.c src/apps/common/app_game_settings_load.c src/apps/common/app_settings_packet.c src/apps/common/app_settings_read.c src/apps/games/brickrun/brickrun.c src/apps/games/brickrun/model.c src/apps/games/brickrun/motion.c src/apps/games/brickrun/render.c src/apps/common/app_bitmap.c src/apps/common/app_platform_vera_span.c src/apps/common/app_platform_vera_fill.c src/apps/common/app_bitmap_text.c src/apps/common/app_input_state.c src/apps/common/app_input_actions.c src/apps/common/app_frame_next.c src/apps/common/app_psg_effect.c src/apps/common/app_graphics_session.c src/apps/common/app_vera_audio.c src/apps/common/app_vera_gfx.c src/apps/common/app_vera_transfer.c src/apps/common/app_vera_sprite.c src/apps/common/app_vera_sprite_move.c src/apps/common/app_platform_vera.c src/apps/common/app_control.c

APP_SRCS_SFXDEMO = src/apps/common/app_game_settings.c src/apps/common/app_settings_packet.c src/apps/common/app_settings_value.c src/apps/common/app_settings_read.c src/apps/common/app_settings_load.c src/apps/games/sfxdemo.c src/apps/common/app_psg_effect.c src/apps/common/app_psg_presets.c src/apps/common/app_frame.c src/apps/common/app_vera_audio.c src/apps/common/app_vera_transfer.c src/apps/common/app_platform_vera.c src/apps/common/app_control.c

APP_SRCS_MODPLAY = src/apps/common/app_file_picker.c src/apps/common/app_aux_overlay.c src/apps/common/app_resource_transfer.c src/apps/common/app_resource.c src/apps/common/app_resource_file.c src/apps/common/app_resource_position.c src/apps/utils/modplay.c src/apps/utils/app_mod.c src/apps/utils/app_mod_fx.c src/apps/utils/app_mod_ui.c src/apps/utils/app_mod_prepare.c src/apps/utils/app_pcm_mix.c src/apps/utils/app_pcm.c src/apps/common/app_platform_vera.c src/apps/common/app_control.c src/apps/common/app_frame_next.c
# zsdcc's SO3 peephole pass recurses/crashes for this mixer's cache loop; SO2
# preserves the same C implementation and is measured/tested for this app.
# MODPLAY keeps the bank-transfer workspace first in initialized DATA; its
# associated rocode_crt_common strings must remain before fixed BSS.
APP_6502_SRCS_MODPLAY = src/platform/6502/app/pcm_mix_span_6502.s src/platform/6502/app/pcm_planar_6502.s
APP_Z80_SRCS_MODPLAY = src/platform/z80/app/pcm_mix_span_z80.asm src/platform/z80/app/pcm_planar_z80.asm src/platform/z80/app/modplay_state.c
APP_DEFS_MODPLAY = -DAPP_PICKER_AUX_ONLY -DAPP_PCM_EXTERNAL_LEVELS -DAPP_MOD_PREPARE_SHIFT=1 -DAPP_PCM_CHANNELS=2

APP_SRCS_TEXTDEMO = src/apps/games/textdemo.c src/apps/common/app_bitmap_text.c src/apps/common/app_bitmap.c src/apps/common/app_platform_vera_fill.c \
	src/apps/common/app_graphics_session.c src/apps/common/app_vera_audio.c \
	src/apps/common/app_vera_gfx.c src/apps/common/app_vera_transfer.c src/apps/common/app_vera_sprite.c src/apps/common/app_platform_vera.c

APP_CONTROL_APPS = INPUT GAME TEXTDEMO BANK VERA BENCH COPY MOVE TYPE HEXDUMP CRC32
$(foreach app,$(APP_CONTROL_APPS),$(eval APP_SRCS_$(app) += src/apps/common/app_control.c))

APP_Z80_FAST_SD_READ_APPS = SD ECHO LABEL TOUCH DEL REN MKDIR RMDIR COPY MOVE ATTRIB BENCH SDRECV
APP_Z80_FAST_SD_WRITE_APPS = ECHO LABEL TOUCH DEL REN MKDIR RMDIR COPY MOVE ATTRIB SDRECV
$(foreach app,$(APP_Z80_FAST_SD_READ_APPS),$(eval APP_Z80_SRCS_$(app) += $(Z80_VERA_SD_FAST_READ_SRC)))
$(foreach app,$(APP_Z80_FAST_SD_WRITE_APPS),$(eval APP_Z80_SRCS_$(app) += $(Z80_VERA_SD_FAST_WRITE_SRC)))
APP_6502_FAST_SD_READ_APPS = SD ECHO LABEL TOUCH DEL REN MKDIR RMDIR COPY MOVE ATTRIB BENCH SDRECV
APP_6502_FAST_SD_WRITE_APPS = ECHO LABEL TOUCH DEL REN MKDIR RMDIR COPY MOVE ATTRIB SDRECV
$(foreach app,$(APP_6502_FAST_SD_READ_APPS),$(eval APP_6502_SRCS_$(app) += $(MOS6502_VERA_SD_FAST_READ_SRC)))
$(foreach app,$(APP_6502_FAST_SD_WRITE_APPS),$(eval APP_6502_SRCS_$(app) += $(MOS6502_VERA_SD_FAST_WRITE_SRC)))

ifeq ($(OS),Windows_NT)     # is Windows_NT on XP, 2000, 7, Vista, 10...
    CL65_6502 := scripts\build\invoke_cl65_6502.cmd
    CL65_ROM_6502 := scripts\build\invoke_cl65_rom_6502.cmd
    MKDIR := $(PS) -Command New-Item -ItemType Directory -Force -Path
    MKDIR_QUIET := > NUL
    CLEAN_OUT_6502 := $(PS) -Command "Remove-Item -Recurse -Force -ErrorAction SilentlyContinue -LiteralPath '$(OUT6502)','$(ROM6502)'; New-Item -ItemType Directory -Force -Path '$(OUT6502)' | Out-Null; New-Item -ItemType Directory -Force -Path '$(ROM6502)' | Out-Null"
    CLEAN_STRAY_6502_OBJECTS := $(PS) -Command "Get-ChildItem -Path 'src' -Recurse -Filter '*.o' -File -ErrorAction SilentlyContinue | Remove-Item -Force"
    CLEAN_OUT_Z80 := $(PS) -Command "Remove-Item -Recurse -Force -ErrorAction SilentlyContinue -LiteralPath '$(OUTZ80)','$(ROMZ80)'; New-Item -ItemType Directory -Force -Path '$(OUTZ80)' | Out-Null; New-Item -ItemType Directory -Force -Path '$(ROMZ80)' | Out-Null"
    CLEAN_ALL := $(PS) -Command "Remove-Item -Recurse -Force -ErrorAction SilentlyContinue -LiteralPath '$(OUTDIR)'; New-Item -ItemType Directory -Force -Path '$(OUTDIR)' | Out-Null"
else
    CL65_6502 := $(CL65)
    CL65_ROM_6502 := $(CL65)
    MKDIR := mkdir -p
    MKDIR_QUIET := >/dev/null
    CLEAN_OUT_6502 := rm -rf $(OUT6502) $(ROM6502) && mkdir -p $(OUT6502) $(ROM6502)
    CLEAN_STRAY_6502_OBJECTS := find src -name '*.o' -type f -delete
    CLEAN_OUT_Z80 := rm -rf $(OUTZ80) $(ROMZ80) && mkdir -p $(OUTZ80) $(ROMZ80)
    CLEAN_ALL := rm -rf $(OUTDIR) && mkdir -p $(OUTDIR)
endif

APP_STAGE_FLAGS = -OsApps "$(APP_OS_COMS)" -UtilsApps "$(APP_UTILS_COMS)" -GameApps "$(APP_GAME_COMS)" -DiagApps "$(APP_DIAG_COMS)" -SkipImageUpdate
COPY_SD_6502 = $(PS_SCRIPT) scripts/build/stage_apps.ps1 -Machine 6502 -OutputRoot "$(OUTDIR)" $(APP_STAGE_FLAGS)
COPY_SD_Z80 = $(PS_SCRIPT) scripts/build/stage_apps.ps1 -Machine z80 -OutputRoot "$(OUTDIR)" $(APP_STAGE_FLAGS)

all: 6502 z80

.PHONY: help test test_tools emulator test_emulator
help:
	@echo Build: make 6502, make z80, make attiny_input_adapter
	@echo Test: make test, make test_input, make test_media, make test_basic, make test_vi, make test_control, make test_fat, make test_psg, make test_brickrun, make test_raycast, make test_mod, make test_game_settings
	@echo Emulator: make emulator, make test_emulator
	@echo Inspect: make validate, make size
	@echo Organize auxiliary output: make organize_output
	@echo Clean generated files: make clean
	@echo See GETTING_STARTED.md for setup and optional hardware programming.

# Keep these sequential: guest compilers can leave temporary files beside sources.
test:
	$(MAKE) test_input
	$(MAKE) test_media
	$(MAKE) test_basic
	$(MAKE) test_control
	$(MAKE) test_fat
	$(MAKE) test_psg
	$(MAKE) test_tools
	$(MAKE) test_brickrun
	$(MAKE) test_raycast
	$(MAKE) test_mod
	$(MAKE) test_game_settings

test_tools:
	$(PS_SCRIPT) tests/tools/test_script_layout.ps1
	$(PS_SCRIPT) tests/tools/test_app_staging.ps1
	$(PS_SCRIPT) tests/tools/test_emulator_sd.ps1
	$(PS_SCRIPT) tests/tools/test_output_layout.ps1
	$(PS_SCRIPT) tests/tools/test_source_headers.ps1
	$(PS_SCRIPT) scripts/test/test_sd_upload.ps1 -HostOnly

ifeq ($(OS),Windows_NT)
emulator:
	$(PS_SCRIPT) emulator/build.ps1

test_emulator:
	$(PS_SCRIPT) emulator/build.ps1 -Test
else
emulator:
	sh emulator/build.sh

test_emulator:
	sh emulator/build.sh --test
endif

system: directories apps_6502 apps_z80

6502: clean_6502
	$(MAKE) 6502_build

z80: clean_z80
	$(MAKE) -j$(Z80_JOBS) z80_build

6502_build: rom_6502 apps_6502
	$(MAKE) validate_6502

z80_build: rom_z80 apps_z80
	$(MAKE) validate_z80

size: size_6502 size_z80

validate: validate_6502 validate_z80

.PHONY: test_control test_basic test_input test_media test_vi test_edit test_compiler_paths
.PHONY: test_file_picker
test_file_picker:
	$(PS_SCRIPT) scripts/test/test_file_picker.ps1

test_compiler_paths:
	$(PS_SCRIPT) scripts/test/test_compiler_paths.ps1 -ToolRoot "$(TOOLROOT)"
.PHONY: test_editor_surface
test_editor_surface:
	$(PS_SCRIPT) scripts/test/test_portable_fixture.ps1 -Name editor-surface -Sources tests/editor/surface_test.c -SymbolPrefix surface_test -Z80Define SURFACE_Z80_TEST -Z80LoadAddress 512 -MaxCycles 10000000 -MaxCycles6502 10000000
test_edit: test_editor_surface
	$(PS_SCRIPT) scripts/test/test_edit_guest.ps1

test_vi:
	$(PS_SCRIPT) scripts/test/test_vi.ps1 -ToolRoot "$(TOOLROOT)" -Guest
test_media:
	$(PS_SCRIPT) scripts/test/test_media.ps1 -ToolRoot "$(TOOLROOT)"

.PHONY: test_input_preferences
test_input_preferences:
	$(PS_SCRIPT) scripts/test/test_input_preferences.ps1 -ToolRoot "$(TOOLROOT)"

test_input: test_input_preferences
	$(PS_SCRIPT) scripts/test/test_input.ps1 -ToolRoot "$(TOOLROOT)"

test_basic:
	$(PS_SCRIPT) scripts/test/test_basic.ps1 -ToolRoot "$(TOOLROOT)"

test_control:
	$(PS_SCRIPT) scripts/test/test_control.ps1 -ToolRoot "$(TOOLROOT)"

.PHONY: test_psg
test_psg:
	$(PS_SCRIPT) scripts/test/test_psg.ps1 -ToolRoot "$(TOOLROOT)"

.PHONY: test_fat
test_fat:
	$(PS_SCRIPT) scripts/test/test_fat.ps1 -ToolRoot "$(TOOLROOT)"

size_6502:
	$(PS_SCRIPT) scripts/validation/report_sizes.ps1 -Platform 6502 -OutDir $(OUTDIR) -SysLoad6502 $(SYS_LOAD_ADDR_6502) -ResidentLoad6502 $(RESIDENT_LOAD_ADDR_6502) -AppComs "$(APP_COMS)"

size_z80:
	$(PS_SCRIPT) scripts/validation/report_sizes.ps1 -Platform z80 -OutDir $(OUTDIR) -SysLoadZ80 $(SYS_LOAD_ADDR_Z80) -SysOrgZ80 $(SYS_LOAD_ORG_Z80) -AppComs "$(APP_COMS)"

validate_6502:
	$(PS_SCRIPT) scripts/validation/validate_memory.ps1 -Platform 6502 -OutDir $(OUTDIR) -StageLoad6502 $(SYS_LOAD_ADDR_6502) -ResidentLoad6502 $(RESIDENT_LOAD_ADDR_6502) -AppComs "$(APP_COMS)"

validate_z80:
	$(PS_SCRIPT) scripts/validation/validate_memory.ps1 -Platform z80 -OutDir $(OUTDIR) -StageLoadZ80 $(SYS_LOAD_ADDR_Z80) -SystemOrgZ80 $(SYS_LOAD_ORG_Z80) -AppComs "$(APP_COMS)"

.PHONY: all system 6502 z80 6502_build z80_build size size_6502 size_z80 validate validate_6502 validate_z80 directories clean_6502 clean_z80 rom_6502 rom_z80 stage0_6502 stage0_z80 system_6502 system_z80 apps_6502 apps_z80 attiny_input_adapter attiny_input_adapter_program install clean $(addprefix app_6502_,$(APP_NAMES)) $(addprefix app_z80_,$(APP_NAMES))

.PHONY: organize_output
organize_output:
	$(PS_SCRIPT) scripts/utils/organize_output.ps1 -OutputRoot "$(OUTDIR)"

directories: ${OUTDIR} ${OUT6502} ${OUTZ80} ${OUTATTINY} ${ROMDIR} ${ROM6502} ${ROMZ80} ${SDDIR} ${SD6502} ${SDZ80} ${LOGDIR} ${EXPERIMENTDIR}

${OUTDIR}:
	${MKDIR} ${OUTDIR} ${MKDIR_QUIET}

${LOGDIR}: ${OUTDIR}
	${MKDIR} ${LOGDIR} ${MKDIR_QUIET}

${EXPERIMENTDIR}: ${OUTDIR}
	${MKDIR} ${EXPERIMENTDIR} ${MKDIR_QUIET}

${OUT6502}: ${OUTDIR}
	${MKDIR} ${OUT6502} ${MKDIR_QUIET}

${OUTZ80}: ${OUTDIR}
	${MKDIR} ${OUTZ80} ${MKDIR_QUIET}

${OUTATTINY}: ${OUTDIR}
	${MKDIR} ${OUTATTINY} ${MKDIR_QUIET}

${ROMDIR}: ${OUTDIR}
	${MKDIR} ${ROMDIR} ${MKDIR_QUIET}

${ROM6502}: ${ROMDIR}
	${MKDIR} ${ROM6502} ${MKDIR_QUIET}

${ROMZ80}: ${ROMDIR}
	${MKDIR} ${ROMZ80} ${MKDIR_QUIET}

${SDDIR}: ${OUTDIR}
	${MKDIR} ${SDDIR} ${MKDIR_QUIET}

${SD6502}: ${SDDIR}
	${MKDIR} ${SD6502} ${MKDIR_QUIET}

${SDZ80}: ${SDDIR}
	${MKDIR} ${SDZ80} ${MKDIR_QUIET}

clean_6502: ${OUTDIR}
	$(CLEAN_OUT_6502)
	$(CLEAN_STRAY_6502_OBJECTS)

clean_z80: ${OUTDIR}
	$(CLEAN_OUT_Z80)

rom_6502: directories
	$(CL65_ROM_6502) --cpu 65C02 -t none \
		$(CL65_OPT_FLAGS) \
		-D _6502 \
		$(DEBUG_DEFS) \
		-D JRE8BOS_ROM \
		-D BOOT_STAGE_LOAD_ADDR=$(SYS_LOAD_ADDR_6502) \
		-D BOOT_RESIDENT_LOAD_ADDR=$(RESIDENT_LOAD_ADDR_6502) \
		-I src/include \
		src/rom/main.c src/console.c src/rom/commands.c src/sys/sys_parse.c \
		src/drivers/driver_16550.c \
		src/drivers/driver_vera_text.c src/drivers/font_cp437.c \
		src/drivers/driver_vera_sd.c src/drivers/block_device.c src/drivers/fat_read.c src/drivers/fat_legacy_lookup.c \
		src/platform/6502/common/platform_6502.c \
		$(MOS6502_VERA_SD_FAST_READ_SRC) \
		src/platform/6502/rom/boot_services_vectors.s \
		src/platform/6502/rom/runtime/interupt.s src/platform/6502/rom/runtime/vectors.s src/platform/6502/rom/runtime/wait.s src/platform/6502/rom/runtime/sbc.lib \
		src/platform/6502/common/run_program.s \
		-C src/platform/6502/rom/rom.cfg \
		-l $(ROM6502)/rom.lst \
		-m $(ROM6502)/rom.map \
		-o $(ROM6502)/rom_burn.bin

system_6502: directories
	$(CL65_6502) --cpu 65C02 -t none \
		$(CL65_OPT_FLAGS) \
		-D _6502 \
		$(DEBUG_DEFS) \
		-D JRE8BOS_SYSTEM \
		-D JRE8BOS_NATIVE_STRINGS \
		-D MEMORY_FULL_RAM_CONTROL_ADDR=$(MEMORY_FULL_RAM_CONTROL_ADDR_6502) \
		-D MEMORY_HIGH_BSS_ADDR=$(MEMORY_HIGH_BSS_ADDR_SYS_6502) \
		-D MEMORY_HIGH_BSS_SIZE=$(MEMORY_HIGH_BSS_SIZE_SYS_6502) \
		-I src/include \
		src/platform/6502/sys/system_image_start.s \
		src/platform/6502/sys/os_call_entry.s \
		src/platform/6502/sys/memory_bank_6502.s \
		src/platform/6502/sys/sys_string_6502.s \
		src/sys/system_main.c src/sys/os_services.c src/console.c src/sys/sys_input.c src/sys/sys_input_preferences.c src/sys/memory_control.c \
		src/sys/sys_string.c src/sys/sys_path.c src/sys/sys_parse.c src/sys/commands.c \
		src/drivers/driver_16550.c \
		src/drivers/driver_input_adapter.c \
		src/drivers/driver_vera_text.c \
		src/drivers/driver_vera_sd.c \
		src/drivers/block_device.c \
		src/drivers/fat_read.c \
		src/platform/6502/common/platform_6502.c \
		$(MOS6502_VERA_SD_FAST_READ_SRC) \
		src/platform/6502/common/run_program.s \
		-C src/platform/6502/sys/system_image.cfg \
		-l $(OUT6502)/sys.lst \
		-m $(OUT6502)/sys.map \
		-o $(OUT6502)/system.bin
	$(PS) -Command "$$max=0xFE00-$(RESIDENT_LOAD_ADDR_6502); $$len=(Get-Item '$(OUT6502)/system.bin').Length; if ($$len -gt $$max) { Write-Error ('6502 SYSTEM.BIN too large for resident window: {0} bytes, max {1}' -f $$len,$$max); exit 1 }"

stage0_6502: directories
	$(CL65_6502) --cpu 65C02 -t none \
		$(CL65_OPT_FLAGS) \
		-D _6502 \
		$(DEBUG_DEFS) \
		-D JRE8BOS_STAGE0 \
		-D MEMORY_FULL_RAM_CONTROL_ADDR=$(MEMORY_FULL_RAM_CONTROL_ADDR_6502) \
		-D MEMORY_HIGH_BSS_ADDR=$(MEMORY_HIGH_BSS_ADDR_STAGE0_6502) \
		-D MEMORY_HIGH_BSS_SIZE=$(MEMORY_HIGH_BSS_SIZE_STAGE0_6502) \
		-I src/include \
		src/platform/6502/stage0/stage0_start.s \
		src/stage0/stage0_main.c src/stage0/stage0_memory_control.c \
		src/drivers/driver_16550.c \
		src/drivers/driver_vera_sd.c src/drivers/block_device.c \
		src/platform/6502/common/platform_6502.c \
		$(MOS6502_VERA_SD_FAST_READ_SRC) \
		-C src/platform/6502/stage0/stage0.cfg \
		-l $(OUT6502)/stage0.lst \
		-m $(OUT6502)/stage0.map \
		-o $(OUT6502)/stage0.bin

apps_6502: stage0_6502 $(addprefix app_6502_,$(APP_NAMES)) ${SD6502}
	$(COPY_SD_6502)
	$(PS) -Command "Copy-Item -LiteralPath '$(OUT6502)/BASIC.OVL','$(OUT6502)/BASICIO.OVL','$(OUT6502)/BASICSTR.OVL','$(OUT6502)/BASICMEM.OVL','$(OUT6502)/BASICCTL.OVL','$(OUT6502)/BASICDEV.OVL','$(OUT6502)/BASICFIL.OVL','$(OUT6502)/BASICEXT.OVL','$(OUT6502)/BASICRTC.OVL','$(OUT6502)/BASICNUM.OVL','$(OUT6502)/FWRITE.OVL','$(OUT6502)/VI.OVL','$(OUT6502)/ELIB.OVL','$(OUT6502)/EDIT.OVL','$(OUT6502)/EDIALOG.OVL','$(OUT6502)/EPROMPT.OVL','$(OUT6502)/FPICK.OVL','$(OUT6502)/PCMGAIN.OVL' -Destination '$(SD6502)/OS'"
	$(PS_SCRIPT) scripts/build/generate_game_assets.ps1 -Destination $(SD6502)/GAMES
	$(PS) -Command "Copy-Item -LiteralPath '$(OUT6502)/RAYENG.OVL','$(OUT6502)/RAYMENU.OVL' -Destination '$(SD6502)/GAMES'"
	$(PS_SCRIPT) scripts/build/stage_game_settings.ps1 -Machine 6502 -OutDir $(OUTDIR) -SkipImageUpdate
	$(PS_SCRIPT) scripts/build/stage_basic.ps1 -CardRoot "$(SD6502)"
	$(PS_SCRIPT) scripts/build/update_emulator_sd.ps1 -Machine 6502 -OutputRoot $(OUTDIR)
	$(PS_SCRIPT) scripts/validation/report_sizes.ps1 -Platform 6502 -OutDir $(OUTDIR) -SysLoad6502 $(SYS_LOAD_ADDR_6502) -ResidentLoad6502 $(RESIDENT_LOAD_ADDR_6502) -AppComs "$(APP_COMS)"

define APP_6502_RULE
app_6502_$(1): system_6502
	$(CL65_6502) --cpu 65C02 -t none \
		$$(or $$(APP_6502_OPT_$(1)),$(CL65_OPT_FLAGS)) \
		-D _6502 \
		$(DEBUG_DEFS) \
		-D JRE8BOS_APP \
		-I src/include \
		-I src/apps/common \
		src/platform/6502/app/transient_start.s \
		src/platform/6502/app/app_syscall.s $$(APP_DEFS_$(1)) $$(APP_6502_SRCS_$(1)) $$(APP_SRCS_$(1)) \
		-C src/platform/6502/app/transient.cfg \
		-l $(OUT6502)/$(1).lst \
		-m $(OUT6502)/$(1).map -vm \
		-o $(OUT6502)/$(1).COM
endef

$(foreach app,$(filter-out BASIC VI EDIT GAMECFG,$(APP_NAMES)),$(eval $(call APP_6502_RULE,$(app))))
$(eval $(call APP_6502_RULE,RAYBENCH))
$(eval $(call APP_6502_RULE,RAYBNCH2))

app_6502_EDIT: app_6502_VI
	$(PS_SCRIPT) scripts/build/build_editor.ps1 -Frontend EDIT -Machine 6502 -ToolRoot "$(TOOLROOT)" -OutDir "$(OUTDIR)"

app_6502_VI: system_6502
	$(PS_SCRIPT) scripts/build/build_vi.ps1 -Machine 6502 -ToolRoot "$(TOOLROOT)" -OutDir "$(OUTDIR)"

app_6502_BASIC: system_6502
	$(PS_SCRIPT) scripts/build/build_basic.ps1 -Machine 6502 -ToolRoot "$(TOOLROOT)" -OutDir "$(OUTDIR)"

rom_z80: directories
	$(Z88DK) +z80 --no-crt \
		$(Z88DK_OPT_FLAGS) \
		-D_Z80 \
		$(DEBUG_DEFS) \
		-DJRE8BOS_ROM \
		-DBOOT_STAGE_LOAD_ADDR=$(SYS_LOAD_ADDR_Z80) \
		-DBOOT_RESIDENT_LOAD_ADDR=$(RESIDENT_LOAD_ADDR_Z80) \
		-DBOOT_HANDOFF_PARAM_ADDR=$(BOOT_HANDOFF_PARAM_ADDR_Z80) \
		-DBOOT_HANDOFF_SECTOR_LIST_ADDR=$(BOOT_HANDOFF_SECTOR_LIST_ADDR_Z80) \
		-Isrc/include \
		src/platform/z80/rom/memory_z80.asm \
		src/rom/main.c src/console.c src/rom/commands.c src/sys/sys_parse.c \
		src/drivers/driver_16550.c \
		src/drivers/driver_vera_text.c src/drivers/font_cp437.c \
		src/drivers/driver_vera_sd.c src/drivers/block_device.c src/drivers/fat_read.c src/drivers/fat_legacy_lookup.c \
		src/platform/z80/rom/boot_services_vectors.asm \
		src/platform/z80/common/platform_z80.c \
		src/platform/z80/rom/system_z80.asm \
		src/platform/z80/common/io_z80.asm src/platform/z80/common/input_adapter_z80.asm $(Z80_VERA_SD_FAST_READ_SRC) \
		-bn $(ROMZ80)/rom.bin \
		-create-app -m -Cz--romsize=32768 
	$(PS) -Command "$$rom=[IO.File]::ReadAllBytes('$(ROMZ80)/rom.rom'); $$vec=[IO.File]::ReadAllBytes('$(ROMZ80)/rom_code_bootsvcvec.bin'); [Array]::Copy($$vec,0,$$rom,$(BOOT_SERVICES_ADDR_Z80),$$vec.Length); [IO.File]::WriteAllBytes('$(ROMZ80)/rom_burn.bin',$$rom)"

system_z80: directories
	$(Z88DK) +z80 --no-crt \
		$(Z88DK_OPT_FLAGS) \
		-D_Z80 \
		$(DEBUG_DEFS) \
		-DJRE8BOS_SYSTEM \
		-Isrc/include \
		src/platform/z80/sys/system_image_memory.asm \
		src/platform/z80/sys/system_image_start.asm \
		src/platform/z80/sys/memory_bank_copy_z80.asm \
		src/platform/z80/sys/os_call_entry.asm \
		src/sys/system_main.c src/sys/os_services.c src/console.c src/sys/sys_input.c src/sys/sys_input_preferences.c src/sys/memory_control.c src/sys/sys_string.c src/sys/sys_path.c src/sys/sys_parse.c src/sys/commands.c \
		src/drivers/driver_16550.c \
		src/drivers/driver_input_adapter.c \
		src/drivers/driver_vera_text.c src/drivers/driver_vera_sd.c \
		src/drivers/block_device.c \
		src/drivers/fat_read.c \
		src/platform/z80/common/platform_z80.c \
		src/platform/z80/common/io_z80.asm src/platform/z80/common/input_adapter_z80.asm $(Z80_VERA_SD_FAST_READ_SRC) \
		-bn $(OUTZ80)/system.bin \
		-m -zorg=$(SYS_LOAD_ORG_Z80)
	$(PS) -Command "$$max=0xF800-$(RESIDENT_LOAD_ADDR_Z80); $$len=(Get-Item '$(OUTZ80)/system.bin').Length; $$rounded=((($$len + 511) -band (-bnot 511))); if ($$rounded -gt $$max) { Write-Error ('Z80 SYSTEM.BIN too large before high state: {0} bytes rounded to {1}, max {2}' -f $$len,$$rounded,$$max); exit 1 }"

stage0_z80: directories
	$(Z88DK) +z80 --no-crt \
		$(Z88DK_OPT_FLAGS) \
		-D_Z80 \
		$(DEBUG_DEFS) \
		-DJRE8BOS_STAGE0 \
		-DBOOT_STAGE_LOAD_ADDR=$(SYS_LOAD_ADDR_Z80) \
		-DBOOT_HANDOFF_PARAM_ADDR=$(BOOT_HANDOFF_PARAM_ADDR_Z80) \
		-DBOOT_HANDOFF_SECTOR_LIST_ADDR=$(BOOT_HANDOFF_SECTOR_LIST_ADDR_Z80) \
		-Isrc/include \
		src/platform/z80/stage0/stage0_memory.asm \
		src/platform/z80/stage0/stage0_start.asm \
		src/stage0/stage0_main.c src/stage0/stage0_memory_control.c \
		src/drivers/driver_16550.c \
		src/drivers/driver_vera_sd.c src/drivers/block_device.c \
		src/platform/z80/common/platform_z80.c \
		src/platform/z80/common/io_z80.asm src/platform/z80/common/input_adapter_z80.asm $(Z80_VERA_SD_FAST_READ_SRC) \
		-bn $(OUTZ80)/stage0.bin \
		-m -zorg=$(SYS_LOAD_ADDR_Z80)
	$(PS) -Command "$$max=0xFC00-$(SYS_LOAD_ADDR_Z80); $$len=(Get-Item '$(OUTZ80)/stage0.bin').Length; if ($$len -gt $$max) { Write-Error ('Z80 STAGE0.BIN too large before stage0 BSS: {0} bytes, max {1}' -f $$len,$$max); exit 1 }"

apps_z80: stage0_z80 $(addprefix app_z80_,$(APP_NAMES)) ${SDZ80}
	$(COPY_SD_Z80)
	$(PS) -Command "Copy-Item -LiteralPath '$(OUTZ80)/BASIC.OVL','$(OUTZ80)/BASICIO.OVL','$(OUTZ80)/BASICSTR.OVL','$(OUTZ80)/BASICMEM.OVL','$(OUTZ80)/BASICCTL.OVL','$(OUTZ80)/BASICDEV.OVL','$(OUTZ80)/BASICFIL.OVL','$(OUTZ80)/BASICEXT.OVL','$(OUTZ80)/BASICRTC.OVL','$(OUTZ80)/BASICNUM.OVL','$(OUTZ80)/FWRITE.OVL','$(OUTZ80)/VI.OVL','$(OUTZ80)/ELIB.OVL','$(OUTZ80)/EDIT.OVL','$(OUTZ80)/EDIALOG.OVL','$(OUTZ80)/EPROMPT.OVL','$(OUTZ80)/FPICK.OVL','$(OUTZ80)/PCMGAIN.OVL' -Destination '$(SDZ80)/OS'"
	$(PS_SCRIPT) scripts/build/generate_game_assets.ps1 -Destination $(SDZ80)/GAMES
	$(PS) -Command "Copy-Item -LiteralPath '$(OUTZ80)/RAYENG.OVL','$(OUTZ80)/RAYMENU.OVL' -Destination '$(SDZ80)/GAMES'"
	$(PS_SCRIPT) scripts/build/stage_game_settings.ps1 -Machine z80 -OutDir $(OUTDIR) -SkipImageUpdate
	$(PS_SCRIPT) scripts/build/stage_basic.ps1 -CardRoot "$(SDZ80)"
	$(PS_SCRIPT) scripts/build/update_emulator_sd.ps1 -Machine z80 -OutputRoot $(OUTDIR)
	$(PS_SCRIPT) scripts/validation/report_sizes.ps1 -Platform z80 -OutDir $(OUTDIR) -SysLoadZ80 $(SYS_LOAD_ADDR_Z80) -SysOrgZ80 $(SYS_LOAD_ORG_Z80) -AppComs "$(APP_COMS)"

define APP_Z80_RULE
app_z80_$(1): system_z80
	$(Z88DK) +z80 --no-crt \
		$$(or $$(APP_Z80_BASE_$(1)),$(Z88DK_OPT_FLAGS)) $$(APP_Z80_OPT_$(1)) $$(APP_DEFS_$(1)) \
		-D_Z80 \
		$(DEBUG_DEFS) \
		-DJRE8BOS_APP \
		-Isrc/include \
		-Isrc/apps/common \
		src/platform/z80/app/transient_memory.asm \
		src/platform/z80/app/transient_start.asm \
		src/platform/z80/app/app_syscall.asm src/platform/z80/common/io_z80.asm $$(APP_Z80_SRCS_$(1)) $$(APP_SRCS_$(1)) \
		-bn $(OUTZ80)/$(1).COM \
		-m -zorg=$(TRANSIENT_LOAD_ORG_Z80)
endef

$(foreach app,$(filter-out BASIC VI EDIT GAMECFG MODPLAY,$(APP_NAMES)),$(eval $(call APP_Z80_RULE,$(app))))
$(eval $(call APP_Z80_RULE,RAYBENCH))
$(eval $(call APP_Z80_RULE,RAYBNCH2))

app_6502_MODPLAY: file_picker_6502

file_picker_6502: directories
	$(PS_SCRIPT) scripts/build/build_file_picker.ps1 -Machine 6502 -ToolRoot "$(TOOLROOT)" -OutDir "$(OUTDIR)"

file_picker_z80: directories
	$(PS_SCRIPT) scripts/build/build_file_picker.ps1 -Machine z80 -ToolRoot "$(TOOLROOT)" -OutDir "$(OUTDIR)"

.PHONY: file_picker_6502 file_picker_z80

app_z80_MODPLAY: system_z80 file_picker_z80
	$(PS_SCRIPT) scripts/build/build_z80_modplay.ps1 -ToolRoot "$(TOOLROOT)" -OutDir "$(OUTDIR)" -Sources "$(APP_SRCS_MODPLAY)" -NativeSources "$(APP_Z80_SRCS_MODPLAY)" -Definitions "$(APP_DEFS_MODPLAY) $(DEBUG_DEFS)"

app_z80_EDIT: app_z80_VI
	$(PS_SCRIPT) scripts/build/build_editor.ps1 -Frontend EDIT -Machine z80 -ToolRoot "$(TOOLROOT)" -OutDir "$(OUTDIR)"

app_z80_VI: system_z80
	$(PS_SCRIPT) scripts/build/build_vi.ps1 -Machine z80 -ToolRoot "$(TOOLROOT)" -OutDir "$(OUTDIR)"

app_z80_BASIC: system_z80
	$(PS_SCRIPT) scripts/build/build_basic.ps1 -Machine z80 -ToolRoot "$(TOOLROOT)" -OutDir "$(OUTDIR)"

attiny_input_adapter: directories
	$(AVR_GCC) -mmcu=$(ATTINY_MCU) $(ATTINY_CFLAGS) -DATTINY_MOUSE_WHEEL=$(ATTINY_MOUSE_WHEEL) \
		-I src/firmware/Input \
		$(ATTINY_INPUT_ADAPTER_SRCS) \
		-o $(OUTATTINY)/$(ATTINY_IMAGE).elf
	$(AVR_OBJCOPY) -O ihex -R .eeprom \
		$(OUTATTINY)/$(ATTINY_IMAGE).elf \
		$(OUTATTINY)/$(ATTINY_IMAGE).hex
	$(AVR_OBJCOPY) -O binary -R .eeprom \
		$(OUTATTINY)/$(ATTINY_IMAGE).elf \
		$(OUTATTINY)/$(ATTINY_IMAGE).bin
	$(AVR_SIZE) $(OUTATTINY)/$(ATTINY_IMAGE).elf
	$(PS) -Command "$$max=$(ATTINY_FLASH_MAX); $$len=(Get-Item '$(OUTATTINY)/$(ATTINY_IMAGE).bin').Length; if ($$len -gt $$max) { Write-Error ('ATtiny input adapter flash image too large: {0} bytes, max {1}' -f $$len,$$max); exit 1 }"

attiny_input_adapter_program: attiny_input_adapter
	$(AVRDUDE) -p $(ATTINY_AVRDUDE_PART) -c $(ATTINY_AVRDUDE_PROGRAMMER) \
		-U flash:w:$(OUTATTINY)/$(ATTINY_IMAGE).hex:i

install:
	$(MINIPRO) -p AT28C256 -w ./$(ROMZ80)/rom_burn.bin

clean:
	$(CLEAN_ALL)

.PHONY: raycast test_raycast test_raycast_guest
.PHONY: raycast_engine_6502 raycast_engine_z80
raycast_engine_6502:
	$(PS_SCRIPT) scripts/build/build_raycast_engine.ps1 -Machine 6502 -OutDir "$(OUTDIR)" -ToolRoot "$(TOOLROOT)" $(RAYCAST_6502_ENGINE_OPTIONS)
raycast_engine_z80:
	$(PS_SCRIPT) scripts/build/build_raycast_engine.ps1 -Machine z80 -OutDir "$(OUTDIR)" -ToolRoot "$(TOOLROOT)" $(RAYCAST_Z80_ENGINE_OPTIONS)
app_6502_RAYCAST: raycast_engine_6502
app_z80_RAYCAST: raycast_engine_z80
# Snapshot the benchmark sources and flags before adding the selectable
# tile layer to the game. Each diagnostic supplies its own rendering modes.
# Diagnostic-only frontend: reuse the selected renderer, ABI and controls.
APP_SRCS_RAYBENCH := $(APP_SRCS_RAYCAST) src/apps/common/app_serial_debug.c src/apps/common/app_platform_serial.c
APP_DEFS_RAYBENCH := $(APP_DEFS_RAYCAST) -DRC_BOARD_BENCH
APP_6502_OPT_RAYBENCH := $(APP_6502_OPT_RAYCAST)
APP_Z80_OPT_RAYBENCH := $(APP_Z80_OPT_RAYCAST)
ifneq ($(filter on packed,$(RAYBENCH_WALLS)),)
APP_DEFS_RAYBENCH += -DRC_WALL_PLANS
APP_6502_OPT_RAYBENCH += --asm-define RC_WALL_PLANS
APP_Z80_OPT_RAYBENCH += -Ca-DRC_WALL_PLANS
APP_SRCS_RAYBENCH += src/apps/games/raycast/wall_plans.c
ifeq ($(RAYBENCH_WALLS),packed)
APP_DEFS_RAYBENCH += -DRC_PACKED_JOINTS
APP_6502_OPT_RAYBENCH += --asm-define RC_PACKED_JOINTS
APP_Z80_OPT_RAYBENCH += -Ca-DRC_PACKED_JOINTS
endif
endif
APP_6502_SRCS_RAYBENCH := $(APP_6502_SRCS_RAYCAST)
APP_Z80_SRCS_RAYBENCH := $(APP_Z80_SRCS_RAYCAST)
app_6502_RAYBENCH: raycast_engine_6502
app_z80_RAYBENCH: raycast_engine_z80
.PHONY: app_6502_RAYBENCH app_z80_RAYBENCH raybench
raybench: app_6502_RAYBENCH app_z80_RAYBENCH

APP_6502_OPT_RAYCAST += -DRC_GAME_TILES -DRC_FOREGROUND_COVERAGE
APP_Z80_OPT_RAYCAST += -DRC_GAME_TILES
APP_6502_SRCS_RAYCAST += src/apps/games/raycast/foreground_coverage.c src/platform/6502/app/raycast_tiles_6502.s
APP_Z80_SRCS_RAYCAST += src/platform/z80/app/raycast_tiles_z80.asm
# Separate 8.3 diagnostic. Both timed paths share RAYBENCH's game and engine.
APP_SRCS_RAYBNCH2 = $(filter-out src/apps/games/raycast/audio.c src/apps/common/app_psg_effect.c,$(APP_SRCS_RAYBENCH))
APP_DEFS_RAYBNCH2 = $(APP_DEFS_RAYBENCH) -DRC_BENCH2
ifeq ($(RAYBENCH_PATTERNS),on)
APP_DEFS_RAYBNCH2 += -DRC_PATTERN_TILES
endif
APP_6502_OPT_RAYBNCH2 = $(APP_6502_OPT_RAYBENCH) -DRC_FOREGROUND_COVERAGE
APP_Z80_OPT_RAYBNCH2 = $(APP_Z80_OPT_RAYBENCH)
APP_6502_SRCS_RAYBNCH2 = $(APP_6502_SRCS_RAYBENCH) src/apps/games/raycast/foreground_coverage.c src/platform/6502/app/raycast_$(if $(filter on,$(RAYBENCH_PATTERNS)),patterns,tiles)_6502.s
APP_Z80_SRCS_RAYBNCH2 = $(APP_Z80_SRCS_RAYBENCH) src/platform/z80/app/raycast_$(if $(filter on,$(RAYBENCH_PATTERNS)),patterns,tiles)_z80.asm
app_6502_RAYBNCH2: raycast_engine_6502
app_z80_RAYBNCH2: raycast_engine_z80
.PHONY: app_6502_RAYBNCH2 app_z80_RAYBNCH2 raybench2
raybench2: app_6502_RAYBNCH2 app_z80_RAYBNCH2
# Only full-row and responsive 40 share the packed wall palette. Keep the
# board diagnostics above independent of the selected playable renderer.
APP_SRCS_RAYCAST += src/apps/games/raycast/wall_plans.c
APP_DEFS_RAYCAST += -DRC_WALL_PLANS -DRC_PACKED_JOINTS
APP_6502_OPT_RAYCAST += --asm-define RC_WALL_PLANS --asm-define RC_PACKED_JOINTS
APP_Z80_OPT_RAYCAST += -Ca-DRC_WALL_PLANS -Ca-DRC_PACKED_JOINTS
raycast: app_6502_RAYCAST app_z80_RAYCAST
	$(PS_SCRIPT) scripts/build/stage_raycast.ps1 -OutputRoot "$(OUTDIR)"
test_raycast:
	$(PS_SCRIPT) scripts/test/test_raycast.ps1
test_raycast_guest: raycast
	$(PS_SCRIPT) scripts/test/test_raycast.ps1 -Guest -Faults

.PHONY: brickrun_assets test_brickrun
brickrun_assets:
	$(PS_SCRIPT) scripts/build/generate_brickrun_assets.ps1
app_6502_BRICKRUN app_z80_BRICKRUN: brickrun_assets game_settings_assets
test_brickrun:
	$(PS_SCRIPT) scripts/test/test_brickrun.ps1 -ToolRoot "$(TOOLROOT)"

.PHONY: test_sieve
test_sieve:
	$(PS_SCRIPT) scripts/test/test_sieve.ps1

.PHONY: veradump test_veradump
veradump: app_6502_VERADUMP app_z80_VERADUMP
	$(PS_SCRIPT) scripts/build/stage_veradump.ps1 -OutputRoot $(OUTDIR)
test_veradump:
	$(PS_SCRIPT) scripts/test/test_veradump.ps1

.PHONY: veracomp test_vera_compat
veracomp: app_6502_VERACOMP app_z80_VERACOMP
	$(PS_SCRIPT) scripts/build/stage_vera_compat.ps1 -OutputRoot $(OUTDIR)
test_vera_compat:
	$(PS_SCRIPT) scripts/test/test_vera_compat.ps1

.PHONY: test_mod
test_mod:
	$(PS_SCRIPT) scripts/test/test_mod.ps1

.PHONY: test_game_settings
test_game_settings:
	$(PS_SCRIPT) scripts/test/test_game_settings.ps1

app_6502_GAMECFG: system_6502
	$(PS_SCRIPT) scripts/build/build_gamecfg.ps1 -Machine 6502 -ToolRoot "$(TOOLROOT)" -OutDir "$(OUTDIR)"
app_z80_GAMECFG: system_z80
	$(PS_SCRIPT) scripts/build/build_gamecfg.ps1 -Machine z80 -ToolRoot "$(TOOLROOT)" -OutDir "$(OUTDIR)"

.PHONY: game_settings_assets
game_settings_assets:
	$(PS_SCRIPT) scripts/build/generate_game_settings.ps1 -OutDir $(OUTDIR)

app_6502_SFXDEMO app_z80_SFXDEMO app_6502_GAMECFG app_z80_GAMECFG: game_settings_assets

.PHONY: test_sd_upload
test_sd_upload:
	$(PS_SCRIPT) scripts/test/test_sd_upload.ps1
