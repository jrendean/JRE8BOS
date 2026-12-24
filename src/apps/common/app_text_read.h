#ifndef APP_TEXT_READ_H
#define APP_TEXT_READ_H
#define APP_TEXT_READ_BYTES 64
enum { APP_TEXT_OK,APP_TEXT_EOF,APP_TEXT_IO,APP_TEXT_LONG,APP_TEXT_BREAK };
typedef struct {
    unsigned char bytes[APP_TEXT_READ_BYTES],position,count,eof;
} app_text_reader;
/* Initialize the reader to zero for each newly opened OS read handle.
 * Peek returns an unsigned byte or a negated APP_TEXT_* status. */
int app_text_peek(unsigned char,app_text_reader*,unsigned char (*)(void));
/* CR, LF and CRLF terminate records. A final unterminated record is valid.
 * Length is valid on OK only; EOF means no record was available. */
unsigned char app_text_read_line(unsigned char,app_text_reader*,char*,unsigned int,
                                unsigned int*,unsigned char (*)(void));
#endif
