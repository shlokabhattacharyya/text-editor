// line numbers, syntax highlighting, redraw, mouse click mapping


#ifndef RENDER_H
#define RENDER_H

#include "buffer.h"

int count_lines(struct buffer *);
int gutter_width(struct buffer *);
int keyword_len(const char *);
void redraw(struct buffer *);
int click_to_pos(struct buffer *, int row, int col);
void handle_mouse(struct buffer *);

#endif