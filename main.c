// main input loop


#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "buffer.h"
#include "editor.h"
#include "render.h"
#include "terminal.h"

/*
enables raw mode and runs the input loop
    - printable characters are inserted into the buffer
    - enter inserts a newline
    - backspace deletes left
    - delete deletes right 
    - arrow keys move the cursor 
    - shift + arrows extend a selection
    - ctrl-A jump to line start, ctrl-E jump to lineend
    - ctrl-C copy, ctrl-X cut, ctrl-V paste
    - ctrl-F enters search mode
    - ctrl-S saves
    - ctrl-Z undo, ctrl-Y redo
    - Ctrl-Q quits
note: an optional filename argument loads a file on startup
*/
int main(int argc, char **argv) {
	if (argc >= 2) filename = argv[1];

	struct buffer *buf = empty();
	load_file(buf);
	enable_raw_mode();
	redraw(buf);

	int saved_pos = 0;

	while (1) {
		char c = '\0';
		if (read(STDIN_FILENO, &c, 1) == -1 && errno != EAGAIN) die("read");

		if (search_mode) {
			if (c == 17) {                       // ctrl-Q: quit
				printf("\033[H\033[2J");
				break;
			} else if (c == '\x1b') {            // escape: cancel search
				search_mode = false;
				search_match = -1;
				search_query[0] = '\0';
				set(buf, saved_pos);
			} else if (c == '\r') {              // enter: confirm
				search_mode = false;
				if (search_match >= 0)
					set(buf, search_match);
				else
					set(buf, saved_pos);
			} else if (c == 'n') {               // n: next match
				int from = (search_match >= 0) ? search_match + 1 : 0;
				search_match = find_next(buf, from);
				if (search_match >= 0) set(buf, search_match);
			} else if (c == 'N') {               // N: previous match
				int from = (search_match >= 0) ? search_match : cursor_pos(buf);
				search_match = find_prev(buf, from);
				if (search_match >= 0) set(buf, search_match);
			} else if (c == 127) {               // backspace: edit query 
				int qlen = strlen(search_query);
				if (qlen > 0) search_query[qlen - 1] = '\0';
				search_match = find_next(buf, 0);
				if (search_match >= 0) set(buf, search_match);
			} else if (!iscntrl(c)) {            // printable: append to query
				int qlen = strlen(search_query);
				if (qlen < SEARCH_MAX - 1) {
					search_query[qlen] = c;
					search_query[qlen + 1] = '\0';
				}
				search_match = find_next(buf, 0);
				if (search_match >= 0) set(buf, search_match);
			}
		} else {
			if (c == 17) {                       // ctrl-Q: quit 
				printf("\033[H\033[2J");
				break;
			} else if (c == 19) {                // ctrl-S: save
				save_file(buf);
			} else if (c == 1) {                 // ctrl-A: start of line 
				sel_active = false;
				move_line_start(buf);
			} else if (c == 5) {                 // ctrl-E: end of line
				sel_active = false;
				move_line_end(buf);
			} else if (c == 26) {                // ctrl-Z: undo 
				sel_active = false;
				undo(buf);
			} else if (c == 25) {                // ctrl-Y: redo
				sel_active = false;
				redo(buf);
			} else if (c == 6) {                 // ctrl-F: search
				sel_active = false;
				search_mode = true;
				search_query[0] = '\0';
				search_match = -1;
				saved_pos = cursor_pos(buf);
			} else if (c == 3) {                 // ctrl-C: copy 
				copy_selection(buf);
			} else if (c == 24) {                // ctrl-X: cut
				cut_selection(buf);
			} else if (c == 22) {                // ctrl-V: paste
				sel_active = false;
				paste(buf);
			} else if (c == '\r') {              // enter: newline 
				sel_active = false;
				undo_stack = push_action(undo_stack, ACT_INSERT, '\n', cursor_pos(buf));
				free_stack(redo_stack); redo_stack = NULL;
				insert(buf, '\n');
				modified = true;
			} else if (c == 127) {               // backspace
				if (sel_active) {
					cut_selection(buf);
				} else {
					if (buf->cursor->prev != buf->head) {
						int pos = cursor_pos(buf) - 1;
						undo_stack = push_action(undo_stack, ACT_DELETE, buf->cursor->prev->c, pos);
						free_stack(redo_stack); redo_stack = NULL;
					}
					delete_left(buf);
					modified = true;
				}
			} else if (c == '\x1b') {            // escape sequence
				char seq[3] = {'\0', '\0', '\0'};
				read(STDIN_FILENO, &seq[0], 1);
				read(STDIN_FILENO, &seq[1], 1);

				if (seq[0] == '[' && seq[1] == '<') {
					handle_mouse(buf);
				} else if (seq[0] == '[' && seq[1] == '1') {
					/* Shift+arrow: \x1b[1;2A/B/C/D */
					char ext[2] = {'\0', '\0'};
					read(STDIN_FILENO, &ext[0], 1);
					read(STDIN_FILENO, &ext[1], 1);
					char dir = '\0';
					read(STDIN_FILENO, &dir, 1);

					if (!sel_active) {
						sel_active = true;
						sel_anchor = cursor_pos(buf);
					}
					if (dir == 'A') move_up(buf);
					else if (dir == 'B') move_down(buf);
					else if (dir == 'C') move_right(buf);
					else if (dir == 'D') move_left(buf);

				} else if (seq[0] == '[') {
					sel_active = false;
					if (seq[1] == 'A') move_up(buf);
					else if (seq[1] == 'B') move_down(buf);
					else if (seq[1] == 'C') move_right(buf);
					else if (seq[1] == 'D') move_left(buf);
					else if (seq[1] == '3') {
						if (sel_active) {
							cut_selection(buf);
						} else {
							if (buf->cursor != buf->tail) {
								undo_stack = push_action(undo_stack, ACT_DELETE, buf->cursor->c, cursor_pos(buf));
								free_stack(redo_stack); redo_stack = NULL;
							}
							delete_right(buf);
							modified = true;
						}
					}
				} else if (seq[0] == '\0') {     // bare escape: deselect
					sel_active = false;
				}
			} else if (!iscntrl(c)) {            // printable character
				if (sel_active) cut_selection(buf);
				undo_stack = push_action(undo_stack, ACT_INSERT, c, cursor_pos(buf));
				free_stack(redo_stack); redo_stack = NULL;
				insert(buf, c);
				modified = true;
			}
		}

		redraw(buf);
	}

	return 0;
}