#include <fcntl.h> // Provides open(), but also fcntl()
#include <unistd.h>
#include <stdio.h>
#include <sys/errno.h>
#include <sys/select.h>

int main(void) {
	// read(), recv(), write(), send() are all simplex, blocking I/O
	// functions. They only work on one file descriptor at a time.
	//
	// read() and recv() will block (freeze / pause / wait) until data
	// is available. At least, this is what they usually do by default.
	//
	// write() and send() can also block, if the underlying outgoing
	// kernel buffer is full.
	
	// Suppose you want to write an application that can read from many
	// sockets concurrently. This application will need to be able to
	// wait until it receives data from ANY ONE of its remote peers.
	//
	// Solutions:
	// 1. Create a thread for each file descriptor (for each socket).
	//      This has overhead.
	// 2. Use multiplexing I/O instead of blocking, simplex I/O
	//
	
	// Multiplexing means, loosely, combining many things into one.
	//
	// There are various multiplexing I/O mechanisms in Linux:
	// 1. select()  ---- don't use this
	// 2. poll()  ---- use this instead
	// 3. The epoll API (this lets you squeeze out a bit more performance
	// 	compared to poll())
	// 4. The Linux io_uring API. Lets you get even more performance than
	// 	the epoll API would support, usually.
	
	// In a moment, I'm going to explain select(). But first, I need to
	// explain how to configure a file description to be nonblocking:
	
	int pipe_fds[2];
	pipe(pipe_fds);

	// Make our reading description for our pipe nonblocking
	
	int flags = fcntl(pipe_fds[0], F_GETFL, 0);
	flags |= O_NONBLOCK;
	fcntl(pipe_fds[0], F_SETFL, flags);
	

	char buffer[256];
	int bytes_read = read(pipe_fds[0], buffer, 256);
	int old_errno = errno;
	printf("%d\n", old_errno);
	printf("%d\n", EAGAIN);
	printf("%d\n", EWOULDBLOCK);
	printf("%d\n", bytes_read);

	// select() lets you wait until one or more file descriptors within
	// an fd_set is ready for reading, writing, or has a special
	// exception that occurs.
	/*
	fd_set reading_fds;
	FD_ZERO(&reading_fds);
	FD_SET(pipe_fds[0], &reading_fds);
	FD_SET(STDIN_FILENO, &reading_fds);
	*/

	struct pollfd pollfds[2];
	pollfds[0].fd = pipe_fds[0];
	pollfds[0].events = POLLIN;
	pollfds[1].fd = STDIN_FILENO;
	pollfds[1].events = POLLIN;

	pid_t fork_result = fork();
	if (fork_result == 0) {
		// Child
		sleep(5);
		write(pipe_fds[1], "A", 1);
		return 0;
	} else {
		close(pipe_fds[1]);
		// Blocks until data is available to be read from one of the reading
		// fds, or it is possible to write to one of the writing fds, or
		// a special exception occurs on one of the exception fds

		// poll() has a very similar interface to select, but it's
		// arguably easier to use, and also more efficient, and
		// also has fewer constraints.
		// select(pipe_fds[0] + 1, &reading_fds, NULL, NULL, NULL);
		poll(pollfds, 2, -1);
		
		// Data is now available to be read from one of the monitored
		// reading fds.
		if ((pollfds[0].revents & POLLIN) != 0) {
			// Data is available in the pipe. We can read it
			// until exhausted.
			int data_available = 1;
			while (data_available) {
				char buffer[256] = {0};
				int bytes_read = read(pipe_fds[0], buffer, 255);
				if (bytes_read == -1 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
					data_available = 0;
				} else {
					printf("%s\n", buffer);
				}
			}
		}

		if ((pollfds[0].revents & POLLHUP) != 0) {
			// The writing fd was closed, e.g., because the child
			// process died.
		}

		// To be rigorous, you should always check for POLLHUP, POLLERR,
		// and POLLNVAL, because they're always monitored implicitly.
	}
}
