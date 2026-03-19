// doubly-linked list data structure and buffer operations


#include <stdlib.h>
#include "buffer.h"

// an empty buffer
struct buffer *empty(void) {
	struct buffer *buf = malloc(sizeof(struct buffer));
	if (!buf) return NULL;

	buf->head = malloc(sizeof(struct node));
	buf->tail = malloc(sizeof(struct node));

	buf->head->prev = NULL;
	buf->head->next = buf->tail;

	buf->tail->prev = buf->head;
	buf->tail->next = NULL;

	buf->cursor = buf->tail;

	return buf;
}

// inserts c to the left of the insertion point of buf
//    - after the insertion, the insert mark is to the right of c
void insert(struct buffer *buf, char c) {
	if (!buf) return;

	struct node *newnode = malloc(sizeof(struct node));
	newnode->c = c;

	struct node *left  = buf->cursor->prev;
	struct node *right = buf->cursor;

	newnode->prev = left;
	newnode->next = right;
	left->next    = newnode;
	right->prev   = newnode;

	buf->cursor = newnode->next;
}

// deletes the character to the left of the insert mark
//    - if there is no character to the left of the insert mark, this function has no effect
void delete_left(struct buffer *buf) {
	if (!buf) return;
	if (buf->cursor->prev == buf->head) return;

	struct node *node_to_del = buf->cursor->prev;
	struct node *left        = node_to_del->prev;
	struct node *right       = node_to_del->next;

	left->next  = right;
	right->prev = left;
	buf->cursor = right;

	free(node_to_del);
}

// deletes the character to the right of the insert mark
//    - if there is no character to the right of the insert mark, this function has no effect
void delete_right(struct buffer *buf) {
	if (!buf) return;
	if (buf->cursor == buf->tail) return;

	struct node *node_to_del = buf->cursor;
	struct node *left        = node_to_del->prev;
	struct node *right       = node_to_del->next;

	left->next  = right;
	right->prev = left;
	buf->cursor = right;

	free(node_to_del);
}

// moves the insert mark one character to the left
//    - if there is  no character to the left of the insert mark, this function has no effect
void move_left(struct buffer *buf) {
	if (!buf) return;
	if (buf->cursor->prev == buf->head) return;
	buf->cursor = buf->cursor->prev;
}

// moves the insert mark one character to the right
//    - if there is no character to the right of the insert mark, this function has no effect
void move_right(struct buffer *buf) {
	if (!buf) return;
	if (buf->cursor == buf->tail) return;
	buf->cursor = buf->cursor->next;
}

// sets the insert mark so that it is to the left of the n-th character
//    - characters are 0-indexed, so set(buf, 0) sets the insert mark to the beginning of the buffer
//    - n may be equal to the length of the buffer; in this case, the insert mark is set to the right of the last character
//
// pre-condition:  0 <= n <= len(buf)
void set(struct buffer *buf, int n) {
	if (!buf) return;

	struct node *current = buf->head->next;
	int i = 0;

	while (i < n && current != buf->tail) {
		current = current->next;
		i++;
	}

	buf->cursor = current;
}

// returns c, where:
//    - c->left is the string to the left of the insert mark
//    - c->right is the string to the right of the insert mark
struct buffer_contents *contents(struct buffer *buf) {
	if (!buf) return NULL;

	// calloc initializes memory to 0
	struct buffer_contents *cnt = calloc(1, sizeof(struct buffer_contents));
	if (!cnt) return NULL;

	// calculate lengths of left and right parts
	int len_left = 0;
	struct node *current = buf->head->next;
	while (current != buf->cursor) {
		len_left++;
		current = current->next;
	}

	int len_right = 0;
	current = buf->cursor;
	while (current != buf->tail) {
		len_right++;
		current = current->next;
	}

	// allocate memory for left and right strings
	cnt->left = calloc(len_left + 1, sizeof(char));
	if (!cnt->left) { free(cnt); return NULL; }

	cnt->right = calloc(len_right + 1, sizeof(char));
	if (!cnt->right) { free(cnt->left); free(cnt); return NULL; }

	// fill left string
	current = buf->head->next;
	for (int i = 0; i < len_left; ++i) {
		cnt->left[i] = current->c;
		current = current->next;
	}

	// fill right string
	current = buf->cursor;
	for (int i = 0; i < len_right; i++) {
		cnt->right[i] = current->c;
		current = current->next;
	}

	return cnt;
}

// the 0-indexed flat position of the cursor in the buffer (i.e. the number of nodes between head and cursor)
int cursor_pos(struct buffer *buf) {
	int pos = 0;
	struct node *n = buf->head->next;
	while (n != buf->cursor) { pos++; n = n->next; }
	return pos;
}

// returns a freshly allocated string containing all characters in the buffer in order
// (note: the caller is responsible for freeing it)
char *buf_to_string(struct buffer *buf) {
	int len = 0;
	struct node *n = buf->head->next;
	while (n != buf->tail) { len++; n = n->next; }

	char *s = calloc(len + 1, sizeof(char));
	n = buf->head->next;
	for (int i = 0; i < len; i++) { s[i] = n->c; n = n->next; }
	return s;
}