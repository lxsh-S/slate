#include "terminal.h"
#include "../file/file.h"
#include "../read_input/keyboard.h"
#include "termios.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <termios.h>
#include <unistd.h>

static struct termios orig_termios;

int is_separator(int c) {
  return isspace(c) || c == '\0' || strchr(",.()+-/*=~%<>[];", c) != NULL;
}

void editorUpdateSyntax(Editor *ed, erow *row) {
  row->hl = realloc(row->hl, row->rsize);
  memset(row->hl, HL_NORMAL, row->rsize);

  if (ed->syntax == NULL) {
    return;
  }

  char **keywords = ed->syntax->keywords;

  char *scs = ed->syntax->singleline_comment_start;
  char *mcs = ed->syntax->multiline_comment_start;
  char *mce = ed->syntax->multiline_comment_end;

  int scs_len = scs ? strlen(scs) : 0;
  int mcs_len = mcs ? strlen(mcs) : 0;
  int mce_len = mce ? strlen(mce) : 0;

  int prev_sep = 1;
  int in_string = 0;
  int in_comment = (row->idx > 0 && ed->row[row->idx - 1].hl_open_comment);

  int i = 0;
  while (i < row->rsize) {
    char c = row->render[i];
    unsigned char prev_hl = (i > 0) ? row->hl[i - 1] : HL_NORMAL;

    if (scs_len && !in_string && !in_comment) {
      if (!strncmp(&row->render[i], scs, scs_len)) {
        memset(&row->hl[i], HL_COMMENT, row->rsize - i);
        break;
      }
    }

    if (mcs_len && mce_len && !in_string) {
      if (in_comment) {
        row->hl[i] = HL_MLCOMMENT;

        if (!strncmp(&row->render[i], mce, mce_len)) {
          memset(&row->hl[i], HL_MLCOMMENT, mce_len);
          i += mce_len;
          in_comment = 0;
          prev_sep = 1;
          continue;
        } else {
          i++;
          continue;
        }
      } else if (!strncmp(&row->render[i], mcs, mcs_len)) {
        memset(&row->hl[i], HL_MLCOMMENT, mcs_len);
        i += mcs_len;
        in_comment = 1;
        continue;
      }
    }

    if (ed->syntax->flags & HL_HIGHLIGHT_STRINGS) {
      if (in_string) {
        row->hl[i] = HL_STRING;

        if (c == '\\' && i + 1 < row->rsize) {
          row->hl[i + 1] = HL_STRING;
          i += 2;
          continue;
        }

        if (c == in_string) {
          in_string = 0;
        }
        i++;
        prev_sep = 1;
        continue;
      } else if (c == '"' || c == '\'') {
        in_string = c;
        row->hl[i] = HL_STRING;
        i++;
        continue;
      }
    }

    if (ed->syntax->flags & HL_HIGHLIGHT_NUMBERS) {
      if ((isdigit(c) && (prev_sep || prev_hl == HL_NUMBER)) ||
          (c == '.' && prev_hl == HL_NUMBER)) {
        row->hl[i] = HL_NUMBER;
        i++;
        prev_sep = 0;
        continue;
      }
    }

    if (prev_sep) {
      int j;
      for (j = 0; keywords[j]; j++) {
        int klen = strlen(keywords[j]);
        int kw2 = keywords[j][klen - 1] == '|';
        if (kw2) {
          klen--;
        }

        if (i + klen <= row->rsize &&
            !strncmp(&row->render[i], keywords[j], klen) &&
            is_separator(row->render[i + klen])) {

          memset(&row->hl[i], kw2 ? HL_KEYWORD2 : HL_KEYWORD1, klen);
          i += klen;
          break;
        }
      }

      if (keywords[j] != NULL) {
        prev_sep = 0;
        continue;
      }
    }

    prev_sep = is_separator(c);
    i++;
  }

  int changed = (row->hl_open_comment != in_comment);
  row->hl_open_comment = in_comment;

  if (changed && row->idx + 1 < ed->numrows) {
    editorUpdateSyntax(ed, &ed->row[row->idx + 1]);
  }
}

int getCursorPosition(int *rows, int *cols) {

  char buf[32];
  unsigned int i = 0;

  if (write(STDOUT_FILENO, "\x1b[6n", 4) != 4)
    return -1;

  while (i < sizeof(buf) - 1) {
    if (read(STDIN_FILENO, &buf[i], 1) != 1)
      break;

    // we read till R char
    if (buf[i] == 'R')
      break;
    i++;
  }

  // assign to final byte of
  // array
  buf[i] = '\0';

  // parse
  // make sure tht it responded
  // with escape sequenc
  if (buf[0] != '\x1b' || buf[1] != '[')
    return -1;
  if (sscanf(&buf[2], "%d;%d", rows, cols) != 2)
    return -1;

  return 0;

  printf("\r\n&buf[1]: '%s'\r\n", &buf[1]);

  printf("\r\n");

  char c;

  while (read(STDIN_FILENO, &c, 1) == 1) {
    if (iscntrl(c)) {
      printf("%d\r\n", c);
    } else {
      printf("%d ('%c')\r\n", c, c);
    }
  }

  editorReadKey();

  return -1;
}

