#include "terminal_core.h"
#include <string.h>

void screen_set_cell(Cell screen[HEIGHT][WIDTH], int x, int y, char c) {
  if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return;
  screen[y][x].character = c;
  screen[y][x].attributes = ATTR_NONE;
  screen[y][x].dirty = 1;
}

void screen_set_char(Cell screen[HEIGHT][WIDTH], int x, int y, char c) {screen_set_cell(screen, x, y, c);}

void screen_mark_row_dirty(Cell screen[HEIGHT][WIDTH], int y) {
  if (y < 0 || y >= HEIGHT) return;
  for (int x = 0; x < WIDTH; x++) screen[y][x].dirty = 1;
}

void screen_carriageReturn(TerminalState *t) {t->wrap_pending = 0; t->cursor_x = 0;}

void screen_set_cursor(TerminalState *t, int x, int y) {
  if (x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT) {
    t->cursor_x = x;
    t->cursor_y = y;
    t->wrap_pending = 0;
  }
}

void screen_clear(TerminalState *t, Cell screen[HEIGHT][WIDTH]) {
  for (int y = 0; y < HEIGHT; y++) for (int x = 0; x < WIDTH; x++) screen_set_cell(screen, x, y, ' ');
  screen_set_cursor(t, 0, 0);
}

void screen_clear_line(Cell screen[HEIGHT][WIDTH], int line) {
  if (line < 0 || line >= HEIGHT) return;
  for (int x = 0; x < WIDTH; x++) screen_set_cell(screen, x, line, ' ');
}

void screen_scroll(Cell screen[HEIGHT][WIDTH]) {
  for (int y = 1; y < HEIGHT; y++) memcpy(screen[y - 1], screen[y], WIDTH * sizeof(Cell));
  for (int x = 0; x < WIDTH; x++) screen_set_cell(screen, x, HEIGHT - 1, ' ');
  for (int y = 0; y < HEIGHT; y++) screen_mark_row_dirty(screen,y);
}

void screen_scroll_up(TerminalState *t, Cell screen[HEIGHT][WIDTH], int amount) {
  int region_height = t->scroll_bottom - t->scroll_top + 1;
  if (amount < 0) amount = 0;
  if (amount > region_height) amount = region_height;
  if (amount == 0) return;
  int rows_to_move = region_height - amount;
  memmove(&screen[t->scroll_top], &screen[t->scroll_top + amount], rows_to_move * WIDTH * sizeof(Cell));
  for (int y = t->scroll_top; y <= t->scroll_bottom; y++) screen_mark_row_dirty(screen, y);
  for (int y = t->scroll_bottom - amount + 1; y <= t->scroll_bottom; y++) screen_clear_line(screen, y);
}

void screen_scroll_down(TerminalState *t, Cell screen[HEIGHT][WIDTH], int amount) {
  int region_height = t->scroll_bottom - t->scroll_top + 1;
  if (amount < 0) amount = 0;
  if (amount > region_height) amount = region_height;
  if (amount == 0) return;
  int rows_to_move = region_height - amount;
  memmove(&screen[t->scroll_top + amount], &screen[t->scroll_top], rows_to_move * WIDTH * sizeof(Cell));
  for (int y = t->scroll_top; y <= t->scroll_bottom; y++) screen_mark_row_dirty(screen, y);
  for (int y = t->scroll_top; y < t->scroll_top + amount; y++) screen_clear_line(screen, y);
}

void screen_advance_line(TerminalState *t, Cell screen[HEIGHT][WIDTH]) {
  if (t->cursor_x < 0 || t->cursor_x >= WIDTH || t->cursor_y < 0 || t->cursor_y >= HEIGHT) return;
  if (t->cursor_y == t->scroll_bottom) screen_scroll_up(t, screen, 1);
  else if (t->cursor_y == HEIGHT - 1) screen_scroll(screen);
  else t->cursor_y++;
}

void screen_reverse_index(TerminalState *t, Cell screen[HEIGHT][WIDTH]) {
  if (t->cursor_x < 0 || t->cursor_x >= WIDTH || t->cursor_y < 0 || t->cursor_y >= HEIGHT) return;
  if (t->cursor_y == t->scroll_top) screen_scroll_down(t, screen, 1);
  else if (t->cursor_y > 0) t->cursor_y--;
}

