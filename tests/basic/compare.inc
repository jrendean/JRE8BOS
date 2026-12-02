static void comparisons(void) {
    submit("NEW",0);
    submit("PRINT -32768<32767,-32768>32767,32767>=32767,-32768<=-32768,0<>0,0=0",0);
    CHECK(!strcmp(output,"-1 0 -1 -1 0 -1\n"));
    submit("PRINT 32767<-32768,32767>-32768,1>=2,2<=1,-1<>0,-1=0",0);
    CHECK(!strcmp(output,"0 -1 0 0 -1 0\n"));
    submit("N=(\"a\")=(\"a\"):PRINT N;(\"b\")>(\"a\")",0); CHECK(!strcmp(output,"-1-1\n"));
    submit("PRINT \"abc\"=\"abc\";\"abc\"<>\"abc\";\"abc\"<\"abd\"",0); CHECK(!strcmp(output,"-10-1\n"));
    submit("PRINT \"\"<\"a\";\"a\">\"\";\"a\"<=\"a\";\"a\">=\"a\"",0); CHECK(!strcmp(output,"-1-1-1-1\n"));
    submit("PRINT \"A\"<\"a\";\"ab\"<\"abc\";\"ab\">\"abc\"",0); CHECK(!strcmp(output,"-1-10\n"));
    submit("PRINT CHR$(0)<CHR$(1);CHR$(255)>CHR$(127)",0); CHECK(!strcmp(output,"-1-1\n"));
    submit("A$=\"abc\":B$=\"ab\"+\"c\":N=A$=B$:PRINT N;(A$<>B$)",0); CHECK(!strcmp(output,"-10\n"));
    submit("N=(\"a\"<\"b\")+2:PRINT N;2*(\"a\"=\"a\")",0); CHECK(!strcmp(output,"1-2\n"));
    submit("PRINT LEFT$(A$,2)=\"ab\";MID$(A$,2)=\"bc\"",0); CHECK(!strcmp(output,"-1-1\n"));
    submit("PRINT ((A$=B$));((A$+B$))",0); CHECK(!strcmp(output,"-1abcabc\n"));
    submit("PRINT \"a\"=1",BASIC_TYPE); submit("N=1=\"a\"",BASIC_TYPE);
    submit("PRINT A$<",BASIC_SYNTAX);
    flow_program("10 A$=\"ok\":IF A$=\"ok\" THEN 30\n20 PRINT 99:END\n30 PRINT 7\n",0,"7\n");
    flow_program("10 FOR I=0 TO -(\"a\"<\"b\"):PRINT I;:NEXT I\n",0,"01");
    submit("NEW",0);
    submit("N=(\"a\")=(\"a\"):PRINT N;(\"b\")>(\"a\")",0); CHECK(!strcmp(output,"-1-1\n")); submit("DIM A(-(\"a\"=\"a\"))",0);
    submit("A(-(\"a\"=\"a\"))=8:PRINT A(1)",0); CHECK(!strcmp(output,"8\n"));
    flow_program("10 A$=\"b\":IF A$>\"a\" THEN 30\n20 PRINT 0:END\n30 FOR I=1 TO -(\"a\"=\"a\"):PRINT I:NEXT I\n",0,"1\n");
    submit("DIM Q((\"x\"=\"x\")+1)",0);
    keys="7\r"; submit("INPUT Q((\"x\"<>\"x\")):PRINT Q(0)",0); CHECK(strstr(output,"7\n"));
    submit("LED 1,(\"x\"<>\"x\")",0); CHECK(led_index==1 && led_on==0);
    submit("NEW",0);
    submit("N=(\"a\")=(\"a\"):PRINT N;(\"b\")>(\"a\")",0); CHECK(!strcmp(output,"-1-1\n"));
}
int main(void) { basic_init(&b,&host); comparisons(); basic_destroy(&b); puts("PASS: BASIC binary string comparisons"); return 0; }
