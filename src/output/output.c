#include "output.h"
#include "../read_input/keyboard.h"
#include "../terminal/terminal.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

// VERSION
#define SLATE_VERSION "0.0.1<alpha>"

void editorScroll(Editor *ed) {
  ed->rx = 0;

  if (ed->cy < buf_line_count(ed->buf)) {
    ed->rx = editorRowCxToRx(buf_row(ed->buf, ed->cy), ed->cx);
  }

  if (ed->cy < ed->rowoff) {
    ed->rowoff = ed->cy;
  }
  if (ed->cy >= ed->rowoff + ed->screenrows) {
    ed->rowoff = ed->cy - ed->screenrows + 1;
  }

  if (ed->rx < ed->coloff) {
    ed->coloff = ed->rx;
  }
  if (ed->rx >= ed->coloff + ed->screencolumns) {
    ed->coloff = ed->rx - ed->screencolumns + 1;
  }
}

// like the base nvim well aslo draw `~` to the screen
void editorDrawRows(Editor *ed, struct abuf *ab) {
  int y;

  for (y = 0; y < ed->screenrows; y++) {

    int filerow = y + ed->rowoff;

    if (filerow >= buf_line_count(ed->buf)) {
      if (buf_line_count(ed->buf) == 0 && y == ed->screenrows / 3) {
        char welcome[80];
        int welcomelen = snprintf(welcome, sizeof(welcome),
                                  "Slate editor -- version %s", SLATE_VERSION);
        if (welcomelen > ed->screencolumns)
          welcomelen = ed->screencolumns;

        int padding = (ed->screencolumns - welcomelen) / 2;
        if (padding) {
          abAppend(ab, "~", 1);
          padding--;
        }
        while (padding--)
          abAppend(ab, " ", 1);

        abAppend(ab, welcome, welcomelen);
      } else {
        abAppend(ab, "~", 1);
      }
    } else {

      erow *row = buf_row(ed->buf, filerow);

      int len = row->rsize - ed->coloff;
      if (len < 0)
        len = 0;

      if (len > ed->screencolumns) {
        len = ed->screencolumns;
      }

      char *c = &row->render[ed->coloff];
      unsigned char *hl = &row->hl[ed->coloff];
      int current_color = -1;
      int j;

      for (j = 0; j < len; j++) {

        if (iscntrl(c[j])) {
          char sym = (c[j] <= 26) ? '@' + c[j] : '?';

          abAppend(ab, "\x1b[7m", 4);
          abAppend(ab, &sym, 1);
          abAppend(ab, "\x1b[m", 3);

          if (current_color != -1) {
            char buf[16];
            int clen = snprintf(buf, sizeof(buf), "\x1b[%dm", current_color);

            abAppend(ab, buf, clen);
          }

        } else if (hl[j] == HL_NORMAL) {
          if (current_color != -1) {
            abAppend(ab, "\x1b[39m", 5);
            current_color = -1;
          }
          abAppend(ab, &c[j], 1);
        } else {
          int color = editorSyntaxToColor(hl[j]);
          if (color != current_color) {
            current_color = color;
            char buf[16];
            int clen = snprintf(buf, sizeof(buf), "\x1b[%dm", color);
            abAppend(ab, buf, clen);
          }
          abAppend(ab, &c[j], 1);
        }
      }
      abAppend(ab, "\x1b[39m", 5);
    }

    abAppend(ab, "\x1b[K", 3);
    abAppend(ab, "\r\n", 2);
  }
}

void editorDrawStatusBar(Editor *ed, struct abuf *ab) {
  abAppend(ab, "\x1b[7m", 4);

  char status[80];
  char rstatus[80];

  int len =
      snprintf(status, sizeof(status), "%20s - %d lines %s",
               ed->filename ? ed->filename : "[No Name :(]",
               buf_line_count(ed->buf), buf_dirty(ed->buf) ? "(modified)" : "");

  int rlen = snprintf(rstatus, sizeof(rstatus), "%s | %d/%d",
                      ed->syntax ? ed->syntax->filetype : "no ft", ed->cy + 1,
                      buf_line_count(ed->buf));

  if (len > ed->screencolumns) {
    len = ed->screencolumns;
  }

  abAppend(ab, status, len);

  while (len < ed->screencolumns) {
    if (ed->screencolumns - len == rlen) {
      abAppend(ab, rstatus, rlen);
      break;
    } else {
      abAppend(ab, " ", 1);
      len++;
    }
  }
  abAppend(ab, "\x1b[m", 3);
  abAppend(ab, "\r\n", 2);
}

void editorDrawMessageBar(Editor *ed, struct abuf *ab) {
  abAppend(ab, "\x1b[K", 3);

  int msglen = strlen(ed->statusmsg);

  if (msglen > ed->screencolumns) {
    msglen = ed->screencolumns;
  }

  if (msglen && time(NULL) - ed->statusmsg_time < 5) {
    abAppend(ab, ed->statusmsg, msglen);
  }
}

// as we have named it'll
// refresh the screen and
// lets clear the screen
void editorRefreshScreen(Editor *ed) {
  editorScroll(ed);

  struct abuf ab = ABUF_INIT;

  abAppend(&ab, "\x1b[?25l", 6);
  abAppend(&ab, "\x1b[H", 3);

  editorDrawRows(ed, &ab);
  editorDrawStatusBar(ed, &ab);
  editorDrawMessageBar(ed, &ab);

  char buf[32];
  snprintf(buf, sizeof(buf), "\x1b[%d;%dH", (ed->cy - ed->rowoff) + 1,
           (ed->rx - ed->coloff) + 1);
  abAppend(&ab, buf, strlen(buf));

  abAppend(&ab, "\x1b[?25h", 6);

  // single write than
  // using multiple
  // that cause flickering
  write(STDOUT_FILENO, ab.b, ab.len);
  abFree(&ab);
}

// status bar msg
void editorSetStatusMessage(Editor *ed, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(ed->statusmsg, sizeof(ed->statusmsg), fmt, ap);
  va_end(ap);
  ed->statusmsg_time = time(NULL);
}
