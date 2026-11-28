// Reference: SHSM src/MSL_C/MSL_Common/Src/extras.c
/* Unit name unconfirmed: MSL extras.c, as in the public decomps; no DOL string names the file. */

#include <ctype.h>
#include <extras.h>
#include <MSL_C/MSL_Common/file_io.h>

/*
 * strlwr
 *
 * Converts a string to lower case in place through the current locale.
 */
// 0x802C6C9C
char* strlwr(char* str) {
    char* p = str;

    while (*p) {
        *p = tolower(*p);
        p++;
    }

    return str;
}

/*
 * stricmp
 *
 * Compares two strings without regard to case; returns -1, 0 or 1.
 */
// 0x802C6CF0
int stricmp(const char* str1, const char* str2) {
    char a_var;
    char b_var;

    do {
        b_var = tolower(*str1++);
        a_var = tolower(*str2++);

        if (b_var < a_var) {
            return -1;
        }

        if (b_var > a_var) {
            return 1;
        }
    } while (b_var != 0);

    return 0;
}

/*
 * strnicmp
 *
 * Compares up to n characters of two strings without regard to case.
 */
// 0x802C6D90
int strnicmp(const char* str1, const char* str2, size_t n) {
    return __msl_strnicmp(str1, str2, n);
}

/*
 * strupr
 *
 * Converts a string to upper case in place through the current locale.
 */
// 0x802C6D94
char* strupr(char* str) {
    char* p = str;

    while (*p) {
        *p = toupper(*p);
        p++;
    }

    return str;
}
