#ifndef KEYBOARD_H
#define KEYBOARD_H

enum editorKey {
  BACKSPACE = 127,
  ARROW_LEFT = 1000,
  ARROW_RIGHT,
  ARROW_UP,
  ARROW_DOWN,
  PAGE_UP,
  PAGE_DOWN,
  HOME_KEY,
  END_KEY,
  DEL_KEY,
};
#include "../editor_types.h"
#include "../terminal/terminal.h"

void editorProcessKeypress(Editor *ed);

char *editorPrompt(Editor *ed, char *prompt,
                   void (*callback)(Editor *, char *, int));

int editorReadKey();

#endif // !KEYBOARD_H
#define KEYBOARD_H
