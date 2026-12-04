#ifndef TERMINAL_H
#define TERMINAL_H
#include "../buffer/buffer.h"
#include "../editor_types.h"

#include <stdio.h>
#include <termios.h>
#include <time.h>

#define _BSD_SOURCE
#define _GNU_SCOURCE

struct Editor {
  int cx, cy;
  int rx;
  int rowoff;
  int coloff;
  int screenrows;
  int screencolumns;
  char *filename;
  Buffer *buf;
  char statusmsg[80];
  time_t statusmsg_time;
  struct editorSyntax *syntax;

  struct termios orig_termios;
};

enum editorHighlight {
  HL_NORMAL = 0,
  HL_COMMENT,
  HL_MLCOMMENT,
  HL_KEYWORD1,
  HL_KEYWORD2,
  HL_STRING,
  HL_NUMBER,
  HL_MATCH,
};

#include "../file/file.h"

struct abuf {
  char *b;
  int len;
};

void editorUpdateRow(Editor *ed, erow *row);
void editorUpdateSyntax(Editor *ed, erow *row);
int editorSyntaxToColor(int hl);
void editorSelectSyntaxHighlight(Editor *ed);

int editorRowCxToRx(erow *row, int cx);
int editorRowRxToCx(erow *row, int rx);

void abAppend(struct abuf *ab, const char *s, int len);

void abFree(struct abuf *ab);

void editorRowInsertChar(Editor *ed, erow *row, int at, int c);
void editorInsertChar(Editor *ed, int c);
void editorRowDelChar(Editor *ed, erow *row, int at);
void editorDelChar(Editor *ed);

void editorInsertNewline(Editor *ed);

// represents an emty buf
// acts as cunstructor for
// abuf
#define ABUF_INIT {NULL, 0}

#define SLATE_TAB_STOP 8

#define SLATE_QUIT_TIMES 3

void die(const char *s);

void initEditor(Editor *ed);

void disableRawMode(void);

void enableRawMode(void);

#endif // !TERMINAL_H