void screen_newline(TerminalState *t, Cell screen[HEIGHT][WIDTH]) {
  t->cursor_x = 0;
  screen_advance_line(t, screen);
}

void screen_backspace(TerminalState *t, Cell screen[HEIGHT][WIDTH]) {
  if (t->cursor_x > 0 && t->cursor_x < WIDTH) {
    t->cursor_x--;
    screen_set_char(screen, t->cursor_x, t->cursor_y, ' ');
  }
}

void screen_home(TerminalState *t) {
  int y = t->origin_mode ? t->scroll_top : 0;
  screen_set_cursor(t, 0, y);
}

void screen_put_char(TerminalState *t, Cell screen[HEIGHT][WIDTH], char c) {
  if (t->cursor_x < 0 || t->cursor_x >= WIDTH || t->cursor_y < 0 || t->cursor_y >= HEIGHT) return;
  if (c == '\n') {
    screen_newline(t, screen);
    return;
  }
  if (c == '\r') {
    screen_carriageReturn(t);
    return;
  }
  if (c == '\b') {
    screen_backspace(t, screen);
    return;
  }
  if (t->wrap_pending && t->auto_wrap) {
    t->cursor_x = 0;
    screen_advance_line(t, screen);       
    t->wrap_pending = 0;
  }
  screen_set_cell(screen, t->cursor_x, t->cursor_y, c);
  screen[t->cursor_y][t->cursor_x].attributes = t->current_attributes;
  screen[t->cursor_y][t->cursor_x].dirty = 1;
  if (t->cursor_x < WIDTH - 1) t->cursor_x++;
  else if (t->auto_wrap) t->wrap_pending = 1;
}

void screen_erase_display(TerminalState *t, Cell screen[HEIGHT][WIDTH], int mode) {
  if (mode == 0) {
    for (int x = t->cursor_x; x < WIDTH; x++) screen_set_cell(screen, x, t->cursor_y, ' ');
    for (int y = t->cursor_y + 1; y < HEIGHT; y++) screen_clear_line(screen, y);
  }
  else if (mode == 1) {
    for (int y = 0; y < t->cursor_y; y++) screen_clear_line(screen, y);
    for (int x = 0; x <= t->cursor_x; x++) screen_set_cell(screen, x, t->cursor_y, ' ');
  }
  else if (mode == 2) for (int y = 0; y < HEIGHT; y++) screen_clear_line(screen, y);
}

void screen_erase_line(TerminalState *t, Cell screen[HEIGHT][WIDTH], int mode) {
  if (mode == 0) for (int x = t->cursor_x; x < WIDTH; x++) screen_set_cell(screen, x, t->cursor_y, ' ');
  else if (mode == 1) for (int x = 0; x <= t->cursor_x; x++) screen_set_cell(screen, x, t->cursor_y, ' ');
  else if (mode == 2) screen_clear_line(screen, t->cursor_y);
}

void screen_move_cursor(TerminalState *t, char direction, int amount) {
   if (direction == 'A' || direction == 'B') {
    int min_y = t->origin_mode ? t->scroll_top : 0;
    int max_y = t->origin_mode ? t->scroll_bottom : HEIGHT - 1;
    int new_y = direction == 'A' ? t->cursor_y - amount : t->cursor_y + amount;
    if (new_y < min_y) new_y = min_y;
    if (new_y > max_y) new_y = max_y;
    screen_set_cursor(t, t->cursor_x, new_y);
  }
  else if (direction == 'C') {
    int new_x = t->cursor_x + amount;
    if (new_x < 0) new_x = 0;
    if (new_x >= WIDTH) new_x = WIDTH - 1;
    screen_set_cursor(t, new_x, t->cursor_y);
  }
  else if (direction == 'D') {
    int new_x = t->cursor_x - amount;
    if (new_x < 0) new_x = 0;
    if (new_x >= WIDTH) new_x = WIDTH - 1;
    screen_set_cursor(t, new_x, t->cursor_y);
  }
}

void screen_move_cursor_nextline(TerminalState *t, int amount) {
  int min_y = t->origin_mode ? t->scroll_top : 0;
  int max_y = t->origin_mode ? t->scroll_bottom : HEIGHT - 1;
  int new_y = t->cursor_y + amount;
  if (new_y < min_y) new_y = min_y;
  if (new_y > max_y) new_y = max_y;
  screen_set_cursor(t, 0, new_y);
}

