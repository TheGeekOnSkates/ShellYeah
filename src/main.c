// Program       Shell Yeah!
// Purpose:      An SSH server for command-line software
// Author:       The Geek on Skates
// Version:      1.0.0
// License:      The UNLICENSE
// ===================================================================

// -------------------------------------------------------------------
// DEPENDENCIES
// -------------------------------------------------------------------

// Standard C stuff
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>

// Linux/Unix-specific stuff
#include <pthread.h>
#include <signal.h>
#include <unistd.h>
#include <sys/wait.h>

// LibSSH
#include <libssh/libssh.h>
#include <libssh/server.h>

// A logging utility I created
#define LOG_DEFINITIONS_HERE
#include "Log.h"



// -------------------------------------------------------------------
// CONFIG FILE STUFF
// -------------------------------------------------------------------

// Stores info from the config file
typedef struct _Config {
	char command[256];      // The command to run
	char host[32];          // For me, usually "0.0.0.0"
	char port[8];           // The port number ("22", "2222", etc.)
	char rsa[PATH_MAX];     // The RSA host key
	char ecdsa[PATH_MAX];   // The ECDSA host key
	char ed25519[PATH_MAX]; // The ED25519 host key
} Config;

bool GetConfigFilePath(char* path) {
	/**
	 * Figures out where to look for the config file
	 * @param[out] A buffer of PATH_MAX + 12 characters
	 * (the config file path will be stored here)
	 */
	static char temp[PATH_MAX];
	Log("GetConfigFilePath: Called");
	
	// readlink doesn't add a NULL terminator, so
	memset(path, 0, sizeof(temp));
	memset(path, 0, PATH_MAX + 12);
	
	// Get the app's path, followed by "config.txt"
	if (readlink("/proc/self/exe", temp, PATH_MAX) == -1) {
		LogError("GetConfigFilePath: readlink failed");
		return false;
	}
	(void)snprintf(path, PATH_MAX + 12, "%s/config.txt", dirname(temp));
	
	Log("GetConfigFilePath: Done");
	return true;
}

bool ReadConfigFile(Config* config) {
	/**
	 * Reads the config file into a struct
	 * @param[out] The struct to fill with data
	 * @returns True if it works, false if it fails
	 */
	Log("ReadConfigFile: Called");
	
	// Get the config file path
	static char path[PATH_MAX + 12];
	if (!GetConfigFilePath(path)) return false;
	
	// Open the file
	FILE* file = fopen(path, "r");
	if (!file) {
		LogError("ReadConfigFile: Failed to open file");
		return false;
	}
	
	// Read it, line by line, filling in our config info
	char line[PATH_MAX * 2], * token;
	while (!feof(file)) {
		(void)fgets(line, PATH_MAX * 2, file);
		if (ferror(file)) break;
		char* newline = strchr(line, '\n');
		if (newline) newline[0] = 0;
		
		// Split the line, using ":" as a delimiter
		// The format for this config file is human-readable text.
		// "Command: /path/to/app", "Port: 22", etc.
		token = strtok(line, ":");
		if (!token) continue;
		if (!strcmp(token, "Command")) {
			token = strtok(NULL, ":\n");
			if (token == NULL) continue;
			while(token[0] == ' ' || token[0] == '\t') token++;
			(void)strncpy(config->command, token, 256);
			continue;
		}
		if (!strcmp(token, "Host")) {
			token = strtok(NULL, ":");
			if (token == NULL) continue;
			while(token[0] == ' ' || token[0] == '\t') token++;
			(void)strncpy(config->host, token, 32);
			continue;
		}
		if (!strcmp(token, "Port")) {
			token = strtok(NULL, ":");
			if (token == NULL) continue;
			while(token[0] == ' ' || token[0] == '\t') token++;
			(void)strncpy(config->port, token, 8);
			continue;
		}
		if (!strcmp(token, "Host key (RSA)")) {
			token = strtok(NULL, ":");
			if (token == NULL) continue;
			while(token[0] == ' ' || token[0] == '\t') token++;
			(void)strncpy(config->rsa, token, PATH_MAX);
			continue;
		}
		if (!strcmp(token, "Host key (ED25519)")) {
			token = strtok(NULL, ":");
			if (token == NULL) continue;
			while(token[0] == ' ' || token[0] == '\t') token++;
			(void)strncpy(config->ed25519, token, PATH_MAX);
			continue;
		}
		if (!strcmp(token, "Host key (ECDSA)")) {
			token = strtok(NULL, ":");
			if (token == NULL) continue;
			while(token[0] == ' ' || token[0] == '\t') token++;
			(void)strncpy(config->ecdsa, token, PATH_MAX);
			continue;
		}
	}
	
	// check for read errors
	if (ferror(file)) {
		LogError("ReadConfigFile: Failed to read file");
		(void)fclose(file);
		return false;
	}
	
	// Close the file and we're done
	if (fclose(file)) {
		LogError("ReadConfigFile: Failed to close file");
		return false;
	}
	Log("ReadConfigFile: Done");
	return true;
}



