#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#define IO_DEFINITIONS_HERE
#include "io.h"

int main() {
	int ch;
	
	/* Apps not using ncurses or similar should enable "raw mode"
	another way.  I created a function to help with this. */
	enableRawMode();
	
	/* Clear the screen; any time you print something without a
	new-line, call fflush(stdout) to send it to the user. */
	printf("\033[2J\033[H");
	fflush(stdout);
	
	// This has a new-line, but I'm doing it anyway. :-D
	printf("Welcome back.\r\n");
	fflush(stdout);
	
	// And from here it's basically an echo loop.
	while (1) {
		ch = fgetc(stdin);  // Read a char
		printf("%c", ch);   // Print the same char
		fflush(stdout);     // Send to the user
		
		// If the char is "Q", clear the screen and exit
		if (ch == 'Q') {
			printf("\033[2J\033[H");
			fflush(stdout);
			break;
		}
	}
	return 0;
}

