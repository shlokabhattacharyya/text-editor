// editor state, file I/O, movement, undo/redo, search, selections


#ifndef EDITOR_H
#define EDITOR_H

#include <stdbool.h>
#include "buffer.h"

// editor state globals 
extern char *filename;
extern bool modified;
extern bool sel_active;
extern int sel_anchor;
extern char *clipboard;

#define SEARCH_MAX 256
extern char search_query[SEARCH_MAX];
extern int search_match;
extern bool search_mode;

// action types for undo/redo
typedef enum { ACT_INSERT, ACT_DELETE } action_type;

struct action {
	action_type type;
	char c;
	int pos;
	struct action *next;
};

extern struct action *undo_stack;
extern struct action *redo_stack;

/* editor operations */
void save_file(struct buffer *);
void load_file(struct buffer *);
void move_line_start(struct buffer *);
void move_line_end(struct buffer *);
int cursor_col(struct buffer *);
void  move_up(struct buffer *);
void move_down(struct buffer *);
struct action *push_action(struct action *, action_type, char, int);
void free_stack(struct action *);
void undo(struct buffer *);
void redo(struct buffer *);
int sel_start(struct buffer *);
int sel_end(struct buffer *);
void copy_selection(struct buffer *);
void cut_selection(struct buffer *);
void paste(struct buffer *);
int find_next(struct buffer *, int);
int find_prev(struct buffer *, int);

#endif