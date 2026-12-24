#ifndef APP_SIEVE_H
#define APP_SIEVE_H
/* Odd-only Eratosthenes, inspired by the benchmark concept in
 * https://github.com/PlummersSoftwareLLC/Primes . Independently written here;
 * no upstream implementation is copied. See docs/performance/SIEVE.md for attribution,
 * workload and timing rules. Index i represents 2*i+1; index zero is unused. */
#define APP_SIEVE_SIZE 4096U
#define APP_SIEVE_LIMIT 8192U
#define APP_SIEVE_PRIMES 1028U
extern unsigned char app_sieve_flags[APP_SIEVE_SIZE];
/* Each pass includes clearing, marking and counting. Call the shared checkpoint
 * at most every 32 byte operations, plus bounded factor setup. Return zero on
 * cancellation, otherwise the prime count. No allocation, I/O or bank mapping.
 * The caller owns checkpoint timing and cancellation; kernels are nonreentrant. */
unsigned int app_sieve_c(void);
unsigned int app_sieve_native(void);
unsigned char app_sieve_checkpoint(void);
#endif
