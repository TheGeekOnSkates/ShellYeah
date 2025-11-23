#!/usr/bin/env php
<?php

// Similar to my "readLine" function in io.h
function read() {
	$line = "";
	while (true) {
		$ch = fgetc(STDIN);
		if ($ch === false || $ch == '') continue;
		if ($ch == "\r" || $ch == "\n") {
			printf("\r\n");
			fflush(STDOUT);
			break;
		}
		$line .= $ch;
		echo $ch;
		fflush(STDOUT);
	}
	return $line;
}

while (true) {
	printf("\033[1;36mType something:\033[0m   ");
	fflush(STDOUT);
	$input = read();
	if ($input == "exit") {
		printf("Okay, seeya.  :-)\r\n");
		fflush(STDOUT);
		exit();
	}
	printf("\033[1;32mYou typed:\033[0m  \"%s\"\r\n", $input);
	fflush(STDOUT);
}
