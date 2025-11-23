#ifndef _IO_H
#define _IO_H

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>

/**
 * Turns "raw mode" on; this disables key echo and
 * turns off line buffering.  This is the mode Shell
 * Yeah expects; if you don't call it, and just do
 * i.e. fgets, it just won't look right.  The chars
 * would still be read, but it wouldn't break on a
 * new-line.  It wouldn't stop until you read all n
 * characters.  That makes this function helpful for
 * apps that aren't using ncurses or running "stty".
 */
void enableRawMode(void);

/**
 * Turns "raw mode" off; not particularly useful for
 * apps hosted over SSH with Shell Yeah, but still a
 * good thing to have on hand.
 */
void disableRawMode(void);

/**
 * Like fgets, but works better with Shell Yeah
 * @param[out] The user's input will be saved here
 * @param[in] The size of the output buffer, in bytes
 * @todo Implement Backspace, Delete, Home, End, and arrow
 * key support, and block other keys with escape sequences
 * (right now, what you type is what you type, with no way
 * to make corrections)
 */
void readLine(char* buffer, size_t size);



// ======================================================================

#ifdef IO_DEFINITIONS_HERE

struct termios orig_termios;

void disableRawMode(void) {
	tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
}

void enableRawMode(void) {
	tcgetattr(STDIN_FILENO, &orig_termios);
	atexit(disableRawMode);
	struct termios raw = orig_termios;
	raw.c_lflag &= ~(ECHO | ICANON);
	tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
}

void readLine(char* buffer, size_t size) {
	size_t i = 0;
	int ch;
	memset(buffer, 0, size);
	size--; // so it's always NULL-terminated
	for (; i<size; i++) {
		ch = fgetc(stdin);
		printf("%c", ch);
		fflush(stdout);
		if (ch == '\r' || ch == '\n') {
			printf("\r\n");
			fflush(stdout);
			break;
		}
		buffer[i] = ch;
	}
}

#endif
#endif

