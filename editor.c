// editor state, file I/O, movement, undo/redo, search, selections


#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "buffer.h"
#include "editor.h"

// editor state
char *filename = NULL;
bool modified = false;
bool sel_active = false;
int sel_anchor = 0;
char *clipboard = NULL;

char search_query[SEARCH_MAX] = {'\0'};
int  search_match = -1;
bool search_mode = false;

struct action *undo_stack = NULL;
struct action *redo_stack = NULL;

// writes every character in the buffer to filename
//    - if filename is NULL or the file cannot be opened, this function has no effect
//    - on success, the modified flag is cleared
void save_file(struct buffer *buf) {
	if (!filename) return;

	FILE *f = fopen(filename, "w");
	if (!f) return;

	struct node *n = buf->head->next;
	while (n != buf->tail) {
		fputc(n->c, f);
		n = n->next;
	}

	fclose(f);
	modified = false;
}

// reads the contents of filename into buf, inserting each character in order
//    - if filename is NULL or the file cannot be opened, this function has no effect  
//    - the cursor is left at the start of the buffer and the modified flag is cleared.
void load_file(struct buffer *buf) {
	if (!filename) return;

	FILE *f = fopen(filename, "r");
	if (!f) return;

	int c;
	while ((c = fgetc(f)) != EOF)
		insert(buf, (char)c);

	fclose(f);
	set(buf, 0);
	modified = false;
}

// moves the cursor to the first character of the current line
//    - if the cursor is already at the start of the line this function has no effect
void move_line_start(struct buffer *buf) {
	if (!buf) return;
	struct node *n = buf->cursor->prev;
	while (n != buf->head && n->c != '\n') n = n->prev;
	buf->cursor = n->next;
}

// moves the cursor to just after the last character of the current line (i.e. to the '\n' or tail that terminates it)
//    - if the cursor is already at the end of the line this function has no effect
void move_line_end(struct buffer *buf) {
	if (!buf) return;
	struct node *n = buf->cursor;
	while (n != buf->tail && n->c != '\n') n = n->next;
	buf->cursor = n;
}

// the 0-indexed column of the cursor on its current line (i.e. the number of characters since the last '\n' to the left)
int cursor_col(struct buffer *buf) {
	int col = 0;
	struct node *n = buf->cursor->prev;
	while (n != buf->head && n->c != '\n') {
		col++;
		n = n->prev;
	}
	return col;
}

// moves the cursor up one line, landing on the same column if possible, or the end of the line above if it is shorter
//    - if the cursor is already on the first line this function has no effect
void move_up(struct buffer *buf) {
	if (!buf) return;

	int col = cursor_col(buf);

	// find the '\n' that ends the line above, or head if none 
	struct node *n = buf->cursor->prev;
	while (n != buf->head && n->c != '\n') n = n->prev;
	if (n == buf->head) return;

	// n is now the '\n' ending the line above; step past i
	struct node *line_end = n;
	n = n->prev;

	// walk back to find the start of the line above
	int len = 0;
	while (n != buf->head && n->c != '\n') { len++; n = n->prev; }

	// advance col steps from the start of the line above, or to line_end
	int steps = (col < len) ? col : len;
	struct node *target = n->next;
	for (int i = 0; i < steps; i++) target = target->next;

	buf->cursor = target;
	(void)line_end;
}

// moves the cursor down one line, landing on the same column if possible, or the end of the line below if it is shorter
//    - if the cursor is already on the last line this function has no effect
void move_down(struct buffer *buf) {
	if (!buf) return;

	int col = cursor_col(buf);

	// find the '\n' to the right of the cursor, or tail if none
	struct node *n = buf->cursor;
	while (n != buf->tail && n->c != '\n') n = n->next;
	if (n == buf->tail) return;

	// n is the '\n'; the line below starts at n->next 
	n = n->next;

	// advance col steps, stopping at the next '\n' or tail
	for (int i = 0; i < col; i++) {
		if (n == buf->tail || n->c == '\n') break;
		n = n->next;
	}

	buf->cursor = n;
}

// allocates a new action and pushes it onto the given stack, returning the new top
struct action *push_action(struct action *stack, action_type type, char c, int pos) {
	struct action *a = malloc(sizeof(struct action));
	a->type = type;
	a->c  = c;
	a->pos = pos;
	a->next = stack;
	return a;
}

// frees all actions in the stack
void free_stack(struct action *stack) {
	while (stack) {
		struct action *next = stack->next;
		free(stack);
		stack = next;
	}
}

