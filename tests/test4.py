#!/usr/bin/env python3
import curses

screen = curses.initscr()
# curses.raw() - don't know why, but this doesn't work.
screen.clear()

screen.addstr("Username:  ")
username = screen.getstr()

screen.addstr("Password:  ")
curses.noecho()
password = screen.getstr()
screen.refresh()
curses.echo()
screen.refresh()

# Not sure why this part doesn't print, but I haven't
# coded Python in ages.  But I'd bet it's something
# obvious to a truly hard core Pythonista. Whatever the
# de-whammying incantation is, it's clearly not refresh
# or "doupdate" (what's a doup?  Apparently some kind of
# date... that can't be right... not a standard ncurses
# thing, that's for sure.  Goofy.  But the bottom line is,
# yes, Python curses works with Shell Yeah.  :-)
# It's just... fiddlybits.  Mysterious boogabooga 0xF00.
# Sneakski McSubtleton strikes again.  Boo.  :-D
if username == "Shell" and password == "Yeah!":
	screen.addstr("Welcome back!\r\n")
	curses.doupdate()
else:
	screen.addstr("Sorry, no.\r\n")
	curses.doupdate()
screen.refresh();
curses.doupdate()

screen.addstr("Press ENTER to end the program.\r\n")
screen.refresh();
screen.getstr()

# Don't know why, but this gives me an error over SSH
try:
	curses.endwin()
except:
	pass

'''
So yeah... it works, but you better know the Python version of
ncurses better than I do if you want it to work correctly.  :-D
'''
