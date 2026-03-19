# text editor

a terminal text editor written in C, built on a doubly-linked list buffer. originally written for my data structures & algorithms course (COMP211), however, i really liked this project so i wanted to add a few features.


## features

- **raw terminal mode**: keypresses are handled immediately without waiting for `enter`, using `termios` to disable canonical mode and echoing.

- **multiline editing**: newlines are stored as regular characters in the flat buffer. up and down arrows preserve column position across lines of different lengths.

- **undo / redo**: every insert and delete is recorded on a stack of `struct action` entries. undo reverses the operation and pushes it to the redo stack; any new edit clears the redo stack.

- **search**: `ctrl-F` opens an incremental search prompt in the status bar. matches are highlighted in reverse video as you type and the cursor follows the active match. wraps around the end of the buffer.

- **selections**: `shift + arrow keys` extends a selection from an anchor point. the selected region is highlighted in blue. cut, copy, and paste all operate on the selection.

- **syntax highlighting**: C keywords are highlighted in bold blue, strings and character literals in yellow, comments in green, numbers in cyan, preprocessor directives in magenta.

- **line numbers**: printed in the left gutter in dark grey, with the current line's number in yellow. the current line has a subtle background highlight.

- **mouse support**: click anywhere in the buffer to reposition the cursor. the gutter width is accounted for so clicking on a line number lands at the start of that line.

- **file I/O**: pass a filename as a command-line argument to load it on startup. `ctrl-S` writes the buffer back to the same file. the status bar shows `[+]` when there are unsaved changes.


## setup
```
make
```
this produces an executable called `editor`.


## usage

```
./editor              # start with an empty buffer
./editor myfile.c     # open an existing file
```


## controls

### navigation

| key | action |
|-|-|
| arrow keys | move cursor |
| `ctrl-A` | jump to start of line |
| `ctrl-E` | jump to end of line |
| click | reposition cursor |

### editing

| key | action |
|-|-|
| any printable key | insert character |
| `enter` | insert newline |
| `backspace` | delete character to the left |
| `delete` | delete character to the right |
| `ctrl-Z` | undo |
| `ctrl-Y` | redo |

### selection

| key | sction |
|-|-|
| `shift + arrow keys` | extend selection |
| `ctrl-C` | copy selection |
| `ctrl-X` | cut selection |
| `ctrl-V` | paste |
| `escape` | deselect |

typing with an active selection replaces it.

### search

| key | action |
|-|-|
| `ctrl-F` | enter search mode |
| type | append to query — jumps to first match live |
| `n` | next match |
| `N` | previous match |
| `enter` | confirm (cursor stays on match) |
| `escape` | cancel (cursor returns to original position) |

### file

| key | action |
|-|-|
| `ctrl-S` | save |
| `ctrl-Q` | quit |