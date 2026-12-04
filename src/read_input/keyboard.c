#include "keyboard.h"
#include "../file/file.h"
#include "../output/output.h"
#include "../search/find.h"
#include "../terminal/terminal.h"

#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>

#ifndef CTRL_KEY
#define CTRL_KEY(k) ((k) & 0x1f)
#endif

int editorReadKey() {
  int nread;
  char c;

  while ((nread = read(STDIN_FILENO, &c, 1)) != 1) {
    if (nread == -1 && errno != EAGAIN)
      die("read");
  }

  if (c == '\x1b') {
    char seq[3];

    if (read(STDIN_FILENO, &seq[0], 1) != 1)
      return '\x1b';
    if (read(STDIN_FILENO, &seq[1], 1) != 1)
      return '\x1b';

    if (seq[0] == '[') {
      if (seq[1] >= '0' && seq[1] <= '9') {
        if (read(STDIN_FILENO, &seq[2], 1) != 1)
          return '\x1b';

        if (seq[2] == '~') {
          switch (seq[1]) {
          case '1':
            return HOME_KEY;
          case '3':
            return DEL_KEY;
          case '4':
            return END_KEY;
          case '5':
            return PAGE_UP;
          case '6':
            return PAGE_DOWN;
          case '7':
            return HOME_KEY;
          case '8':
            return END_KEY;
          }
        }
      } else {

        switch (seq[1]) {
        case 'A':
          return ARROW_UP;
        case 'B':
          return ARROW_DOWN;
        case 'C':
          return ARROW_RIGHT;
        case 'D':
          return ARROW_LEFT;
        case 'H':
          return HOME_KEY;
        case 'F':
          return END_KEY;
        }
      }
    } else if (seq[0] == 'O') {
      switch (seq[1]) {
      case 'H':
        return HOME_KEY;
      case 'F':
        return END_KEY;
      }
    }

    return '\x1b';
  } else {
    return c;
  }
}

char *editorPrompt(Editor *ed, char *prompt,
                   void (*callback)(Editor *, char *, int)) {
  size_t bufsize = 128;
  char *buf = malloc(bufsize);

  size_t buflen = 0;
  buf[0] = '\0';

  while (1) {
    editorSetStatusMessage(ed, prompt, buf);
    editorRefreshScreen(ed);

    int c = editorReadKey();

    if (c == DEL_KEY || c == CTRL_KEY('h') || c == BACKSPACE) {
      if (buflen != 0)
        buf[--buflen] = '\0';
    } else if (c == '\x1b') {
      editorSetStatusMessage(ed, "");
      if (callback) {
        callback(ed, buf, c);
      }
      free(buf);
      return NULL;
    } else if (c == '\r') {
      if (buflen != 0) {
        editorSetStatusMessage(ed, "");
        if (callback) {
          callback(ed, buf, c);
        }
        return buf;
      }
    } else if (!iscntrl(c) && c < 128) {
      if (buflen == bufsize - 1) {
        bufsize *= 2;
        buf = realloc(buf, bufsize);
      }
      buf[buflen++] = c;
      buf[buflen] = '\0';
    }

    if (callback) {
      callback(ed, buf, c);
    }
  }
}

void editorMoveCursor(Editor *ed, int key) {

  erow *row =
      (ed->cy >= buf_line_count(ed->buf)) ? NULL : buf_row(ed->buf, ed->cy);

  switch (key) {
  case ARROW_LEFT:
    if (ed->cx > 0) {
      ed->cx--;
    } else if (ed->cy > 0) {
      ed->cy--;
      ed->cx = buf_row(ed->buf, ed->cy)->size;
    }
    break;
  case ARROW_RIGHT:
    // horizonal scrolling
    // but limited
    if (row && ed->cx < row->size) {
      ed->cx++;
    } else if (row && ed->cx == row->size) {
      ed->cy++;
      ed->cx = 0;
    }

    // breal for compiler warnings
    break;
  case ARROW_UP:
    if (ed->cy > 0)
      ed->cy--;
    break;
  case ARROW_DOWN:
    if (ed->cy < buf_line_count(ed->buf))
      ed->cy++;
    break;
  }

  row = (ed->cy >= buf_line_count(ed->buf)) ? NULL : buf_row(ed->buf, ed->cy);
  int rowlen = row ? row->size : 0;
  if (ed->cx > rowlen) {
    ed->cx = rowlen;
  }
}

void editorProcessKeypress(Editor *ed) {

  static int quit_times = SLATE_QUIT_TIMES;

  int c = editorReadKey();

  switch (c) {

  case '\r':
    editorInsertNewline(ed);
    break;

  case CTRL_KEY('q'):

    if (buf_dirty(ed->buf) && quit_times > 0) {
      editorSetStatusMessage(ed,
                             "WARNING!!! File has unsaved changes. "
                             "Press Ctrl-Q %d more times to quit.",
                             quit_times);

      quit_times--;
      return;
    }

    write(STDOUT_FILENO, "\x1b[2J", 4);
    write(STDOUT_FILENO, "\x1b[H", 3);
    exit(0);
    break;

  case CTRL_KEY('s'):
    editorSave(ed);
    break;

  case HOME_KEY:
    ed->cx = 0;
    break;

  case END_KEY:
    if (ed->cy < buf_line_count(ed->buf))
      ed->cx = buf_row(ed->buf, ed->cy)->size;
    break;

  case CTRL_KEY('f'):
    editorFind();
    break;

  case BACKSPACE:
  case CTRL_KEY('h'):
  case DEL_KEY:
    if (c == DEL_KEY) {
      editorMoveCursor(ed, ARROW_RIGHT);
    }
    editorDelChar(ed);
    break;

  case PAGE_UP:
  case PAGE_DOWN: {
    if (c == PAGE_UP) {
      ed->cy = ed->rowoff;

    } else if (c == PAGE_DOWN) {

      ed->cy = ed->rowoff + ed->screenrows - 1;

      if (ed->cy > buf_line_count(ed->buf))
        ed->cy = buf_line_count(ed->buf);
    }
    int times = ed->screenrows;
    while (times--)
      editorMoveCursor(ed, c == PAGE_UP ? ARROW_UP : ARROW_DOWN);
  } break;

  case ARROW_UP:
  case ARROW_DOWN:
  case ARROW_LEFT:
  case ARROW_RIGHT:
    editorMoveCursor(ed, c);
    break;

  case CTRL_KEY('l'):
  case '\x1b':
    break;

  default:
    editorInsertChar(ed, c);
    break;
  }

  quit_times = SLATE_QUIT_TIMES;
}
