#ifndef BASIC_REAL_H
#define BASIC_REAL_H
#include <stdint.h>
/* Single-precision BASIC value. Exponent zero denotes zero. Otherwise the
 * exponent in bits 24..31 is biased by 129, bit 23 is the sign and the low
 * 23 bits are the fraction following an implicit leading one. */
typedef uint32_t basic_single;
typedef char basic_single_occupies_four_bytes[(sizeof(basic_single)==4)?1:-1];
/* Non-recursive console formatting requires 148 scratch bytes. */
unsigned char basic_real_format(basic_single,char*);
unsigned char basic_calculate(basic_single* left,basic_single right,char operation);
basic_single basic_from_int(int value);
basic_single basic_from_magnitude(uint32_t value);
signed char basic_order(basic_single,basic_single);
unsigned char basic_to_int(basic_single value,int* result);
#endif
