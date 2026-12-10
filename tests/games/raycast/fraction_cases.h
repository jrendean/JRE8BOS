/* Independent long-product oracle for the production Z80 fraction leaf. */
typedef struct {uint8_t fraction;uint16_t delta;} rc_fraction_input;
typedef char fraction_input_layout[(sizeof(rc_fraction_input)==3 && offsetof(rc_fraction_input,delta)==1)?1:-1];
uint16_t rc_fraction_test(const rc_fraction_input*) __z88dk_fastcall;
typedef struct {uint16_t delta,axis;} rc_product_input;
typedef char product_input_layout[(sizeof(rc_product_input)==4 && offsetof(rc_product_input,axis)==2)?1:-1];
uint16_t rc_product_test(const rc_product_input*) __z88dk_fastcall;
static void fraction_cases(void) {
    static const uint8_t fractions[7]={0,1,64,127,128,192,255};
    static const uint16_t deltas[11]={0,1,2,255,256,257,32766,32767,32768,65534u,65535u};
    static const uint16_t wide_axes[6]={256,257,414,32767,32768,65535u};
    rc_fraction_input input;uint16_t d=0,f;uint8_t i;
    rc_product_input product;
    do {
        input.delta=d;
        for(i=0;i<7;++i) {
            input.fraction=fractions[i];
            assert(rc_fraction_test(&input)==(uint16_t)(((uint32_t)d*input.fraction)>>8));
        }
        ++d;
    } while(d);
    for(f=0;f<256;++f) for(i=0;i<11;++i) {
        input.fraction=(uint8_t)f;input.delta=deltas[i];
        assert(rc_fraction_test(&input)==(uint16_t)(((uint32_t)input.delta*f)>>8));
    }
    for(f=0;f<256;++f) for(i=0;i<11;++i) {
        product.axis=f;product.delta=deltas[i];
        assert(rc_product_test(&product)==(uint16_t)((uint32_t)product.delta*product.axis));
    }
    for(f=0;f<6;++f) for(i=0;i<11;++i) {
        product.axis=wide_axes[f];product.delta=deltas[i];
        assert(rc_product_test(&product)==(uint16_t)((uint32_t)product.delta*product.axis));
    }
}
