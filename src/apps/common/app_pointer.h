#ifndef APP_POINTER_H
#define APP_POINTER_H
/* Screen coordinates <=1023 and one signed mouse byte (or negated Y byte).
 * Their sum fits int16. The general game helper also supports INT_MIN and
 * arbitrary unsigned positions; this small pointer-only contract needs less
 * linked code in the text UI. One source serves EDIT and the shared picker. */
static unsigned int app_pointer_axis(unsigned int old,int delta,unsigned int limit) {
    int value=(int)old+delta;
    return value<0?0:((unsigned int)value>limit?limit:(unsigned int)value);
}
#endif
