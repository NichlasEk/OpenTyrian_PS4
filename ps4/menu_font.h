#ifndef MENU_FONT_H
#define MENU_FONT_H
#include <stdint.h>
enum { MENU_WIDTH = 320, MENU_HEIGHT = 180 };
void orbis_label(uint32_t *pixels, int x, int y, const char *s, uint32_t color, int scale);
#endif