int getWindowSize(int *rows, int *cols) {
  struct winsize ws;

  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1 || ws.ws_col == 0) {
    // fallback method for getting screensize
    // using a very big value so tht we forsure
    // reach the bottom right
    if (write(STDOUT_FILENO, "\x1b[999C\x1b[999B", 12) != 12)
      return getCursorPosition(rows, cols);
  } else {
    *cols = ws.ws_col;
    *rows = ws.ws_row;
    return 0; // no error got the terminal screen size
  }
  return 0;
}

void abAppend(struct abuf *ab, const char *s, int len) {
  char *new = realloc(ab->b, ab->len + len);

  if (new == NULL)
    return;

  memcpy(&new[ab->len], s, len);
  ab->b = new;
  ab->len += len;
}

void abFree(struct abuf *ab) { free(ab->b); }

void die(const char *s) {
  write(STDOUT_FILENO, "\x1b[2J", 4);
  write(STDOUT_FILENO, "\x1b[H", 3);

  perror(s);
  exit(1);
}

void disableRawMode(void) {
  if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios) == -1)
    die("tcsetattr");
}

void cleanup(void) { disableRawMode(); }

void enableRawMode(Editor *ed) {
  if (tcgetattr(STDIN_FILENO, &ed->orig_termios) == -1)
    die("tcgetattr");

  atexit(cleanup);

  struct termios raw = ed->orig_termios;

  raw.c_iflag &= ~(ICRNL | IXON | ISTRIP | BRKINT | INPCK);

  raw.c_oflag &= ~(OPOST);

  raw.c_lflag &= ~(ECHO | ICANON | ISIG | IEXTEN);

  raw.c_cc[VMIN] = 0;
  raw.c_cc[VTIME] = 1;

  if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1)
    die("tcsetattr");
}

int editorRowCxToRx(erow *row, int cx) {
  int rx = 0;

  int j;

  for (j = 0; j < cx; j++) {
    if (row->chars[j] == '\t') {
      rx += (SLATE_TAB_STOP - 1) - (rx % SLATE_TAB_STOP);
    }
    rx++;
  }
  return rx;
}

int editorRowRxToCx(erow *row, int rx) {
  int cur_rx = 0;
  int cx;
  for (cx = 0; cx < row->size; cx++) {
    if (row->chars[cx] == '\t') {
      cur_rx += (SLATE_TAB_STOP - 1) - (cur_rx % SLATE_TAB_STOP);
    }

    cur_rx++;

    if (cur_rx > rx) {
      return cx;
    }
  }
  return cx;
}

void editorUpdateRow(Editor *ed, erow *row) {
  int tabs = 0;

  int j;

  for (j = 0; j < row->size; j++) {
    if (row->chars[j] == '\t')
      tabs++;
  }

  free(row->render);
  row->render = malloc(row->size + tabs * (SLATE_TAB_STOP - 1) + 1);

  int idx = 0;

  for (j = 0; j < row->size; j++) {
    if (row->chars[j] == '\t') {
      row->render[idx++] = ' ';
      while (idx % SLATE_TAB_STOP != 0)
        row->render[idx++] = ' ';
    } else {
      row->render[idx++] = row->chars[j];
    }
  }

  row->render[idx] = '\0';
  row->rsize = idx;

  editorUpdateSyntax(ed, row);
}

void editorInsertRow(Editor *ed, int at, char *s, size_t len) {

  if (at < 0 || at > ed->numrows) {
    return;
  }

  ed->row = realloc(ed->row, sizeof(erow) * (ed->numrows + 1));

  memmove(&ed->row[at + 1], &ed->row[at], sizeof(erow) * (ed->numrows - at));

  for (int j = at + 1; j <= ed->numrows; j++) {
    ed->row[j].idx++;
  }

  ed->row[at].idx = at;

  ed->row[at].size = len;
  ed->row[at].chars = malloc(len + 1);
  if (ed->row[at].chars == NULL)
    die("malloc");
  memcpy(ed->row[at].chars, s, len);
  ed->row[at].chars[len] = '\0';

  ed->row[at].rsize = 0;
  ed->row[at].render = NULL;
  ed->row[at].hl = NULL;

  ed->row[at].hl_open_comment = 0;

  editorUpdateRow(ed, &ed->row[at]);

  ed->numrows++;
  ed->dirty++;
}

void editorFreeRow(erow *row) {
  free(row->render);
  free(row->chars);
  free(row->hl);
}

