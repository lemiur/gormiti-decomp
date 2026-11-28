// Reference: Metrowerks MSL_C char_io.c (reconstructed from target)
#include <stdio.h>
#include <MSL_C/MSL_Common/buffer_io.h>
#include <MSL_C/MSL_Common/wchar_io.h>

/*
 * __get_char
 *
 * Reads the next byte from stream, consuming any pushed-back characters first
 * or refilling the buffer via __load_buffer.
 */
// 0x802B9164
int __get_char(FILE* file) {
    int state;
    int ioresult;

    file->buffer_len = 0;

    if (file->file_state.error || file->file_mode.file_kind == __closed_file) {
        return EOF;
    }

    state = file->file_state.io_state;

    if (state == __writing || !(file->file_mode.io_mode & __read)) {
        file->file_state.error = 1;
        file->buffer_len = 0;
        return EOF;
    }

    if (state >= __rereading) {
        file->file_state.io_state--;
        if (state == __rereading) {
            file->buffer_len = file->saved_buffer_len;
        }
        return file->ungetc_buffer[state - __rereading];
    } else {
        file->file_state.io_state = __reading;
    }

    ioresult = __load_buffer(file, NULL, 0);

    if (ioresult || file->buffer_len == 0) {
        if (ioresult == __io_error) {
            file->file_state.error = 1;
            file->buffer_len = 0;
        } else {
            file->file_state.io_state = __neutral;
            file->file_state.eof = 1;
            file->buffer_len = 0;
        }
        return EOF;
    }

    file->buffer_len--;
    return *file->buffer_ptr++;
}

/*
 * ungetc
 *
 * Pushes a character back onto the input stream.
 */
// 0x802B9294
int ungetc(int c, FILE* file) {
    return __ungetc(c, file);
}

/*
 * __ungetc
 *
 * Internal implementation of ungetc, using the stream's two-byte push-back buffer.
 */
// 0x802B9298
int __ungetc(int c, FILE* file) {
    int state = file->file_state.io_state;

    if (fwide(file, -1) >= 0) {
        return EOF;
    }

    if (state == __writing || state == __rereading + __ungetc_buffer_size - 1 || c == EOF) {
        return EOF;
    }

    if (state < __rereading) {
        file->saved_buffer_len = file->buffer_len;
        file->buffer_len = 0;
        state = file->file_state.io_state = __rereading;
    } else {
        state = ++file->file_state.io_state;
    }

    file->ungetc_buffer[state - __rereading] = c;
    file->file_state.eof = 0;
    return (unsigned char)c;
}