// -------------------------------------------------------------------
// GLOBAL VARIABLES
// -------------------------------------------------------------------

ssh_bind sshbind = NULL;
Config config = { 0 };



// -------------------------------------------------------------------
// INITIAL SETUP FUNCTIONS
// -------------------------------------------------------------------

bool KeepServerRunning(void) {
	/**
	 * Prevents SIGPIPE from killing the server on broken writes
	 */
	Log("KeepServerRunning: Called");
	
	// Set up the struct telling the OS how to handle the signal
	struct sigaction sa;
	sa.sa_handler = SIG_IGN;     // Ignore it
	sigemptyset(&sa.sa_mask);    // Don't block any signals
	sa.sa_flags = 0;             // No special flags
	
	// Check for errors
	if (sigaction(SIGPIPE, &sa, NULL)) {
		LogError("KeepServerRunning: sigaction failed");
		return false;
	}
	
	// And we're done
	Log("KeepServerRunning: Done");
	return true;
}

ssh_bind SetUpSSHConfig(Config* config) {
	/**
	 * Sets up the SSH "bind" pointer (most server settings are
	 * added to this pointer)
	 * @param[in] The info read from the config file
	 * @returns A pointer to the "listening socket", the piece
	 * that apparently handles most of the connection stuff.
	 */
	Log("SetUpSSHConfig: Called");
	ssh_bind sshbind = ssh_bind_new();
	if (!sshbind) {
		LogLibraryError("SetUpSSHConfig: ssh_bind failed",
			ssh_get_error(sshbind));
		return NULL;
	}
	Log("SetUpSSHConfig: sshbind pointer acquired");
	
	if (ssh_bind_options_set(sshbind, SSH_BIND_OPTIONS_BINDADDR, config->host)) {
		ssh_bind_free(sshbind);
		LogLibraryError("SetUpSSHConfig: failed to set host",
			ssh_get_error(sshbind));
		return NULL;
	}
	Log("SetUpSSHConfig: host configured");
	
	if (ssh_bind_options_set(sshbind, SSH_BIND_OPTIONS_BINDPORT_STR,
	config->port)) {
		ssh_bind_free(sshbind);
		LogLibraryError("SetUpSSHConfig: failed to set port",
			ssh_get_error(sshbind));
		return NULL;
	}
	Log("SetUpSSHConfig: port configured");
	
	/* Next, set the keys; users might not want all 3, so we need
	to check if the strings are empty */
	if (config->rsa[0]) {
		if (ssh_bind_options_set(sshbind, SSH_BIND_OPTIONS_HOSTKEY,
		config->rsa)) {
			ssh_bind_free(sshbind);
			LogLibraryError("SetUpSSHConfig: failed to set RSA key",
				ssh_get_error(sshbind));
			return NULL;
		}
		Log("SetUpSSHConfig: RSA host key configured");
	}
	if (config->ed25519[0]) {
		if (ssh_bind_options_set(sshbind, SSH_BIND_OPTIONS_HOSTKEY,
		config->ed25519)) {
			ssh_bind_free(sshbind);
			LogLibraryError("SetUpSSHConfig: failed to set ED25519 key",
				ssh_get_error(sshbind));
			return NULL;
		}
		Log("SetUpSSHConfig: ED25519 host key configured");
	}
	if (config->ecdsa[0]) {
		if (ssh_bind_options_set(sshbind, SSH_BIND_OPTIONS_HOSTKEY,
		config->ecdsa)) {
			ssh_bind_free(sshbind);
			LogLibraryError("SetUpSSHConfig: failed to set ECDSA key",
				ssh_get_error(sshbind));
			return NULL;
		}
		Log("SetUpSSHConfig: ECDSA host key configured");
	}
	
	// If it gets here, our first pointer is all set
	Log("SetUpSSHConfig: Done");
	return sshbind;
}

