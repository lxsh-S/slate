#include "../src/file/file.h"
#include "../src/output/output.h"
#include "../src/read_input/keyboard.h"
#include "../src/terminal/terminal.h"

#define CTRL_KEY(k) ((k) & 0x1f)

int main(int argc, char *argv[]) {

  Editor ed;
  // enable the raw mode
  enableRawMode();

  // initialze editor once, not every frame
  initEditor(&ed);

  if (argc >= 2) {
    editorOpen(&ed, argv[1]);
  }

  editorSetStatusMessage(&ed,
                         "HELP: Ctrl-S = save | Ctrl-Q = quit | Ctrl-F = find");

  while (1) {
    editorProcessKeypress(&ed);

    // clear the scrn
    editorRefreshScreen(&ed);
  }
}
