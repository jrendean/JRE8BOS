#ifndef SYS_INPUT_H
#define SYS_INPUT_H

void sys_input_init(void);
unsigned char sys_input_getc_nonblocking(char* c);
char sys_input_getc(void);

#endif
