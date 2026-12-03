#ifndef BUFFER_H
#define BUFFER_H

#include <stddef.h>

typedef struct erow {
  int idx;
  int size;
  int rsize;
  char *chars;
  char *render;
  unsigned char *hl;
  int hl_open_comment;
} erow;

typedef struct Buffer Buffer;

struct erow *buf_row(Buffer *b, int y);

Buffer *buf_new(void);

void buf_free(Buffer *b);

int buf_line_count(const Buffer *b);

const char *buf_line(const Buffer *b, int y, int *len);

void buf_insert_char(Buffer *b, int y, int x, int c);

void buf_delete_line(Buffer *b, int at);

void buf_split_line(Buffer *b, int y, int x);

void buf_join_with_prev(Buffer *b, int y);

int buf_dirty(const Buffer *b);

void buf_mark_clean(Buffer *b);

void buf_insert_line(Buffer *b, int at, const char *s, size_t len);

void buf_delete_char(Buffer *b, int y, int x);

#endif // !BUFFER_H
