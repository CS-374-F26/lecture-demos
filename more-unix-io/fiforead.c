#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

// Regular pipes are for IPC between related processes.
//
// What if you want to communicate between two unrelated
// processes? You have a couple options:
//
// 1. Sockets
// 2. Named pipes

int main(void) {
	// To create a named pipe:
	// a. In the shell, use the mkfifo command
	// b. In a C program, use the mkfifo() C function
	
	// Once your FIFO / named pipe has been created, you can
	// open it (with open()) for reading in one process, and
	// open it (with open()) for writing in another process,
	// then any bytes written into it by the writer can be read
	// from it by the reader.
	
	// open() on a named pipe will block until the same named
	// pipe is also opened by another process for the inverse
	// communication direction.
	int fd = open("my-pipe", O_RDONLY);
	char byte;
	int read_result = read(fd, &byte, 1);
	printf("%c\n", byte);
	close(fd);
}
