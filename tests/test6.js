#!/usr/bin/env node
const readline = require('readline');

// Create a readline interface
const rl = readline.createInterface({
  input: process.stdin,
  output: process.stdout,
});

// Enable keypress events
readline.emitKeypressEvents(process.stdin);
if (process.stdin.isTTY) {
  process.stdin.setRawMode(true);
}

// Here's a simple echo loop, a little like test1.c.
// Note that unlike that version, ANSI escape sequences don't work.
// They throw an INVALID_ARG_TYPE or something I forget.  Weird.
// But I don't really care for Node - I literally just installed it
// so I could see if Shell Yeah could serve Node apps.  It can.  :-)
process.stdin.on('keypress', (str, key) => {
  if (key.name === 'c' && key.ctrl) {
    console.log('Exiting...\r\n');
    rl.close();
  }
	if (key == "\n")
		process.stdout.write("\r\n");
	else process.stdout.write(str);
});

// Prompt the user
rl.prompt();

