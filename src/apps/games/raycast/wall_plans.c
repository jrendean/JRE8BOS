#include <stdint.h>

#ifdef RC_PACKED_JOINTS
/* Eight phases suffice. For r=height%8 the bit for band k is
 * floor((k+1)*r/8)-floor(k*r/8). MSB first, injected into ADC.
 * Each set bit adds a scanline to floor(height/8). */
const uint8_t rc_joint_masks[8]={0x00,0x01,0x11,0x25,0x55,0x5B,0x77,0x7F};
#else
/* Precompile the 128 heights where any of eight courses occupies at
 * least three scanlines. Plane k stores the absolute Y for seam k.
 * Repeating the last valid joint for a two-row band avoids a sentinel
 * check in the native writers. At heights 17..23 the last band always
 * carries a remainder, so this replacement is always a visible joint.
 * Maximum intermediate product is 7*144, safe on 16-bit targets. */
#define JOINT(h,k) (((h)/8+(((k)+1)*((h)%8)/8-(k)*((h)%8)/8))>2?(k):7)
#define ROW(h,k) ((144-(h))/2+JOINT(h,k)*(h)/8)
#define GROUP(h,k) ROW(h,k),ROW((h)+1,k),ROW((h)+2,k),ROW((h)+3,k), \
                   ROW((h)+4,k),ROW((h)+5,k),ROW((h)+6,k),ROW((h)+7,k)
#define PLANE(k) { GROUP(17,k),GROUP(25,k),GROUP(33,k),GROUP(41,k), \
                   GROUP(49,k),GROUP(57,k),GROUP(65,k),GROUP(73,k), \
                   GROUP(81,k),GROUP(89,k),GROUP(97,k),GROUP(105,k), \
                   GROUP(113,k),GROUP(121,k),GROUP(129,k),GROUP(137,k) }
const uint8_t rc_joint_rows[8][128]={
    PLANE(0),PLANE(1),PLANE(2),PLANE(3),PLANE(4),PLANE(5),PLANE(6),PLANE(7)
};
#endif
