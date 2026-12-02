#ifndef TERMINAL_H
#define TERMINAL_H

#include "../file/file.h"

#include <stdio.h>
#include <termios.h>
#include <time.h>

#define _BSD_SOURCE
#define _GNU_SCOURCE

typedef struct erow {
  int idx;
  int size;
  int rsize;
  char *chars;
  char *render;
  unsigned char *hl;
  int hl_open_comment;
} erow;

struct editorConfig {
  int cx, cy;
  int rx;
  int rowoff;
  int coloff;
  int screenrows;
  int screencolumns;
  int numrows;
  erow *row;
  int dirty;
  char *filename;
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

void editorInsertRow(int at, char *s, size_t len);

extern struct editorConfig E;

struct abuf {
  char *b;
  int len;
};

void editorUpdateSyntax(erow *row);
int editorSyntaxToColor(int hl);
void editorSelectSyntaxHighlight(void);

int editorRowCxToRx(erow *row, int cx);
int editorRowRxToCx(erow *row, int rx);

void abAppend(struct abuf *ab, const char *s, int len);

void abFree(struct abuf *ab);

void editorRowInsertChar(erow *row, int at, int c);
void editorInsertChar(int c);
void editorRowDelChar(erow *row, int at);
void editorDelChar();

void editorInsertNewline();

// represents an emty buf
// acts as cunstructor for
// abuf
#define ABUF_INIT {NULL, 0}

#define SLATE_TAB_STOP 8

#define SLATE_QUIT_TIMES 3

void die(const char *s);

void initEditor();

void disableRawMode();

void enableRawMode();

#endif // !TERMINAL_H
