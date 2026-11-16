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
	int fd = open("my-pipe", O_WRONLY);
	int write_result = write(fd, "A", 1);
	close(fd);
}
