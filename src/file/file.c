#define _POSIX_C_SOURCE 200809L

#include "file.h"
#include "../output/output.h"
#include "../read_input/keyboard.h"
#include "../terminal/terminal.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

char *editorRowsToString(Editor *ed, int *buflen) {
  int totlen = 0;
  int j;

  for (j = 0; j < buf_line_count(ed->buf); j++) {
    totlen += buf_row(ed->buf, j)->size + 1; //  ed->row[j].size + 1;
  }
  *buflen = totlen;

  char *buf = malloc(totlen);
  char *p = buf;
  for (j = 0; j < buf_line_count(ed->buf); j++) {
    memcpy(p, buf_row(ed->buf, j)->chars, buf_row(ed->buf, j)->size);
    p += buf_row(ed->buf, j)->size;
    *p = '\n';
    p++;
  }

  return buf;
}

void editorOpen(Editor *ed, char *filename) {

  free(ed->filename);
  ed->filename = strdup(filename);

  editorSelectSyntaxHighlight(ed);

  FILE *fp = fopen(filename, "r");

  if (!fp)
    die("fopen");

  char *line = NULL;
  size_t linecap = 0;
  ssize_t linelen;
  while ((linelen = getline(&line, &linecap, fp)) != -1) {
    while (linelen > 0 &&
           (line[linelen - 1] == '\n' || line[linelen - 1] == '\r'))
      linelen--;

    int n = buf_line_count(ed->buf);
    buf_insert_line(ed->buf, n, line, linelen);
    editorUpdateRow(ed, buf_row(ed->buf, n));
  }

  free(line);
  fclose(fp);
  buf_mark_clean(ed->buf);
}

void editorSave(Editor *ed) {
  if (ed->filename == NULL) {
    ed->filename = editorPrompt(ed, "Save as: %s or (ESC to cancel)", NULL);

    if (ed->filename == NULL) {
      editorSetStatusMessage(ed, "Save aborted..");
      return;
    }

    editorSelectSyntaxHighlight(ed);
  }

  int len;
  char *buf = editorRowsToString(ed, &len);

  int fd = open(ed->filename, O_RDWR | O_CREAT, 0644);
  if (fd != -1) {
    if (ftruncate(fd, len) != -1) {
      int written = 0;
      while (written < len) {
        ssize_t n = write(fd, buf + written, len - written);
        if (n <= 0)
          break;
        written += n;
      }

      if (written == len) {
        close(fd);
        free(buf);
        buf_mark_clean(ed->buf);
        editorSetStatusMessage(ed, "%d bytes written to disk", len);
        return;
      }
    }

    close(fd);
  }

  free(buf);
  editorSetStatusMessage(ed, "Cant save! I/O error: %s", strerror(errno));
}
// dont want a new file for everything so,
// FILETYPE

char *C_HL_extensions[] = {".c", ".h", ".cpp", ".zig", NULL};

char *C_HL_keywords[] = {"switch",    "if",      "while",   "for",    "break",
                         "continue",  "return",  "else",    "struct", "union",
                         "typedef",   "static",  "enum",    "class",  "case",
                         "int|",      "long|",   "double|", "float|", "char|",
                         "unsigned|", "signed|", "void|",   NULL};

struct editorSyntax HLDB[] = {
    {
        "c",
        C_HL_extensions,
        C_HL_keywords,
        "//",
        "/*",
        "*/",
        HL_HIGHLIGHT_NUMBERS | HL_HIGHLIGHT_STRINGS,
    },
};
