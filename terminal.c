// raw mode and mouse reporting


#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>

#include "terminal.h"

// holds the terminal's original attributes so they can be restored on exit
struct termios orig_termios;

// prints an error message for s and exits with failure status
void die(const char *s) {
	perror(s);
	exit(1);
}

// restores the terminal to its original attributes and disables mouse reporting
//    - it is registered with atexit() so it is called automatically on program exit
void disable_raw_mode(void) {
	printf("\033[?1006l");   // disable SGR mouse reporting
	printf("\033[?1000l");   // disable mouse click reporting
	fflush(stdout);
	if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios) == -1)
		die("tcsetattr");
}

// puts the terminal into raw mode by turning off canonical mode, echo, signals, and various other processing features 
// so that keypresses are delivered to the program immediately and unmodified 
//    - mouse click reporting is enabled in SGR mode so that click coordinates can be parsed
void enable_raw_mode(void) {
	if (tcgetattr(STDIN_FILENO, &orig_termios) == -1) die("tcgetattr");
	atexit(disable_raw_mode);
	printf("\033[?1000h");      // enable mouse click reporting
	printf("\033[?1006h");      // enable SGR extended mouse mode
	fflush(stdout);

	struct termios raw = orig_termios;
	raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
	raw.c_oflag &= ~(OPOST);
	raw.c_cflag |= (CS8);
	raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
	raw.c_cc[VMIN] = 0;
	raw.c_cc[VTIME] = 1;

	if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1) die("tcsetattr");
}