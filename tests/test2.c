#define IO_DEFINITIONS_HERE
#include "io.h"

int main() {
	/* Apps not using ncurses or similar should enable "raw mode"
	another way.  I created a function to help with this. */
	enableRawMode();
	
	/* Clear the screen; any time you print something without a
	new-line, call fflush(stdout) to send it to the user. */
	printf("\033[2J\033[H");
	fflush(stdout);
	
	// And from here it's basically an echo loop.
	char input[80];
	while (1) {
		printf("\033[1;33mType something:\033[0m  ");
		fflush(stdout);
		readLine(input, 80);
		if (!strcmp(input, "exit")) {
			printf("\033[2J\033[HOkay, seeya.  :-)\r\n\n");
			fflush(stdout);
			break;
		}
		printf("\033[1;33mYou typed:\033[0m  \"%s\"\r\n\n", input);
		fflush(stdout);
	}
	return 0;
}

