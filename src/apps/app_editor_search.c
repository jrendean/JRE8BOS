#include "app_editor.h"
#include <string.h>
/* Literal KMP scan: one forward pass also finds the nearest preceding match.
 * Scratch is overlay-local; all mapped document reads still use the low cache. */
unsigned char app_editor_find(app_editor_state* s,const char* pattern,unsigned char back) {
    unsigned char prefix[32],i,j=0,n;unsigned int at,position,first=65535U,last=65535U,chosen=65535U;
    int c;
    if(pattern[0]) {
        if(strlen(pattern)>=sizeof s->search) {strcpy(s->message,"Search limit: 31 bytes");return 0;}
        strcpy(s->search,pattern);s->search_back=back;
    } else if(!s->search[0]) {strcpy(s->message,"No previous search");return 0;}
    pattern=s->search;n=(unsigned char)strlen(pattern);prefix[0]=0;
    for(i=1;i<n;++i) {while(j && pattern[i]!=pattern[j]) j=prefix[j-1];if(pattern[i]==pattern[j]) ++j;prefix[i]=j;}
    j=0;s->group=0;
    for(at=0;at<app_text_length(&s->text);++at) {
        if(!(at&255) && s->checkpoint && s->checkpoint(s)) {strcpy(s->message,"Search cancelled");return 0;}
        c=app_text_get(&s->text,at);if(c<0) {strcpy(s->message,"Storage error");return 0;}
        while(j && c!=(unsigned char)pattern[j]) j=prefix[j-1];if(c==(unsigned char)pattern[j]) ++j;
        if(j==n) {
            position=at+1-n;if(first==65535U) first=position;last=position;
            if(!back && position>s->cursor) {chosen=position;break;}
            if(back && position<s->cursor) chosen=position;
            j=prefix[j-1];
        }
    }
    if(chosen==65535U) {chosen=back?last:first;if(chosen!=65535U) strcpy(s->message,"Search wrapped");}
    if(chosen==65535U) {strcpy(s->message,"Pattern not found");return 0;}
    s->cursor=chosen;return 1;
}