bool AcceptAuth(ssh_session session) {
	/**
	 * Handles SSH authentication requests from a client.
	 * This function loops through incoming SSH messages
	 * until it finds an authentication request. Depending
	 * on config, it either:
	 *  - Accepts all connections without authentication
	 *	(anonymous mode).
	 *  - Validates the client's public key against an
	 *	authorized list (key mode).
	 * @param[in] session The SSH session object representing
	 * the client connection.
	 * @return true if authentication succeeds, false otherwise.
	 */
	ssh_message msg;

	while ((msg = ssh_message_get(session)) != NULL) {
		if (ssh_message_type(msg) != SSH_REQUEST_AUTH) {
			ssh_message_reply_default(msg);
			ssh_message_free(msg);
			continue;
		}

		/* TO-DO: Someone more knowledgeable about the deep internals
		of SSH will need to add support for keys if s/he wants that.
		At the time of this writing, the AI that has been guiding me
		through this project is clueless about -Werror and deprecated
		APIs.  As for passwords... apps can do that.  That can be in
		database tables, or files, or whatever.  Not to mention, apps
		can have much cooler login screens (lol).  So right now, the
		server doesn't do any built-in authentication.  It's all in
		"anonymous mode", like SSH Tron. */
		if (ssh_message_subtype(msg) == SSH_AUTH_METHOD_NONE) {
			ssh_message_auth_reply_success(msg, 0);
			ssh_message_free(msg);
			return true;
		}

		// If it gets here, the auth request was password or key.
		LogLibraryError("Unsupported authentication method", 
			ssh_get_error(session));
		ssh_message_reply_default(msg);
		ssh_message_free(msg);
		return false;
	}

	// If it gets here, there was no authentication request.
	LogLibraryError("No authentication message received", 
		ssh_get_error(session));
	return false;
}

ssh_channel AcceptChannel(ssh_session session) {
	/**
	 * Accepts an "open channel" request from the client.  This
	 * function waits for an incoming SSH message that requests
	 * opening a session channel. If a valid request is received,
	 * it accepts and returns the new channel. Otherwise, it logs
	 * errors and returns NULL.
	 * @param The SSH session object representing the
	 * client connection.
	 * @returns The accepted channel object on success,
	 * or NULL if the request failed or was invalid.
	 */
	ssh_message msg;
	ssh_channel chan = NULL;

	// Loop through messages until we find a channel open request
	while ((msg = ssh_message_get(session)) != NULL) {
		if (ssh_message_type(msg) == SSH_REQUEST_CHANNEL_OPEN &&
			ssh_message_subtype(msg) == SSH_CHANNEL_SESSION) {

			// Accept the channel open request
			chan = ssh_message_channel_request_open_reply_accept(msg);
			if (chan == NULL) {
				// If libssh failed to create the channel, log the error
				LogLibraryError("Failed to accept channel open request", ssh_get_error(session));
			}
			ssh_message_free(msg);
			break; // Exit loop once we handled the request
		}

		// Not a channel open request → reply default and continue
		ssh_message_reply_default(msg);
		ssh_message_free(msg);
	}

	// If no channel was created, log an error
	if (chan == NULL) {
		LogLibraryError("No valid channel open request received", ssh_get_error(session));
	}

	return chan;
}