// reverses the most recent edit and pushes it onto the redo stack
//    - if the undo stack is empty this function has no effect
void undo(struct buffer *buf) {
	if (!undo_stack) return;

	struct action *a = undo_stack;
	undo_stack = a->next;

	set(buf, a->pos);

	if (a->type == ACT_INSERT) {
		// the edit was an insert of a->c; reverse it by deleting right
		delete_right(buf);
	} else {
		// the edit was a delete of a->c; reverse it by inserting
		insert(buf, a->c);
		set(buf, a->pos);
	}

	redo_stack = push_action(redo_stack, a->type, a->c, a->pos);
	free(a);
	modified = true;
}

// re-applies the most recently undone edit and pushes it back onto the undo stack
//    - if the redo stack is empty this function has no effect
void redo(struct buffer *buf) {
	if (!redo_stack) return;

	struct action *a = redo_stack;
	redo_stack = a->next;

	set(buf, a->pos);

	if (a->type == ACT_INSERT) {
		insert(buf, a->c);
	} else {
		delete_right(buf);
	}

	undo_stack = push_action(undo_stack, a->type, a->c, a->pos);
	free(a);
	modified = true;
}

// the lower flat position of the current selection
int sel_start(struct buffer *buf) {
	int cur = cursor_pos(buf);
	return cur < sel_anchor ? cur : sel_anchor;
}

// the upper flat position of the current selection (exclusive)
int sel_end(struct buffer *buf) {
	int cur = cursor_pos(buf);
	return cur < sel_anchor ? sel_anchor : cur;
}

// copies the selected text into the clipboard
//    - if there is no active selection this function has no effect
void copy_selection(struct buffer *buf) {
	if (!sel_active) return;

	int start = sel_start(buf);
	int end = sel_end(buf);
	int len = end - start;
	if (len <= 0) return;

	free(clipboard);
	clipboard = calloc(len + 1, sizeof(char));

	struct node *n = buf->head->next;
	for (int i = 0; i < start; i++) n = n->next;
	for (int i = 0; i < len; i++) {
		clipboard[i] = n->c;
		n = n->next;
	}
}

//copies the selected text into the clipboard and deletes it from the buffer, recording the deletion on the undo stack
//    - if there is no active selection this function has no effect
void cut_selection(struct buffer *buf) {
	if (!sel_active) return;

	copy_selection(buf);

	int start = sel_start(buf);
	int end = sel_end(buf);

	set(buf, start);
	for (int i = start; i < end; i++) {
		if (buf->cursor != buf->tail) {
			undo_stack = push_action(undo_stack, ACT_DELETE, buf->cursor->c, cursor_pos(buf));
			delete_right(buf);
		}
	}
	free_stack(redo_stack);
	redo_stack = NULL;

	sel_active = false;
	modified   = true;
}

// inserts the clipboard contents at the current cursor position, recording each character on the undo stack
//    - if the clipboard is empty this function has no effect
void paste(struct buffer *buf) {
	if (!clipboard) return;

	for (char *p = clipboard; *p != '\0'; p++) {
		undo_stack = push_action(undo_stack, ACT_INSERT, *p, cursor_pos(buf));
		insert(buf, *p);
	}
	free_stack(redo_stack);
	redo_stack = NULL;
	modified = true;
}

// returns the flat position of the first occurrence of search_query at or after position from, wrapping around to the start of the buffer if necessary
//    - returns -1 if search_query is empty or not found
int find_next(struct buffer *buf, int from) {
	if (search_query[0] == '\0') return -1;

	char *s = buf_to_string(buf);
	int len  = strlen(s);
	int qlen = strlen(search_query);
	int result = -1;

	for (int pass = 0; pass < 2 && result == -1; pass++) {
		int start = (pass == 0) ? from : 0;
		int end = (pass == 0) ? len  : from;
		for (int i = start; i <= end - qlen; i++) {
			if (strncmp(&s[i], search_query, qlen) == 0) {
				result = i;
				break;
			}
		}
	}

	free(s);
	return result;
}

//returns the flat position of the last occurrence of search_query strictly before position from, wrapping around to the end of the buffer if necessary
//    - returns -1 if search_query is empty or not found
int find_prev(struct buffer *buf, int from) {
	if (search_query[0] == '\0') return -1;

	char *s = buf_to_string(buf);
	int len = strlen(s);
	int qlen = strlen(search_query);
	int result = -1;

	for (int pass = 0; pass < 2 && result == -1; pass++) {
		int start = (pass == 0) ? from - 1 : len - qlen;
		int end = (pass == 0) ? 0 : from;
		for (int i = start; i >= end; i--) {
			if (i >= 0 && i + qlen <= len &&
			    strncmp(&s[i], search_query, qlen) == 0) {
				result = i;
				break;
			}
		}
	}

	free(s);
	return result;
}