void editorDelRow(Editor *ed, int at) {
  if (at < 0 || at >= ed->numrows) {
    return;
  }

  editorFreeRow(&ed->row[at]);
  memmove(&ed->row[at], &ed->row[at + 1],
          sizeof(erow) * (ed->numrows - at - 1));

  for (int j = at; j < ed->numrows - 1; j++) {
    ed->row[j].idx--;
  }

  ed->numrows--;
  ed->dirty++;
}

void editorRowInsertChar(Editor *ed, erow *row, int at, int c) {
  if (at < 0 || at > row->size) {
    at = row->size;
  }

  row->chars = realloc(row->chars, row->size + 2);
  memmove(&row->chars[at + 1], &row->chars[at], row->size - at + 1);
  row->size++;
  row->chars[at] = c;
  editorUpdateRow(ed, row);

  ed->dirty++;
}

void editorRowAppendString(Editor *ed, erow *row, char *s, size_t len) {
  row->chars = realloc(row->chars, row->size + len + 1);
  memcpy(&row->chars[row->size], s, len);

  row->size += len;
  row->chars[row->size] = '\0';
  editorUpdateRow(ed, row);
  ed->dirty++;
}

void editorInsertNewline(Editor *ed) {
  if (ed->cx == 0) {
    editorInsertRow(ed, ed->cy, "", 0);
  } else {
    erow *row = &ed->row[ed->cy];
    editorInsertRow(ed, ed->cy + 1, &row->chars[ed->cx], row->size - ed->cx);
    row = &ed->row[ed->cy];
    row->size = ed->cx;
    row->chars[row->size] = '\0';
    editorUpdateRow(ed, row);
  }

  ed->cy++;
  ed->cx = 0;
}

void editorRowDelChar(Editor *ed, erow *row, int at) {
  if (at < 0 || at >= row->size) {
    return;
  }

  memmove(&row->chars[at], &row->chars[at + 1], row->size - at);

  row->size--;
  editorUpdateRow(ed, row);
  ed->dirty++;
}

void editorInsertChar(Editor *ed, int c) {
  if (ed->cy == ed->numrows) {
    editorInsertRow(ed, ed->numrows, "", 0);
  }

  editorRowInsertChar(ed, &ed->row[ed->cy], ed->cx, c);
  ed->cx++;
}

void editorDelChar(Editor *ed) {
  if (ed->cy == ed->numrows) {
    return;
  }

  if (ed->cx == 0 && ed->cy == 0) {
    return;
  }

  erow *row = &ed->row[ed->cy];

  if (ed->cx > 0) {
    editorRowDelChar(ed, row, ed->cx - 1);
    ed->cx--;
  } else {
    ed->cx = ed->row[ed->cy - 1].size;
    editorRowAppendString(ed, &ed->row[ed->cy - 1], row->chars, row->size);

    editorDelRow(ed, ed->cy);
    ed->cy--;
  }
}

void initEditor(Editor *ed) {
  ed->cx = 0;
  ed->cy = 0;
  ed->rx = 0;
  ed->rowoff = 0;
  ed->coloff = 0;
  ed->numrows = 0;
  ed->row = NULL;
  ed->dirty = 0;
  ed->filename = NULL;
  ed->statusmsg[0] = '\0';
  ed->statusmsg_time = 0;
  ed->syntax = NULL;

  if (getWindowSize(&ed->screenrows, &ed->screencolumns) == -1)
    die("getWindowSize");

  ed->screenrows -= 2;
}

int editorSyntaxToColor(int hl) {
  switch (hl) {

  case HL_COMMENT:
  case HL_MLCOMMENT:
    return 36;

  case HL_KEYWORD1:
    return 33;

  case HL_KEYWORD2:
    return 32;

  case HL_STRING:
    return 35;

  case HL_NUMBER:
    return 31;

  case HL_MATCH:
    return 34;
  default:
    return 37;
  }
}

void editorSelectSyntaxHighlight(Editor *ed) {
  ed->syntax = NULL;

  if (ed->filename == NULL) {
    return;
  }

  char *ext = strrchr(ed->filename, '.');

  for (unsigned int j = 0; j < HLDB_ENTRIES; j++) {
    struct editorSyntax *s = &HLDB[j];
    unsigned int i = 0;

    while (s->filematch[i]) {
      int is_ext = (s->filematch[i][0] == '.');

      if ((is_ext && ext && !strcmp(ext, s->filematch[i])) ||
          (!is_ext && strstr(ed->filename, s->filematch[i]))) {
        ed->syntax = s;

        int filerow;
        for (filerow = 0; filerow < ed->numrows; filerow++) {
          editorUpdateSyntax(ed, &ed->row[filerow]);
        }
        return;
      }

      i++;
    }
  }
}
