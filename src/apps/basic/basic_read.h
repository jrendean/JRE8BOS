#ifndef BASIC_READ_H
#define BASIC_READ_H
#include "basic_string.h"
/* Numeric targets use selector=offset and records=variable (0..25).
 * String record addresses are >=26, so both target kinds fit four bytes. */
typedef struct {
    basic_string_target targets[BASIC_LINE_BYTES/2];
    unsigned char count,index;
} basic_read_state;
#ifdef JRE8BOS_APP
/* Above the string mailbox, below the overlay cache's reserved scratch. */
#define basic_read_work (*(basic_read_state*)0x4110U)
typedef char read_mail_separate[(sizeof(basic_string_mail)<=272)?1:-1];
typedef char read_work_fits[(272+sizeof(basic_read_state)<=BASIC_STRING_WORK_LIMIT)?1:-1];
#else
extern basic_read_state basic_read_work;
#endif
#endif
