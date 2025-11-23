# Building from source

This project only has two dependencies:

1. Linux.  It requires headers/libs like "unistd" and "pthread"
2. GCC.  On Debian, run `sudo apt-get install build-essential`
3. LibSSH.  On Debian, run `sudo apt-get install libssh-dev`

And my Makefile is crazy simple.  The source code and Makefile are in the "src" folder.