bool AcceptPtyAndShell(ssh_session session) {
	/**
	 * Accept PTY and shell requests from the client.  Many SSH
	 * clients request a pseudo-terminal (PTY) and then a shell
	 * after opening a channel. This function loops through
	 * incoming messages until it finds and accepts those requests.
	 * @param session The SSH session object representing the
	 * client connection.
	 * @returs true if a shell request was successfully accepted,
	 * false otherwise.
	 */
	ssh_message msg;
	bool shell_ok = false;

	// Loop until we see a shell request
	while ((msg = ssh_message_get(session)) != NULL) {
		if (ssh_message_type(msg) == SSH_REQUEST_CHANNEL &&
			ssh_message_subtype(msg) == SSH_CHANNEL_REQUEST_PTY) {
			// Accept PTY request
			ssh_message_channel_request_reply_success(msg);
		} else if (ssh_message_type(msg) == SSH_REQUEST_CHANNEL &&
			ssh_message_subtype(msg) == SSH_CHANNEL_REQUEST_SHELL) {
			// Accept shell request
			ssh_message_channel_request_reply_success(msg);
			shell_ok = true;
			ssh_message_free(msg);
			break; // Done once shell is granted
		} else {
			// Not PTY or shell → reply default
			ssh_message_reply_default(msg);
		}
		ssh_message_free(msg);
	}

	if (!shell_ok) LogLibraryError("No shell request received", 
		ssh_get_error(session));
	return shell_ok;
}



// -------------------------------------------------------------------
// fUNCTIONS FOR PIPING SSH I/O TO STDIN/STDOUT
// -------------------------------------------------------------------

typedef struct {
	/**
	 * Represents a "shuttle" thread for moving data between an SSH channel
	 * and a local process).   Each instance is a thread that continuously
	 * copies data in one direction until a stop flag is set.
	 */
	ssh_channel chan;         // The SSH channel object (network side).
	int fd;                   // The local pipe to stdin/stdout.
	int direction;            // Direction of data flow:
                            //     0 = channel to child stdin
                            //     1 = child stdout to channel
	volatile int *stop_flag;  // Shared flag used to signal both shuttle
                            // threads to stop.
} ShuttleInfo;

void *ShuttleThread(void *arg) {
	/**
	 * Thread function that shuttles data between an SSH channel
	 * and a child process file descriptor.  Each shuttle thread
	 * runs in one direction:
	 *   - If direction == 0: read from channel and write to child stdin
	 *   - If direction == 1: read from child stdout and write to channel
	 * The thread exits when EOF or an error occurs, or when the shared
	 * stop_flag is set. Both shuttle threads share the same stop_flag
	 * so that if one side closes, the other side also terminates.
	 * @param arg Pointer to a ShuttleInfo struct
	 * @return NULL Always returns NULL when the thread exits.
	 */


	ShuttleInfo *s = (ShuttleInfo *)arg;
	char buf[512];
	int n;

	if (s->direction == 0) {
		// --- Channel -> child stdin ---
		while (!*s->stop_flag && ssh_channel_is_open(s->chan)) {
			n = ssh_channel_read(s->chan, buf, sizeof(buf), 0);
			if (n > 0) {
				ssize_t w = write(s->fd, buf, n);
				if (w <= 0) {
					LogError("Failed to write to child stdin");
					break; // child stdin closed or error
				}
			} else if (n == 0) {
				// EOF from channel
				break;
			} else {
				LogLibraryError("Error reading from channel",
					ssh_get_error(s->chan));
				break;
			}
		}
		
		// Close child's stdin to signal EOF
		close(s->fd);
		
	} else {
		// --- Child stdout -> channel ---
		while (!*s->stop_flag) {
			n = read(s->fd, buf, sizeof(buf));
			if (n > 0) {
				int w = ssh_channel_write(s->chan, buf, n);
				if (w <= 0) {
					LogLibraryError("Failed to write to channel", ssh_get_error(s->chan));
					break; // channel closed or error
				}
			} else if (n == 0) {
				// Child stdout EOF
				break;
			} else {
				LogError("Error reading from child stdout");
				break;
			}
		}
		// Close our read end
		close(s->fd);
	}

	// Signal stop to the other shuttle thread
	*s->stop_flag = 1;

	return NULL;
}

