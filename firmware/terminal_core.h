#ifndef TERMINAL_CORE_H
#define TERMINAL_CORE_H

#define WIDTH 80
#define HEIGHT 24

#define STATE_NORMAL 0
#define STATE_ESCAPE 1
#define STATE_CSI 2

#define ATTR_NONE      0
#define ATTR_BOLD      (1 << 0)
#define ATTR_DIM       (1 << 1)
#define ATTR_UNDERLINE (1 << 2)
#define ATTR_INVERSE   (1 << 3)

typedef struct {char character; unsigned char attributes; unsigned char dirty;} Cell;

typedef struct {
  int cursor_x;
  int cursor_y;
  int saved_cursor_x;
  int saved_cursor_y;
  int stateCond;
  unsigned char current_attributes;
  int params[10];
  int param_present[10];
  int param_count;
  int current_param;
  int current_param_present;
  int scroll_top;
  int scroll_bottom;
  int auto_wrap;
  int private_mode;
  int origin_mode;
  int wrap_pending;} TerminalState;

#ifdef __cplusplus
extern "C" {
#endif
void terminal_reset(TerminalState *t, Cell screen[HEIGHT][WIDTH]);
void terminal_process_char(
  TerminalState *t,
  Cell screen[HEIGHT][WIDTH],
  char c
);
#ifdef __cplusplus
}
#endif
#endif
