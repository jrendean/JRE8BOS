#ifndef HAL_H
#define HAL_H

#ifdef __cplusplus
extern "C" {
#endif

void terminal_init(void);
char terminal_getc(void);
void terminal_putc(char c);
void terminal_dump_registers(void);
void system_run_program(unsigned int address);

#ifdef __cplusplus
}
#endif

#endif
