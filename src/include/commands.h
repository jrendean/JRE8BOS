#ifndef COMMANDS_H
#define COMMANDS_H

unsigned char commands_boot_system(void);
unsigned char commands_complete(const char* line, unsigned char cursor);
void commands_execute(const char* cmd);

#endif