static void ServeProgram(ssh_channel chan, char *cmd, char **args) {
	/**
	 * Launches a child process and relay data between it and an SSH channel.
	 * This function forks a child process to run the specified command,
	 * sets up pipes for stdin/stdout, and creates two shuttle threads:
	 *   - One thread copies data from the SSH channel into the child's stdin.
	 *   - Another thread copies data from the child's stdout to the channel.
	 *
	 * The parent waits for the child to exit, signals the shuttle threads
	 * to stop, and then closes the channel cleanly.
	 *
	 * @param[in] The SSH channel connected to the client.
	 * @param[in] The command to run (like a game binary).
	 * @param[in] Command-line inputs for the program; this is NULL, 
	 */
	int in_fds[2], out_fds[2];

	// Create pipes: in_fds for child stdin, out_fds for child stdout/stderr
	if (pipe(in_fds) < 0) {
		LogError("pipe(in_fds) failed");
		return;
	}
	if (pipe(out_fds) < 0) {
		LogError("pipe(out_fds) failed");
		close(in_fds[0]); close(in_fds[1]);
		return;
	}

	pid_t pid = fork();
	if (pid < 0) {
		// fork failed
		LogError("fork failed");
		close(in_fds[0]); close(in_fds[1]);
		close(out_fds[0]); close(out_fds[1]);
		return;
	}

	if (pid == 0) {
		// Child: set up stdin/stdout/stderr and exec the command
		if (dup2(in_fds[0], STDIN_FILENO) < 0) {
			LogError("dup2(in_fds[0] -> stdin) failed");
			_exit(127);
		}
		if (dup2(out_fds[1], STDOUT_FILENO) < 0) {
			LogError("dup2(out_fds[1] -> stdout) failed");
			_exit(127);
		}
		if (dup2(out_fds[1], STDERR_FILENO) < 0) {
			LogError("dup2(out_fds[1] -> stderr) failed");
			_exit(127);
		}

		// Close unused pipe ends in the child
		close(in_fds[1]);
		close(out_fds[0]);

		// Replace process image with requested program
		execvp(cmd, args);

		// If execvp returns, it failed
		LogError("execvp failed");
		_exit(127);
	}

	// Parent: close unused ends of pipes
	close(in_fds[0]);
	close(out_fds[1]);

	volatile int stop_flag = 0;

	// Shuttle A: channel -> child stdin
	ShuttleInfo a = {
		.chan = chan,
		.fd = in_fds[1],
		.direction = 0,
		.stop_flag = &stop_flag
	};
	pthread_t t1;
	if (pthread_create(&t1, NULL, ShuttleThread, &a) != 0) {
		LogError("pthread_create for shuttle A failed");
		stop_flag = 1;
		close(in_fds[1]);
		close(out_fds[0]);
		// We won’t join since thread wasn’t created; bail out
		return;
	}

	// Shuttle B: child stdout -> channel
	ShuttleInfo b = {
		.chan = chan,
		.fd = out_fds[0],
		.direction = 1,
		.stop_flag = &stop_flag
	};
	pthread_t t2;
	if (pthread_create(&t2, NULL, ShuttleThread, &b) != 0) {
		LogError("pthread_create for shuttle B failed");
		stop_flag = 1;
		// Ask A to stop and join it to avoid leaking threads
		pthread_join(t1, NULL);
		close(out_fds[0]);
		return;
	}

	// Wait for child process to exit
	int status = 0;
	if (waitpid(pid, &status, 0) < 0) {
		LogError("waitpid failed");
	}

	// Signal shuttle threads to stop
	stop_flag = 1;

	// Close the channel cleanly; client sees EOF
	if (ssh_channel_write(chan, "\n", 1) <= 0) {
		LogLibraryError("ssh_channel_write newline failed", ssh_get_error(chan));
	}
	if (ssh_channel_send_eof(chan) != SSH_OK) {
		LogLibraryError("ssh_channel_send_eof failed", ssh_get_error(chan));
	}
	if (ssh_channel_close(chan) != SSH_OK) {
		LogLibraryError("ssh_channel_close failed", ssh_get_error(chan));
	}

	// Join shuttle threads
	pthread_join(t1, NULL);
	pthread_join(t2, NULL);

	// Close remaining pipe ends (defensive)
	close(in_fds[1]);
	close(out_fds[0]);
}

