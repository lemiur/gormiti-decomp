// Reference: SHSM include/MSL_C/MSL_Common/ansi_fp.h
#ifndef _MSL_ANSI_FP_H
#define _MSL_ANSI_FP_H

#ifdef __cplusplus
extern "C" {
#endif

#define SIGDIGLEN 36

typedef struct decimal {
    char sign;
    char unk1;
    short exp;
    struct {
        unsigned char length;
        unsigned char text[SIGDIGLEN];
        unsigned char unk41;
    } sig;
} decimal;

typedef struct decform {
    char style;
    char unk1;
    short digits;
} decform;

void __num2dec(const decform* form, double x, decimal* d);
double __dec2num(const decimal* d);

#ifdef __cplusplus
}
#endif

#endif