void screen_move_cursor_previousline(TerminalState *t, int amount) {
  int min_y = t->origin_mode ? t->scroll_top : 0;
  int max_y = t->origin_mode ? t->scroll_bottom : HEIGHT - 1;
  int new_y = t->cursor_y - amount;
  if (new_y < min_y) new_y = min_y;
  if (new_y > max_y) new_y = max_y;
  screen_set_cursor(t, 0, new_y);
}

void screen_move_cursor_tocolumn(TerminalState *t, int amount) {
  amount--;
  if (amount < 0) amount = 0;
  if (amount >= WIDTH) amount = WIDTH - 1;
  screen_set_cursor(t, amount, t->cursor_y);
}

void screen_move_cursor_torow(TerminalState *t, int amount) {
  int new_y = t->origin_mode ? t->scroll_top + amount - 1 : amount - 1;
  int min_y = t->origin_mode ? t->scroll_top : 0;
  int max_y = t->origin_mode ? t->scroll_bottom : HEIGHT - 1;
  if (new_y < min_y) new_y = min_y;
  if (new_y > max_y) new_y = max_y;
  screen_set_cursor(t, t->cursor_x, new_y);
}

void screen_move_cursor_position(TerminalState *t, int row, int column) {
  int actual_y;
  if (t->origin_mode) {
    int region_height = t->scroll_bottom - t->scroll_top + 1;
    if (row < 1) row = 1;
    if (row > region_height) row = region_height;
    actual_y = t->scroll_top + row - 1;
  }
  else {
    if (row < 1) row = 1;
    if (row > HEIGHT) row = HEIGHT;
    actual_y = row - 1;
  }
  if (column < 1) column = 1;
  if (column > WIDTH) column = WIDTH;
  screen_set_cursor(t, column - 1, actual_y);
}

void screen_insert_chars(TerminalState *t, Cell screen[HEIGHT][WIDTH], int amount) {
  if (t->cursor_y < 0 || t->cursor_y >= HEIGHT || t->cursor_x < 0 || t->cursor_x >= WIDTH) return;
  if (amount <= 0) return;
  if (amount > WIDTH - t->cursor_x) amount = WIDTH - t->cursor_x;
  int chars_to_move = WIDTH - t->cursor_x - amount;
  memmove(&screen[t->cursor_y][t->cursor_x + amount], &screen[t->cursor_y][t->cursor_x], chars_to_move * sizeof(Cell));
  for (int i = 0; i < amount; i++) screen_set_cell(screen, t->cursor_x + i, t->cursor_y, ' ');
}

void screen_delete_chars(TerminalState *t, Cell screen[HEIGHT][WIDTH], int amount) {
  if (t->cursor_y < 0 || t->cursor_y >= HEIGHT || t->cursor_x < 0 || t->cursor_x >= WIDTH) return;
  if (amount <= 0) return;
  if (amount > WIDTH - t->cursor_x) amount = WIDTH - t->cursor_x;
  int chars_to_move = WIDTH - t->cursor_x - amount;
  memmove(&screen[t->cursor_y][t->cursor_x], &screen[t->cursor_y][t->cursor_x + amount], chars_to_move * sizeof(Cell));
  for (int i = WIDTH - amount; i < WIDTH; i++) screen_set_cell(screen, i, t->cursor_y, ' ');
}

void screen_erase_chars(TerminalState *t, Cell screen[HEIGHT][WIDTH], int amount) {
  if (t->cursor_y < 0 || t->cursor_y >= HEIGHT || t->cursor_x < 0 || t->cursor_x >= WIDTH) return;
  if (amount <= 0) return;
  if (amount > WIDTH - t->cursor_x) amount = WIDTH - t->cursor_x;
  for (int x = t->cursor_x; x < t->cursor_x + amount; x++) screen_set_cell(screen, x, t->cursor_y, ' ');
}

