static void mutations(void) {
    unsigned char i;
    submit("NEW",0); submit("A$=\"abcdef\":MID$(A$,2,3)=\"XYZ\":PRINT A$",0); CHECK(!strcmp(output,"aXYZef\n"));
    submit("LET MID$(A$,2)=\"q\":PRINT A$",0); CHECK(!strcmp(output,"aqYZef\n"));
    submit("MID$(A$,5,20)=\"12345\":PRINT A$",0); CHECK(!strcmp(output,"aqYZ12\n"));
    submit("MID$(A$,99)=\"x\":MID$(A$,1,0)=\"x\":MID$(A$,1)=\"\"",0);
    submit("PRINT A$",0); CHECK(!strcmp(output,"aqYZ12\n"));
    submit("A$=\"abcdef\":MID$(A$,2,4)=A$:PRINT A$",0); CHECK(!strcmp(output,"aabcdf\n"));
    submit("MID$(A$,0)=\"x\"",BASIC_RANGE); submit("MID$(A$,1,-1)=\"x\"",BASIC_RANGE);
    submit("MID$(A$,1)=3",BASIC_TYPE); submit("MID$(B$,1)=\"x\":PRINT LEN(B$)",0); CHECK(!strcmp(output,"0\n"));
    submit("MID$(A$,2,2)=CHR$(0)+CHR$(255):PRINT ASC(MID$(A$,2));ASC(MID$(A$,3))",0); CHECK(!strcmp(output,"0255\n"));
    submit("A$=\"abcdef\"",0);
    for(i=1;i<=3;++i) { fail_write=i; submit("MID$(A$,1)=\"xx\"",BASIC_IO); submit("PRINT A$",0); CHECK(!strcmp(output,"abcdef\n")); }
    fail_read=1; submit("MID$(A$,1)=\"x\"",BASIC_IO); submit("PRINT A$",0); CHECK(!strcmp(output,"abcdef\n"));
    submit("NEW",0);
}
int main(void) { basic_init(&b,&host); mutations(); basic_destroy(&b); puts("PASS: BASIC MID$ assignment and atomic updates"); return 0; }