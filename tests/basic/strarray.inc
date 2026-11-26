static void string_arrays(void) {
    char command[80]; unsigned int maximum=(BASIC_STRING_BYTES-BASIC_STRING_DATA)/513-1;
    submit("NEW",0); submit("PRINT A$(0)",BASIC_ARRAY);
    submit("DIM A$(0),A(0):A$=\"scalar\":A$(0)=\"array\":A(0)=7",0);
    submit("PRINT A$;A$(0);A(0);LEN(A$(0))",0); CHECK(!strcmp(output,"scalararray75\n"));
    submit("DIM A$(0)",BASIC_REDIM); submit("PRINT A$(-1)",BASIC_SUBSCRIPT); submit("A$(1)=\"bad\"",BASIC_SUBSCRIPT);
    submit("MID$(A$(0),2,2)=\"XY\":PRINT A$(0)",0); CHECK(!strcmp(output,"aXYay\n"));
    keys="value\r"; submit("INPUT \"NAME\";A$(0):PRINT A$(0)",0); CHECK(strstr(output,"NAME? value\nvalue\n"));
    submit("A$(0)=A$(0)+\"!\":PRINT A$(0)=\"value!\"",0); CHECK(!strcmp(output,"-1\n"));
    fail_write=1; submit("A$(0)=\"bad\"",BASIC_IO); submit("PRINT A$(0)",0); CHECK(!strcmp(output,"value!\n"));
    submit("NEW",0); fail_write=1; submit("DIM A$(0)",BASIC_IO); CHECK(!allocated[3]);
    submit("DIM A$(0)",0); submit("PRINT LEN(A$(0))",0); CHECK(!strcmp(output,"0\n"));
    submit("NEW",0); sprintf(command,"DIM Z$(%u)",maximum); submit(command,0);
    sprintf(command,"Z$(%u)=\"last\":PRINT Z$(%u)",maximum,maximum); submit(command,0); CHECK(!strcmp(output,"last\n"));
    submit("DIM B$(0)",BASIC_MEMORY); submit("NEW",0);
    submit("DIM A$(LEN(\"\")),A(0)",0); submit("A$=\"x\":A$(0)=\"y\":PRINT A$(ASC(CHR$(0)))",0); CHECK(!strcmp(output,"y\n"));
    submit("PRINT LEN(A$(LEN(STR$(0))))",BASIC_RANGE);
    keys="ok\r"; submit("INPUT A$((\"a\"<>\"a\")):PRINT A$(0)",0); CHECK(strstr(output,"ok\n"));
    submit("NEW",0);
}
int main(void) { basic_init(&b,&host); string_arrays(); basic_destroy(&b); puts("PASS: BASIC string arrays and bounded storage"); return 0; }