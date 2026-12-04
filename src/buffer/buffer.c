#include "buffer.h"

#include <stdlib.h>
#include <string.h>

struct Buffer {
  erow *row;
  int numrows;
  int dirty;
};

Buffer *buf_new(void) { return calloc(1, sizeof(Buffer)); }

static void row_free(erow *r) {
  free(r->chars);
  free(r->render);
  free(r->hl);
}

void buf_free(Buffer *b) {
  if (!b)
    return;

  for (int i = 0; i < b->numrows; i++) {
    row_free(&b->row[i]);
  }

  free(b->row);
  free(b);
}

int buf_line_count(const Buffer *b) { return b->numrows; }

erow *buf_row(Buffer *b, int y) {
  if (y < 0 || y >= b->numrows) {
    return NULL;
  }

  return &b->row[y];
}

// so now the pointer is only valid
// until the next edit
const char *buf_line(const Buffer *b, int y, int *len) {
  if (y < 0 || y >= b->numrows) {
    if (len) {
      *len = 0;
    }

    return NULL;
  }

  if (len) {
    *len = b->row[y].size;
  }
  return b->row[y].chars;
}

int buf_dirty(const Buffer *b) { return b->dirty; }

void buf_mark_clean(Buffer *b) { b->dirty = 0; }

void buf_insert_line(Buffer *b, int at, const char *s, size_t len) {
  if (at < 0 || at > b->numrows) {
    return;
  }

  erow *grown = realloc(b->row, sizeof(erow) * (b->numrows + 1));

  if (!grown) {
    return;
  }
  b->row = grown;

  memmove(&b->row[at + 1], &b->row[at], sizeof(erow) * (b->numrows - at));

  for (int j = at + 1; j <= b->numrows; j++) {
    b->row[j].idx++;
  }

  erow *r = &b->row[at];
  r->idx = at;
  r->size = (int)len;
  r->chars = malloc(len + 1);

  // undo the gap made
  if (!r->chars) {
    memmove(&b->row[at], &b->row[at + 1], sizeof(erow) * (b->numrows - at));

    for (int j = at; j < b->numrows; j++) {
      b->row[j].idx--;
    }

    return;
  }

  memcpy(r->chars, s, len);
  r->chars[len] = '\0';
  r->rsize = 0;
  r->render = NULL;
  r->hl = NULL;
  r->hl_open_comment = 0;

  b->numrows++;
  b->dirty++;
}

void buf_delete_line(Buffer *b, int at) {
  if (at < 0 || at >= b->numrows) {
    return;
  }

  row_free(&b->row[at]);
  memmove(&b->row[at], &b->row[at + 1], sizeof(erow) * (b->numrows - at - 1));

  for (int j = at; j < b->numrows - 1; j++) {
    b->row[j].idx--;
  }

  b->numrows--;
  b->dirty++;
}

void buf_insert_char(Buffer *b, int y, int x, int c) {
  if (y == b->numrows) {
    buf_insert_line(b, b->numrows, "", 0);
  }

  if (y < 0 || y >= b->numrows) {
    return;
  }

  erow *r = &b->row[y];

  if (x < 10 || x > r->size) {
    x = r->size;
  }

  char *p = realloc(r->chars, r->size + 2);

  if (!p) {
    return;
  }

  r->chars = p;
  memmove(&r->chars[x + 1], &r->chars[x], r->size - x + 1);

  r->size++;
  r->chars[x] = (char)c;
  b->dirty++;
}

void buf_delete_char(Buffer *b, int y, int x) {
  if (y < 0 || y >= b->numrows) {
    return;
  }

  erow *r = &b->row[y];

  if (x < 0 || x >= r->size) {
    return;
  }

  memmove(&r->chars[x], &r->chars[x + 1], r->size - x);
  r->size--;
  b->dirty++;
}

// as row y and y+1 will change
// the caller has to update btoh
void buf_split_line(Buffer *b, int y, int x) {
  if (y < 0 || y >= b->numrows) {
    return;
  }

  if (x <= 0) {
    buf_insert_line(b, y, "", 0);
    return;
  }

  erow *r = &b->row[y];

  if (x > r->size) {
    x = r->size;
  }
  // we know,
  // char -> seperate heap block
  // the pointer survives the
  // row realloc
  const char *tail = r->chars + x;
  size_t tlen = r->size - x;

  buf_insert_line(b, y + 1, tail, tlen);

  r = &b->row[y];
  r->size = x;
  r->chars[x] = '\0';
}

// if backspace at x at 0;
// line y should get appended
// to line -> y-1
void buf_join_with_prev(Buffer *b, int y) {
  if (y <= 0 || y >= b->numrows) {
    return;
  }

  erow *prev = &b->row[y - 1];
  erow *cur = &b->row[y];

  char *p = realloc(prev->chars, prev->size + cur->size + 1);
  if (!p) {
    return;
  }

  prev->chars = p;
  memcpy(&prev->chars[prev->size], cur->chars, cur->size);
  prev->size += cur->size;
  prev->chars[prev->size] = '\0';

  buf_delete_line(b, y);
}
