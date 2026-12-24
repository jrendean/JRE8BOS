#ifndef APP_PCM_GAIN_SHAPE_H
#define APP_PCM_GAIN_SHAPE_H
#define NONPOWER_GAINS(X) X(3) X(5) X(6) X(7) X(9) X(10) X(11) X(12) X(13) X(14) X(15)
#ifndef APP_PCM_GAIN_MODULE
#define GAIN_ENUM(v) GAIN_##v,
enum { NONPOWER_GAINS(GAIN_ENUM) };
static const unsigned char shape[17]={0,134,133,GAIN_3,132,GAIN_5,GAIN_6,GAIN_7,131,
    GAIN_9,GAIN_10,GAIN_11,GAIN_12,GAIN_13,GAIN_14,GAIN_15,130};
#endif
#endif
