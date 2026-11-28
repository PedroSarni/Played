#ifndef PLAYED_LINE_READER_H
#define PLAYED_LINE_READER_H

#ifdef _WIN32
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>

static inline ssize_t played_getline(char **line, size_t *capacity, FILE *stream)
{
    if (!line || !capacity || !stream) {
        errno = EINVAL;
        return -1;
    }
    if (!*line || !*capacity) {
        *capacity = 128;
        *line = malloc(*capacity);
        if (!*line) {
            *capacity = 0;
            return -1;
        }
    }

    size_t length = 0;
    int ch;
    while ((ch = fgetc(stream)) != EOF) {
        if (length + 1 >= *capacity) {
            if (*capacity > SIZE_MAX / 2) {
                errno = ENOMEM;
                return -1;
            }
            size_t next_capacity = *capacity * 2;
            char *next_line = realloc(*line, next_capacity);
            if (!next_line)
                return -1;
            *line = next_line;
            *capacity = next_capacity;
        }
        (*line)[length++] = (char)ch;
        if (ch == '\n')
            break;
    }
    if (!length && ch == EOF)
        return -1;
    (*line)[length] = '\0';
    return (ssize_t)length;
}

#define getline played_getline
#endif

#endif
