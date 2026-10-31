#ifndef FAT_TIMESTAMP_H
#define FAT_TIMESTAMP_H

typedef struct {
    unsigned int date;
    unsigned int time;
} fat_timestamp_t;

void fat_timestamp_get(fat_timestamp_t* value);

#endif
