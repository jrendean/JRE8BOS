CC65 = cl65
Z88DK = zcc

#all: 6502 z80
all: z80

6502:
	mkdir -p build
	$(CC65) --cpu 65C02 -t none -C platform/6502/rom.cfg \
		-Iinclude \
		src/main.c src/console.c \
		platform/6502/platform_6502.c \
		platform/6502/system_6502.s \
		platform/6502/terminal_6502.s \
		-o build/serialos_6502.bin

z80:
	mkdir -p build
	$(Z88DK) +z80 --no-crt \
		-Iinclude \
		src/main.c src/console.c \
		platform/z80/platform_z80.c \
		platform/z80/system_z80.asm \
		platform/z80/terminal_z80.asm \
		-bn build/serialos_z80.bin \
		-create-app -m -Cz--romsize=32768 

install:
	minipro -p AT28C256 -w ./build/serialos_z80.rom

clean:
	rm -rf build/*