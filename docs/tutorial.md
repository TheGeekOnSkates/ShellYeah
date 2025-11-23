# Getting started

## Step 1: Code your game or other app

This is the fun part, and isn't limited to just C/C++.  But there are a couple things you need to know:

### Make sure input is "raw"

This server works in "raw mode" - that is, without line buffering, and without "echoing" what the user types.  So not just any old command-line app will work here.  If your program calls "fgets" or similar, the user won't see what s/he is typing, and the program will continue reading teh enire buffer (so pressing Enter doesn't work like it usually would).  But there are workarounds (see the "tests" folder for how I did it).  If your program can turn on raw mode, this is a non-issue.

### Make sure output is "flushed"

Input may not be buffered, but output is.  It's weird, an ancient quirk where any text not ending in a new-line character ("\n") gets stored in a buffer instead of being printed.  So either end all your output with "\n", or call your language's equivalent to `fflush(stdout);`.  Otherwise, users might not see your output until a new-line is printed.

### An easy way to do this is with ncurses

Or I guess any language with an ncurses-like library (I know Python has one, I've heard PHP has one, etc.).

### I gave examples in 5 languages.  B-)

The "tests" folder contains examples in:

* C
* Python
* JavaScript (so TypeScript, CoffeeScript etc. will probably work too)
* GForth (note though that you'll have to "killall gforth" after stopping the server - unlike the others, the processes keep running)
* PHP

The C and Python examples use ncurses; PHP and Node has some hoop-jumping to do, but it can be done.  And GForth works great without any ncurses-like functionality (though I'm sure by running the "stty" command you can get non-blocking I/O, which of course GForth doesn't have).

So you've got a few options to learn from if you're not sure how.

----------------------------------------------------------------------

## Step 2: Edit the Shell Yeah config file

It's not XML, or JSON, or YAML, or even INI.  It's plain text, designed to be as human-readable as possible.  And it's not in some obscure remote location like `/etc/who/cares/conf/d.conf.d.whatever`.  It's in a simple "config.txt" file that should go in the same place as your binary.  On a similar note, logs will be written to a "log.txt" in the same location.  But now I'm getting a little off-topic.

Here are the fields in the config file:

* **Command:** The command to run (your game or other program).  It shouldn't take any "arguments" (inputs).  But it can be in any language, so long as it will run.
* **Host:** In my experience, this is "0.0.0.0" (without the quotation marks).  I'm sure someone more in tune with the server universe might need or want to put something else in here, but I guss it's an IP address.
* **Port:** This should probably be something other than the regular SSH port (I think that's 22?  Sorry, I'm a programmer, not a sysadmin/IT technician, so my knowledge of stuff like that is limited).  I found 2222 worked well in testing.
* And the others are the private "host keys" needed for SSH to work (available options are "RSA", "ED22519", and "ECDSA").  Again, as often as I use SSH, there's a lot to this that I don't fully understand.  Shell Yeah supports all three of them, but it requires at least one.  I have a "create-keys.sh" script to create those.

You can see an example of what this file is supposed to look like in the "bin" folder.

----------------------------------------------------------------------

## Step 3: Start the server

It doesn't take any command-line options, just run the `shellyeah` program.  Make sure that either your command and keys (in config.txt) use absolute paths, or that you're CD'ed into the right place when you run the command.

To connect to your server from your computer or another device, the command is `ssh -p <port> <server>` (with `<port>` and `<server>` replaced with your port number and server name or IP).  For example, on my local network, the command looked like this: `ssh -p 2222 raspberrypi.local`

Note that things beyond Shell Yeah's control (fire walls, VPNs etc.) might need to be changed to make it work.  That's way beyond the scope of this little tutorial, and I'm very much a noob in that area, so I wouldn't listen to me anyway.  :-D

