// line numbers, syntax highlighting, redraw, mouse click mapping


#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "buffer.h"
#include "editor.h"
#include "render.h"

// the total number of lines in the buffer
//    - an empty buffer has 1 line
int count_lines(struct buffer *buf) {
	int lines = 1;
	struct node *n = buf->head->next;
	while (n != buf->tail) {
		if (n->c == '\n') lines++;
		n = n->next;
	}
	return lines;
}

// the number of characters in the line number gutter, including the trailing space
//    - a 9-line file returns 2, a 99-line file returns 3
int gutter_width(struct buffer *buf) {
	int lines = count_lines(buf);
	int width = 1;
	while (lines >= 10) { lines /= 10; width++; }
	return width + 1;
}

// C keywords used for syntax highlighting
static const char *c_keywords[] = {
	"auto", "break", "case", "char", "const", "continue", "default",
	"do", "double", "else", "enum", "extern", "float", "for", "goto",
	"if", "inline", "int", "long", "register", "restrict", "return",
	"short", "signed", "sizeof", "static", "struct", "switch", "typedef",
	"union", "unsigned", "void", "volatile", "while",
	"bool", "true", "false", "NULL",
	NULL
};

// the length of the keyword at the start of s 
// (if s begins with a C keyword followed by a non-identifier character, else 0)
int keyword_len(const char *s) {
	for (int i = 0; c_keywords[i]; i++) {
		int klen = strlen(c_keywords[i]);
		if (strncmp(s, c_keywords[i], klen) == 0 &&
		    !isalnum((unsigned char)s[klen]) && s[klen] != '_')
			return klen;
	}
	return 0;
}

// syntax highlight state tracks what kind of token we are currently inside while redraw() walks the buffer
typedef enum {
	SYN_NORMAL,
	SYN_COMMENT,        /* // line comment */
	SYN_MCOMMENT,       /* block comment */
	SYN_STRING,         /* "..." */
	SYN_CHAR,           /* '...' */
	SYN_NUMBER,         /* digits */
	SYN_PREPROC,        /* #... preprocessor directive */
} syn_state;

// the ANSI escape code for the given syntax state
static const char *syn_color(syn_state s) {
	switch (s) {
		case SYN_COMMENT:  return "\033[32m";  // green 
		case SYN_MCOMMENT: return "\033[32m";  // green
		case SYN_STRING:   return "\033[33m";  // yellow 
		case SYN_CHAR:     return "\033[33m";  // yellow
		case SYN_NUMBER:   return "\033[36m";  // cyan 
		case SYN_PREPROC:  return "\033[35m";  // magenta 
		default:           return "\033[m";    // reset 
	}
}

// the flat buffer position corresponding toscreen row and col (both 1-indexed as reported by the terminal)
//    - the gutter width is subtracted from col before mapping so that clicking on line numbers lands at the start of the line
int click_to_pos(struct buffer *buf, int row, int col) {
	int gw = gutter_width(buf);
	col -= gw;
	if (col < 1) col = 1;

	struct node *n   = buf->head->next;
	int cur_row = 1, cur_col = 1, pos = 0;

	while (n != buf->tail) {
		if (cur_row == row && cur_col == col) return pos;
		if (n->c == '\n') {
			if (cur_row == row) return pos;
			cur_row++;
			cur_col = 1;
		} else {
			cur_col++;
		}
		n = n->next;
		pos++;
	}

	return pos;
}

// reads the remainder of an SGR mouse escape sequence fromstdin (the leading \033[< has already been consumed) and repositions the cursor on a left-button press
//    - other buttons and releases are ignored
void handle_mouse(struct buffer *buf) {
	char seq[32];
	int  i = 0;
	char c;

	while (i < (int)sizeof(seq) - 1) {
		if (read(STDIN_FILENO, &c, 1) != 1) break;
		seq[i++] = c;
		if (c == 'M' || c == 'm') break;
	}
	seq[i] = '\0';

	int  btn, cx, cy;
	char final;
	if (sscanf(seq, "%d;%d;%d%c", &btn, &cx, &cy, &final) != 4) return;

	// only act on left-button press (btn == 0, final == 'M')
	if (btn != 0 || final != 'M') return;

	set(buf, click_to_pos(buf, cy, cx));
	sel_active = false;
}

