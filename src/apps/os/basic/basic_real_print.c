#include "basic_real.h"

/* A 24-bit binary significand times 2^k has a terminating decimal expansion.
 * Convert it exactly in little-endian decimal, then round once to seven places.
 * At k=-151 there are at most 114 digits (24 bits times 5^151). Use the
 * unused tail of the numeric PRINT mailbox rather than the evaluator stack. */
#if defined(__CC65__) && defined(BASIC_CACHE_INPUT)
#pragma static-locals (on)
#pragma register-vars (on)
#endif
unsigned char basic_real_format(basic_single value,register char* out) {
    register unsigned char* work=(unsigned char*)(out+32);
    register unsigned char n=1;
    unsigned char count,carry,d,factor,significant,i,scientific;
    unsigned char exponent=(unsigned char)(value>>24),places=0;
    signed char position,shift;
    char* start=out;
    if(!value) { *out='0';return 1; }
    if(value&0x00800000UL) *out++='-';
    work[0]=1;
    /* First accumulate the 24 bits, then adjust the binary exponent. */
    for(count=1;count<24 || exponent!=152;++count) {
        if(count<24) {
            value<<=1; factor=2; carry=(unsigned char)((value&0x00800000UL)!=0);
        } else if(exponent>152) {
            factor=2; carry=0; --exponent;
        } else {
            factor=5; carry=0; ++exponent; ++places;
        }
        for(i=0;i<n;++i) {
            d=(unsigned char)(work[i]*factor+carry);
            carry=0;
            while(d>=10) { d-=10; ++carry; }
            work[i]=d;
        }
        if(carry) work[n++]=carry;
    }
    position=(signed char)(n-places);
    significant=n>7?n-7:0;
    if(significant && work[significant-1]>=5) {
        i=significant;
        while(i<n && work[i]==9) work[i++]=0;
        if(i<n) ++work[i];
        else { work[n++]=1; ++position; }
    }
    while(significant<n-1 && !work[significant]) ++significant;
    /* Fixed notation until the leading or trailing zeroes would exhaust
     * the seven digit field. The console owns sign and delimiter padding. */
    shift=position;
    scientific=(unsigned char)(position>7 || (signed char)(n-significant-position)>7);
    if(scientific) position=1;
    while(position>0) {
        *out++=n>significant?(char)('0'+work[--n]):'0';
        --position;
    }
    if(n>significant) {
        *out++='.';
        while(position<0) { *out++='0'; ++position; }
        do { *out++=(char)('0'+work[--n]); } while(n>significant);
    }
    if(scientific) {
        --shift; *out++='E';
        if(shift<0) { *out++='-'; shift=-shift; } else *out++='+';
        d='0';
        while(shift>=10) { ++d; shift-=10; }
        *out++=(char)d; *out++=(char)('0'+shift);
    }
    return (unsigned char)(out-start);
}
