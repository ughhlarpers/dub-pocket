#pragma once
#include <string.h>
#include <ctype.h>
typedef struct {char text[81];int pos,numeric;} PhraseEdit;
enum {EDIT_KEEP,EDIT_APPLY,EDIT_CANCEL};
static inline const char *phraseRow(int numeric,int row){
    static const char *rows[]={"qwertyuiop","asdfghjkl'","zxcvbnm,.?","1234567890","-+/.#%:!?'", "zxcvbnm,.?"};
    return rows[row+numeric*3];
}
static inline int phraseReady(const PhraseEdit *e){
    for(const unsigned char *p=(const unsigned char*)e->text;*p;p++)if(isalnum(*p))return 1;
    return 0;
}
static inline int phraseTap(PhraseEdit *e,int x,int y){
    if(x<0||x>=320||y<0||y>=240)return EDIT_KEEP;
    int n=(int)strlen(e->text),i=e->pos;
    if(y<58){
        if(y>=20){
            int at=(y>=39?40:0)+(x<20?0:(x-16)/7);
            if(at>n)at=n;
            while(at>0&&(e->text[at]&192)==128)at--;
            e->pos=at;
        }
    }else if(y>=200){
        if(x<80)return EDIT_CANCEL;
        if(x<160){e->pos=0;e->text[0]=0;}
        else if(phraseReady(e))return EDIT_APPLY;
    }else if(y>=160&&x<64)e->numeric=!e->numeric;
    else if(y>=160&&x>=224){
        if(i>0){
            do{i--;}while(i>0&&(e->text[i]&192)==128);
            memmove(e->text+i,e->text+e->pos,n-e->pos+1);e->pos=i;
        }
    }else if(n<80){
        char c=y>=160?' ':phraseRow(e->numeric,(y-58)/34)[x/32];
        memmove(e->text+i+1,e->text+i,n-i+1);e->text[i]=c;e->pos++;
    }
    return EDIT_KEEP;
}
