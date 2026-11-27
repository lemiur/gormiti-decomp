// Reference: SHSM include/fmod/fmod_string.h
/*
 * fmod_stringw.h: FMOD's wide-character (UTF-16) string routines (fmod_stringw.cpp), with C linkage.
 * Header name: Gormiti DWARF (fmod_stringw.cpp's line table).
 */
#ifndef _FMOD_STRINGW_H
#define _FMOD_STRINGW_H

extern "C" {

int    FMOD_strlenW( const short *string );
short *FMOD_strncpyW( short *dest, const short *src, int count );
char  *FMOD_wtoa( char *string );

}

#endif /* _FMOD_STRINGW_H */
