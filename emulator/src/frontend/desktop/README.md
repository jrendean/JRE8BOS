# Desktop frontend (not implemented)

Three separate default windows: VERA, serial terminal, miscellaneous front
panel (LEDs/LCD). VERA focus routes physical keys/mouse through emulated PS/2
and ATtiny; serial focus routes text through the UART. Release held inputs on
focus loss. Four configurable SNES ports accept host gamepads or keyboard mode.
VERA audio plays through the host audio device. Host rendering/mute must not
stop virtual video/audio/SPI clocks. One emulation thread owns machine state.
Choose and audit desktop dependencies when implementing this frontend.
