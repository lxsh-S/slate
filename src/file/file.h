#ifndef FILE_H
#define FILE_H

#define HL_HIGHLIGHT_NUMBERS (1 << 0)
#define HL_HIGHLIGHT_STRINGS (1 << 1)

#include "../editor_types.h"
struct editorSyntax {
  char *filetype;
  char **filematch;
  char **keywords;
  char *singleline_comment_start;
  char *multiline_comment_start;
  char *multiline_comment_end;
  int flags;
};

#define HLDB_ENTRIES (sizeof(HLDB) / sizeof(HLDB[0]))

extern struct editorSyntax HLDB[1];

#include "../terminal/terminal.h"

void editorOpen(Editor *ed, char *filename);
void editorSave(Editor *ed);

#endif // !FILE_H
