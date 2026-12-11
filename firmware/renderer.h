#ifndef RENDERER_H
#define RENDERER_H
#include "terminal_core.h"
void renderer_init();
void renderer_draw(Cell screen[HEIGHT][WIDTH],int cursor_x,int cursor_y);
#endif