// redraw function:
//    - clears the screen
//    - renders the buffer with line numbers and syntax highlighting
//    - places a | cursor marker at the insertion point
//    - highlights the active selection in blue and the active search match in reverse video
//    - prints a status bar at the bottom
void redraw(struct buffer *buf) {
	printf("\033[H\033[2J");

	int qlen = strlen(search_query);
	int pos = 0;
	int sstart = sel_active ? sel_start(buf) : -1;
	int send = sel_active ? sel_end(buf)   : -1;
	int gw = gutter_width(buf);
	int line = 1;

	// find which line the cursor is on
	int cursor_line = 1;
	{
		struct node *tmp = buf->head->next;
		while (tmp != buf->cursor && tmp != buf->tail) {
			if (tmp->c == '\n') cursor_line++;
			tmp = tmp->next;
		}
	}

	syn_state syn = SYN_NORMAL;
	syn_state prev_syn = SYN_NORMAL;
	bool cursor_drawn = false;

	char *flat = buf_to_string(buf);

	// print first line number
	printf(line == cursor_line ? "\033[33m" : "\033[90m");
	printf("%*d \033[m", gw - 1, line);
	if (line == cursor_line) printf("\033[48;5;236m");

	struct node *n = buf->head->next;

	while (n != buf->tail) {
		if (n == buf->cursor) {
			printf("\033[m|");
			cursor_drawn = true;
			if (line == cursor_line) printf("\033[48;5;236m");
			printf("%s", syn_color(syn));
		}

		if (sel_active && pos == sstart) printf("\033[44m");
		if (sel_active && pos == send) printf("\033[m%s", syn_color(syn));

		if (!sel_active && search_match >= 0 && qlen > 0 && pos == search_match)
			printf("\033[7m");
		if (!sel_active && search_match >= 0 && qlen > 0 && pos == search_match + qlen)
			printf("\033[m%s", syn_color(syn));

		char cur = flat[pos];
		char next = flat[pos + 1];

		prev_syn = syn;
		if (syn == SYN_COMMENT) {
			if (cur == '\n') syn = SYN_NORMAL;
		} else if (syn == SYN_MCOMMENT) {
			if (cur == '*' && next == '/') syn = SYN_NORMAL;
		} else if (syn == SYN_STRING) {
			if (cur == '"' && (pos == 0 || flat[pos-1] != '\\')) syn = SYN_NORMAL;
		} else if (syn == SYN_CHAR) {
			if (cur == '\'' && (pos == 0 || flat[pos-1] != '\\')) syn = SYN_NORMAL;
		} else if (syn == SYN_PREPROC) {
			if (cur == '\n') syn = SYN_NORMAL;
		} else if (syn == SYN_NUMBER) {
			if (!isdigit((unsigned char)cur) && cur != '.') syn = SYN_NORMAL;
		} else {
			if (cur == '/' && next == '/')  syn = SYN_COMMENT;
			else if (cur == '/' && next == '*')  syn = SYN_MCOMMENT;
			else if (cur == '"')                 syn = SYN_STRING;
			else if (cur == '\'')                syn = SYN_CHAR;
			else if (cur == '#')                 syn = SYN_PREPROC;
			else if (isdigit((unsigned char)cur) &&
			         (pos == 0 || !isalnum((unsigned char)flat[pos-1])))
				syn = SYN_NUMBER;
		}

		if (syn != prev_syn) printf("%s", syn_color(syn));

		int klen = (syn == SYN_NORMAL) ? keyword_len(&flat[pos]) : 0;

		if (n->c == '\n') {
			printf("\033[m\r\n");
			line++;
			syn = (syn == SYN_COMMENT || syn == SYN_PREPROC) ? SYN_NORMAL : syn;

			printf(line == cursor_line ? "\033[33m" : "\033[90m");
			printf("%*d \033[m", gw - 1, line);
			if (line == cursor_line) printf("\033[48;5;236m");
			if (syn != SYN_NORMAL)  printf("%s", syn_color(syn));

		} else if (klen > 0) {
			printf("\033[1;34m");
			for (int k = 0; k < klen; k++) {
				putchar(n->c);
				if (k < klen - 1) { n = n->next; pos++; }
			}
			printf("\033[m");
			if (line == cursor_line) printf("\033[48;5;236m");
		} else {
			putchar(n->c);
		}

		n = n->next;
		pos++;
	}

	free(flat);
	printf("\033[m");
	if (!cursor_drawn) printf("|");

	// status bar
	printf("\033[999;1H\033[7m");
	if (search_mode) {
		printf(" search: %s", search_query);
		if (search_match == -1 && search_query[0] != '\0')
			printf("  [not found]");
		printf("  |  enter: confirm  esc: cancel  n: next  N: prev ");
	} else if (sel_active) {
		printf(" %s%s  |  ctrl-C: copy  ctrl-X: cut  ctrl-V: paste  esc: deselect ",
			filename ? filename : "[no file]",
			modified ? " [+]" : "");
	} else {
		printf(" %s%s  |  ctrl-F: search  ctrl-S: save  ctrl-Z: undo  ctrl-Q: quit ",
			filename ? filename : "[no file]",
			modified ? " [+]" : "");
	}
	printf("\033[m");
	fflush(stdout);
}