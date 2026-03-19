// doubly-linked list data structure and buffer operations


#ifndef BUFFER_H
#define BUFFER_H

// doubly-linked node structure
struct node {
	char c;
	struct node *prev;
	struct node *next;
};

// a buffer is a doubly-linked list with sentinel head and tail nodes and a cursor marking the current insertion point
struct buffer {
	struct node *head;
	struct node *tail;
	struct node *cursor;
};

// structure representing buffer contents as two strings split at the insertion mark:
//    - left: the string to the left of the insertion mark
//    - right: the string to the right of the insertion mark
struct buffer_contents {
	char *left;
	char *right;
};

struct buffer *empty(void);
void insert(struct buffer *, char);
void delete_left(struct buffer *);
void delete_right(struct buffer *);
void move_left(struct buffer *);
void move_right(struct buffer *);
void set(struct buffer *, int);
struct buffer_contents *contents(struct buffer *);
int cursor_pos(struct buffer *);
char *buf_to_string(struct buffer *);

#endif