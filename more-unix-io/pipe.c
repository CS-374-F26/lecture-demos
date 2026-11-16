#include <unistd.h>
#include <stdio.h>

int main(void) {
	int pipe_fds[2];
	pipe(pipe_fds);

	int pipe2_fds[2];
	pipe(pipe2_fds);

	pid_t fork_result = fork();
	
	if (fork_result == 0) {
		close(pipe_fds[0]);
		close(pipe2_fds[1]);
		// Child process.
		// If you write into a pipe, but all FDs for the reading
		// end (across all processes) have been closed, and therefore
		// the reading file DESCRIPTION has been closed, then the
		// write() call will fail and raise SIGPIPE. By default,
		// this will kill the writing process (unless SIGPIPE is caught
		// or ignored).
		write(pipe_fds[1], "A", 1);

		char buffer[1];
		read(pipe2_fds[0], buffer, 1);
		printf("%c\n", buffer[0]);

		close(pipe_fds[1]);
		close(pipe2_fds[0]);
	} else {
		close(pipe_fds[1]);
		close(pipe2_fds[0]);
		// Parent process. 
		// char buffer[1];
		// read(pipe_fds[0], buffer, 1);
		// printf("%c\n", buffer[0]);

		write(pipe2_fds[1], "A", 1);

		close(pipe_fds[0]);
		close(pipe2_fds[1]);

	}

	// Pipes are an IPC mechanism (interprocess communication).
	
	// If you call read() on a pipe, normally it will hang
	// until data is available in the pipe to be read.
	// However, if the pipe's writing file DESCRIPTION is destroyed,
	// the next read() call on the pipe in any / every process
	// will return 0 immediately.
	
	// If you call write() on a pipe, it won't block generally speaking.
	// It just writes the bytes into the pipe to eventually be consumed
	// by some reader. However, if at the moment write() is called
	// on a pipe, the reading file DESCRIPTION does not exist,
	// SIGPIPE is raised in the writing process. By default,
	// processes terminate and write a core dump in response to SIGPIPE.
	// However, SIGPIPE's disposition is configurable. If the process
	// catches SIGPIPE or ignores SIGPIPE, then write() will return -1
	// and set errno to EPIPE.
	
	// The graceful, standard way of terminating IPC between two
	// processes communicating via pipes:
	// 1. When the writer wants to terminate, it closes its end of the
	//    pipe.
	// 2. The reader will eventually call read() and receive
	//    0 as the return value. The reader now knows that the writer
	//    will send no more data. The reader can close its end
	//    of the pipe.
}