void screen_insert_rows(TerminalState *t, Cell screen[HEIGHT][WIDTH], int amount) {
  if (t->cursor_y < 0 || t->cursor_y >= HEIGHT) return;
  if (amount <= 0) return;
  if (amount > HEIGHT - t->cursor_y) amount = HEIGHT - t->cursor_y;
  int rows_to_move = HEIGHT - t->cursor_y - amount;
  memmove(&screen[t->cursor_y + amount], &screen[t->cursor_y], rows_to_move * WIDTH * sizeof(Cell));
  for (int y = t->cursor_y; y < HEIGHT; y++) screen_mark_row_dirty(screen, y);
  for (int y = t->cursor_y; y < t->cursor_y + amount; y++) screen_clear_line(screen, y);
}

void screen_delete_rows(TerminalState *t, Cell screen[HEIGHT][WIDTH], int amount) {
  if (t->cursor_y < 0 || t->cursor_y >= HEIGHT) return;
  if (amount <= 0) return;
  if (amount > HEIGHT - t->cursor_y) amount = HEIGHT - t->cursor_y;
  int rows_to_move = HEIGHT - t->cursor_y - amount;
  memmove(&screen[t->cursor_y], &screen[t->cursor_y + amount], rows_to_move * WIDTH * sizeof(Cell));
  for (int y = t->cursor_y; y < HEIGHT; y++) screen_mark_row_dirty(screen, y);
  for (int y = HEIGHT - amount; y < HEIGHT; y++) screen_clear_line(screen, y);
}

void terminal_save_cursor(TerminalState *t) {
  t->saved_cursor_x = t->cursor_x;
  t->saved_cursor_y = t->cursor_y;
}

void terminal_restore_cursor(TerminalState *t) {screen_set_cursor(t, t->saved_cursor_x, t->saved_cursor_y);}

int csi_param(TerminalState *t, int index, int default_value) {
  if (index >= t->param_count || !t->param_present[index]) return default_value;
  return t->params[index];
}

void terminal_reset_csi(TerminalState *t) {
  memset(t->params, 0, sizeof(t->params));
  memset(t->param_present, 0, sizeof(t->param_present));
  t->param_count = 0; t->current_param = 0; t->current_param_present = 0; t->private_mode = 0;
}

void terminal_reset(TerminalState *t, Cell screen[HEIGHT][WIDTH]) {
  screen_clear(t, screen);
  t->current_attributes = ATTR_NONE; t->saved_cursor_x = 0; t->saved_cursor_y = 0; t->origin_mode = 0; t->auto_wrap = 1; t->scroll_top = 0; t->scroll_bottom = HEIGHT - 1; t->wrap_pending = 0; t->stateCond = STATE_NORMAL;
  terminal_reset_csi(t);
}

void screen_next_line(TerminalState *t, Cell screen[HEIGHT][WIDTH]) {
  screen_carriageReturn(t);
  screen_advance_line(t, screen);
}

void terminal_execute_sgr(TerminalState *t) {
  for (int i = 0; i < t->param_count; i++) {
    int code = csi_param(t, i, 0);
    if (code == 0) t->current_attributes = ATTR_NONE;
    else if (code == 1) t->current_attributes |= ATTR_BOLD;
    else if (code == 2) t->current_attributes |= ATTR_DIM;
    else if (code == 4) t->current_attributes |= ATTR_UNDERLINE;
    else if (code == 7) t->current_attributes |= ATTR_INVERSE;
    else if (code == 22) t->current_attributes &= ~(ATTR_BOLD | ATTR_DIM);
    else if (code == 24) t->current_attributes &= ~ATTR_UNDERLINE;
    else if (code == 27) t->current_attributes &= ~ATTR_INVERSE;
  }
}

