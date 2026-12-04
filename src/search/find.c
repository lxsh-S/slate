#include <stdlib.h>
#include <string.h>

#include "../read_input/keyboard.h"
#include "../terminal/terminal.h"

void editorFindCallback(Editor *ed, char *query, int key) {

  int n = buf_line_count(ed->buf);

  static int last_match = -1;
  static int direction = 1;

  static int saved_hl_line;
  static char *saved_hl = NULL;

  if (saved_hl) {

    erow *old = buf_row(ed->buf, saved_hl_line);

    if (old) {
      memcpy(old->hl, saved_hl, old->rsize);
    }
    free(saved_hl);
    saved_hl = NULL;
  }

  if (key == '\r' || key == '\x1b') {
    last_match = -1;
    direction = 1;
    return;
  } else if (key == ARROW_RIGHT || key == ARROW_DOWN) {
    direction = 1;
  } else if (key == ARROW_LEFT || key == ARROW_UP) {
    direction = -1;
  } else {
    last_match = -1;
    direction = 1;
  }

  if (last_match == -1) {
    direction = 1;
  }

  int current = last_match;

  int i;
  for (i = 0; i < n; i++) {
    current += direction;
    if (current == -1) {
      current = n - 1;
    } else if (current == n) {
      current = 0;
    }

    erow *row = buf_row(ed->buf, current);
    char *match = strstr(row->render, query);

    if (match) {
      last_match = current;
      ed->cy = current;
      ed->cx = editorRowRxToCx(row, match - row->render);
      ed->rowoff = n;

      saved_hl_line = current;
      saved_hl = malloc(row->rsize);
      memcpy(saved_hl, row->hl, row->rsize);

      memset(&row->hl[match - row->render], HL_MATCH, strlen(query));
      break;
    }
  }
}

void editorFind(Editor *ed) {

  int saved_cx = ed->cx;
  int saved_cy = ed->cy;
  int saved_coloff = ed->coloff;
  int saved_rowoff = ed->rowoff;

  char *query =
      editorPrompt(ed, "Search: %s (Use ESC to quit or Arrow/Enter to use)",
                   editorFindCallback);

  if (query) {
    free(query);
  } else {
    ed->cx = saved_cx;
    ed->cy = saved_cy;
    ed->coloff = saved_coloff;
    ed->rowoff = saved_rowoff;
  }
}
