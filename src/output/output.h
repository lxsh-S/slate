#ifndef OUTPUT_H
#define OUTPUT_H

#include "../editor_types.h"
#include "../terminal/terminal.h"
// prototypes
void editorSetStatusMessage(Editor *ed, const char *fmt, ...);
void editorRefreshScreen(Editor *ed);

#endif // !OUTPUT_H
