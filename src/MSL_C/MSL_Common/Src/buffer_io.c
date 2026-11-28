// Reference: SHSM src/MSL_C/MSL_Common/Src/buffer_io.c
#include <MSL_C/MSL_Common/buffer_io.h>

/*
 * __prep_buffer
 *
 * Rewinds the buffer pointer and sets the room left up to the next
 * buffer-aligned file position.
 */
// 0x802B8F88
void __prep_buffer(FILE* file) {
    file->buffer_ptr = file->buffer;
    file->buffer_len = file->buffer_size;
    file->buffer_len -= file->position & file->buffer_alignment;
    file->buffer_pos = file->position;
}

/*
 * __load_buffer
 *
 * Refills the stream's read buffer via its read procedure and advances the
 * recorded file position.
 */
// 0x802B8FB0
int __load_buffer(FILE* file, size_t* bytes_loaded, int alignment) {
    int ioresult;

    __prep_buffer(file);

    if (alignment == 1) {
        file->buffer_len = file->buffer_size;
    }

    ioresult = (*file->read_proc)(file->handle, file->buffer, &file->buffer_len, file->idle_proc);

    if (ioresult == __io_EOF) {
        file->buffer_len = 0;
    }

    if (bytes_loaded) {
        *bytes_loaded = file->buffer_len;
    }

    if (ioresult) {
        return ioresult;
    }

    file->position += file->buffer_len;

    if (!file->file_mode.binary_io) {
        int n = file->buffer_len;
        unsigned char* p = file->buffer;

        while (n--) {
            if (*p++ == '\n') {
                file->position++;
            }
        }
    }

    return __no_io_error;
}

/*
 * __flush_buffer
 *
 * Writes out the buffered bytes through the file's write procedure, reporting
 * the count written, and prepares the buffer for refilling.
 */
// 0x802B90AC
int __flush_buffer(FILE* file, size_t* bytes_flushed) {
    size_t buffer_len;
    int ioresult;

    buffer_len = file->buffer_ptr - file->buffer;

    if (buffer_len) {
        file->buffer_len = buffer_len;

        ioresult = (*file->write_proc)(file->handle, file->buffer, &file->buffer_len, file->idle_proc);

        if (bytes_flushed) {
            *bytes_flushed = file->buffer_len;
        }

        if (ioresult) {
            return ioresult;
        }

        file->position += file->buffer_len;
    }

    __prep_buffer(file);

    return __no_io_error;
}
