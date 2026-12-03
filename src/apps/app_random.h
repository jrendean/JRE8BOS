#ifndef APP_RANDOM_H
#define APP_RANDOM_H
/* Deterministic 16-bit Galois generator; caller owns state. Zero seeds map
 * to one. This is a game/example helper, not a cryptographic generator. */
unsigned int app_random_next(unsigned int* state);
#endif
