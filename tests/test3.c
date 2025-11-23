#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <ncurses.h>

int main() {
	initscr();
	raw();
	keypad(stdscr, true);
	char username[20], password[20];
	clear();
	mvprintw(3, 10, " _      _____   _____   _   _   _");
	mvprintw(4, 10, "| |    |  _  | |  ___| | | | \\ | |");
	mvprintw(5, 10, "| |    | | | | | |  _  | | |  \\| |");
	mvprintw(6, 10, "| |__  | |_| | | |_| | | | | |\\  |");
	mvprintw(7, 10, "|____| |_____| |_____| |_| |_| \\_|");
	mvprintw(9, 15, "Username: ");
	mvprintw(10, 15, "Password: ");
	
	echo();
	move(9, 30);
	getnstr(username, 20);
	
	move(10, 30);
	noecho();
	getnstr(password, 20);
	
	if (!strcmp(username, "Shell") && !strcmp(password, "Yeah!"))
		mvprintw(12, 10, "Welcome back!");
	else mvprintw(12, 10, "Sorry, no.");
	mvprintw(14, 10, "Press ENTER to end the program.");
	getnstr(password, 20);
	
	endwin();
	
	/* Not sure why, but with this ncurses program, I get a lot of
	"bad packet length" errors.  Just doing fflush(stdout); doesn't
	seem to fix it either.  Someday, someone more knowledgeable
	about the murky depths of the internals of libssh can help.  But
	we know the issue is not the server, because tests 1 and 2 don't
	give me that error when I disconnect. */
	fflush(stdout);
	return 0;
}