void terminal_execute_csi(TerminalState *t, Cell screen[HEIGHT][WIDTH], char command) {
  if (command == 'H' || command == 'f') {
    int row = csi_param(t, 0, 1);
    int col = csi_param(t, 1, 1);
    screen_move_cursor_position(t, row, col);
  }
  else if (command == 'J') screen_erase_display(t, screen, csi_param(t, 0, 0));
  else if (command == 'K') screen_erase_line(t, screen, csi_param(t, 0, 0));
  else if (command == 'A' || command == 'B' || command == 'C' || command == 'D') screen_move_cursor(t, command, csi_param(t, 0, 1));
  else if (command == 'E') screen_move_cursor_nextline(t, csi_param(t, 0, 1));
  else if (command == 'F') screen_move_cursor_previousline(t, csi_param(t, 0, 1));
  else if (command == 'G') screen_move_cursor_tocolumn(t, csi_param(t, 0, 1));
  else if (command == 'd') screen_move_cursor_torow(t, csi_param(t, 0, 1));
  else if (command == 'P') screen_delete_chars(t, screen, csi_param(t, 0, 1));
  else if (command == '@') screen_insert_chars(t, screen, csi_param(t, 0, 1));
  else if (command == 'X') screen_erase_chars(t, screen, csi_param(t, 0, 1));
  else if (command == 'L') screen_insert_rows(t, screen, csi_param(t, 0, 1));
  else if (command == 'M') screen_delete_rows(t, screen, csi_param(t, 0, 1));
  else if (command == 'S') screen_scroll_up(t, screen, csi_param(t, 0, 1));
  else if (command == 'T') screen_scroll_down(t, screen, csi_param(t, 0, 1));
  else if (command == 'r') {
  int top = csi_param(t, 0, 1);
  int bottom = csi_param(t, 1, HEIGHT);
  if (top >= 1 && bottom <= HEIGHT && top < bottom) {
    t->scroll_top = top - 1;
    t->scroll_bottom = bottom - 1;
    screen_home(t);
    }
  }
  else if (command == 'h') {
    if (t->private_mode && t->params[0] == 6) {
      t->origin_mode = 1;
      screen_home(t);
    }
    if (t->private_mode && t->params[0] == 7) t->auto_wrap = 1;
  }
  else if (command == 'l') {
    if (t->private_mode && t->params[0] == 6) {
      t->origin_mode = 0;
      screen_home(t);
    }
    if (t->private_mode && t->params[0] == 7) t->auto_wrap = 0;
  }
  else if (command == 'm') terminal_execute_sgr(t);
}

void terminal_process_char(TerminalState *t, Cell screen[HEIGHT][WIDTH], char c) {
  if (t->stateCond == STATE_NORMAL) {
    if (c == 27) {
      t->stateCond = STATE_ESCAPE;
      return;
    }
    screen_put_char(t, screen, c);
  }
  else if (t->stateCond == STATE_ESCAPE) {
    if (c == '[') {
      terminal_reset_csi(t);
      t->stateCond = STATE_CSI;
    }
    else if (c == '7') {
      terminal_save_cursor(t);
      t->stateCond = STATE_NORMAL;
    }
    else if (c == '8') {
      terminal_restore_cursor(t);
      t->stateCond = STATE_NORMAL;
    }
    else if (c == 'D') {
      t->wrap_pending = 0;
      screen_advance_line(t, screen);
      t->stateCond = STATE_NORMAL;
    }
    else if (c == 'M') {
      t->wrap_pending = 0;
      screen_reverse_index(t, screen);
      t->stateCond = STATE_NORMAL;
    }
    else if (c == 'E') {
      screen_next_line(t, screen);
      t->stateCond = STATE_NORMAL;
    }
    else if (c == 'c') terminal_reset(t, screen);
    else t->stateCond = STATE_NORMAL;
  }
  else if (t->stateCond == STATE_CSI) {
    if (c == '?' && t->param_count == 0 && !t->current_param_present) t->private_mode = 1;
    else if (c >= '0' && c <= '9') {
      t->current_param = t->current_param * 10 + (c - '0');
      t->current_param_present = 1;
    }
    else if (c == ';') {
      if (t->param_count < 10) {
        t->params[t->param_count] = t->current_param;
        t->param_present[t->param_count] = t->current_param_present;
        t->param_count++;
      }
      t->current_param = 0;
      t->current_param_present = 0;
    }
    else if (c >= 0x40 && c <= 0x7E) {
      if (t->param_count < 10) {
        t->params[t->param_count] = t->current_param;
        t->param_present[t->param_count] = t->current_param_present;
        t->param_count++;
      }
      terminal_execute_csi(t, screen, c);
      terminal_reset_csi(t);
      t->stateCond = STATE_NORMAL;
    }
    else if (c >= 0x20 && c <= 0x2F) {}//skips any unsopported bytes
    else {
      terminal_reset_csi(t);
      t->stateCond = STATE_NORMAL;
    }
  }
}