static void *SessionThread(void *arg) {
	/**
	 * Thread entry point for handling a single SSH client session.
	 * This function performs the full handshake for one client:
	 *  - Key exchange
	 *  - Authentication
	 *  - Channel open
	 *  - PTY + shell acceptance
	 *  - Echo loop (replace with game logic later)
	 *
	 * @param Pointer to a wrapper struct containing the ssh_session.
	 * @return NULL Always returns NULL when the thread exits.
	 */
	ssh_session session = (ssh_session)arg;
	
	// Do the SSH key handshake
	if (ssh_handle_key_exchange(session)) {
		LogLibraryError("SessionThread: ssh_handle_key_exchange failed",
			ssh_get_error(sshbind));
		goto done;
	}
	
	/* Shell Yeah 1.0 doesn't have built-in authentication,
	but the SSH protocol still requires this hoop-jumping. */
	if (!AcceptAuth(session)) goto done;
	
	// Another couple rounds of "accepting"
	ssh_channel chan = AcceptChannel(session);
	if (!chan) goto done;
	
	if (!AcceptPtyAndShell(session)) {
		ssh_channel_close(chan);
		ssh_channel_free(chan);
		printf("Bingo\n");
		goto done;
	}
	
	// Run the program and we're done
	char *args[] = { config.command, NULL };
	ServeProgram(chan, args[0], args);
	ssh_channel_free(chan);
	
	// No matter what happens, it always ends up here.
	done:
	ssh_disconnect(session);
	ssh_free(session);
	return NULL;
}




// -------------------------------------------------------------------
// MAIN ENTRY POINT
// -------------------------------------------------------------------

int main() {
	// Read the config file
	Log("main: Called");
	if (!ReadConfigFile(&config)) return 1;
	Log("main: config file read");
	
	// Prevent SIGPIPE from killing the server on broken writes
	if (!KeepServerRunning()) return 1;
	Log("main: SIGPIPE signal handled");
	
	// Set up the SSH config object pointer
	sshbind = SetUpSSHConfig(&config);
	if (!sshbind) return 1;
	
	// Start listening for incoming connections
	int rc = ssh_bind_listen(sshbind);
	if (rc < 0) {
		LogLibraryError("Error listening", ssh_get_error(sshbind));
		ssh_bind_free(sshbind);
		return 1;
	}
	
	// Now, on a loop...
	while (true) {
		// Wait for an incoming connection
		ssh_session session = ssh_new();
		if (!session) {
			LogLibraryError("main: ssh_new failed", 
				ssh_get_error(sshbind));
			continue;
		}
		
		// "Accept it"
		if (ssh_bind_accept(sshbind, session) == SSH_ERROR) {
			ssh_free(session);
			LogLibraryError("main: ssh_bind_accept failed", 
				ssh_get_error(sshbind));
			continue;
		}
		
		// Start a new thread for the user's session
		pthread_t thread;
		if (pthread_create(&thread, NULL, SessionThread, session)) {
			ssh_free(session);
			LogLibraryError("main: pthread_create failed", 
				ssh_get_error(sshbind));
			continue;
		}
		if (pthread_detach(thread)) {
			LogLibraryError("main: pthread_detach failed", 
				ssh_get_error(sshbind));
		}
	}
	
	// And we're done
	ssh_bind_free(sshbind);
	return 0;
}

