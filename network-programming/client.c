#include <string.h>
#include <sys/types.h>
#include <netdb.h>
#include <sys/socket.h> // Provides BSD sockets and functions for configuring
			// them
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <unistd.h>


int main(void) {
	// 1. Create a socket
	// 2. (Possibly) get the address information of the server
	// 	(maybe you know the server's hostname, like google.com,
	// 	but you don't know its IP address. getaddrinfo() accepts
	// 	the hostname and port number, and gives you the server's
	// 	IP address. It does this via a DNS query).
	// 3. connect() to the server
	// 4. (Possibly) free the address info, if it was retrieved via
	// 	getaddrinfo(), via freeaddrinfo()
	// 5. So long as connect() succeeded, you can now communicate with
	//      the server via the socket.
	int socket_fd = socket(AF_INET6, SOCK_STREAM, 0);

	struct addrinfo hints = {0};
	hints.ai_family = AF_INET6;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_protocol = 0;

	struct addrinfo* linked_list = NULL;
		
	int getaddrinfo_result = getaddrinfo(
		"localhost",
		"56127",
		&hints,
		&linked_list
	);

	if (getaddrinfo_result != 0) {
		fprintf(stderr, "Error on getaddrinfo()\n");
		return 1;
	}

	// Iterate through the linked list of addrinfo structures,
	// trying to connect to each address in the list, until
	// one succeeds (or all fail)
	struct addrinfo* itr = linked_list;
	int connect_result = -1;
	while (itr) {
		// Try to connect to the address whose information is
		// stored in the addrinfo structure that the itr currently
		// points to.

		// An addrinfo structure has two fields of interest that
		// can be passed to the connect() function to easily try
		// to connect to the server:
		// 1. ai_addr
		// 2. ai_addrlen
		
		connect_result = connect(
			socket_fd, 
			itr->ai_addr,
			itr->ai_addrlen
		);

		if (connect_result == 0) {
			// Success. Stop trying to connect to other
			// addresses.
			break;
		}

		// Failed to connect. Traverse our iterator by one step
		itr = itr->ai_next;
	}

	// At this point, we should free the linked list.
	if (linked_list) {
		freeaddrinfo(linked_list);
		linked_list = NULL;
	}

	if (connect_result != 0) {
		// Failed to connect to all addresses in the linked list.
		fprintf(stderr, "Failed to connect to server\n");
		return 1;
	}

	// If we make it this far, we have successfully established a
	// connection with the server.
	
	// We can now communicate with the server.
	
	// Once your communication sockets are all prepared, you can simply
	// use read() and write() on the socket fds. Any bytes written into
	// one peer's socket and be read from the other peer's socket, and
	// vice versa. Sockets, generally, are bidirectional.
	
	// However, there are also two functions, namely send() and recv(),
	// that are analogous to write() and read, resp, but specifically
	// for sockets. They have the exact same interfaces as write() and
	// read(), except they also each take a fourth flags argument.
	// If you pass zero for the fourth argument, these functions behave
	// exactly like write() and read(). send() and recv(), importantly,
	// can ONLY be used on sockets.
	//
	// The fourth argument (flags) can be used to configure details about
	// the read / write. For example, you can supply O_NONBLOCK to the
	// fourth argument of recv(), and that will make it non-blocking.
	//
	// For this class, you probably won't need to pass any flags to the
	// fourth argument to send() or recv(), so you can just use write()
	// and read() if you'd prefer.
	
	write(socket_fd, "Hello\n", strlen("Hello\n"));
	write(socket_fd, "Goodbye\n", strlen("Goodbye\n"));

	char buffer[1024] = {0};
	read(socket_fd, buffer, 1023);

	// In order to know when you have finished receiving the message
	// being sent to you, there must be some consistent specification
	// in the application-layer protocol that indicates this.
	// The two main strategies:
	// 1. Send the message length before the message itself
	// 2. Terminate every message with a special, out-of-band, dedicated
	// 	termination byte sequence. For assignment 5, this is your
	// 	strategy, and the terminating byte sequence is always \n.

	printf("%s\n", buffer);

	// It is possible to use fdopen() to convert a socket fd into a
	// FILE*. You can then use utilities like fprintf() and getline()
	// directly on your socket. However, if you choose to do this,
	// you must be careful. Each FILE* gets its own stdio buffer.
	// These buffers are not async-safe. In particular, you definitely
	// cannot read (e.g., getline()) from a FILE* and write (e.g., fprintf())
	// to it at the same time. The standard solution is to use dup()
	// to duplicate the socket fd. Then you call fdopen() on each of the
	// two socket fds. For one of them, you pass "w" as the mode, for the
	// other you pass "r".
	
	// We still have to cover graceful connection termination for the
	// purposes of the assignment 5 extra credit. We will cover it
	// next Monday. It involves shutdown().
	
	// If two processes are communicating via two pipes (bidirectional),
	// recall: the way to terminate the connection gracefully is:
	// In the process that wants to terminate, send any remaining data
	// that needs to be sent, then close the writing end of their writing
	// pipe. The other process's subsequent read() calls will return 0.
	// The other process detects this, sends its last remaining data to
	// be sent, then closes its writing end of its writing pipe.
	// The first process should call read() until it returns 0.
	// Both processes can now close their reading ends of their reading
	// pipes, then terminate.
	//
	// If you naively try to translate this procedure to socket programming
	// via close(), things do not work. You need to be able to shut down
	// one direction of communication at a time.
	//
	// This is possible, however, with the shutdown() function.
	//
	// To cleanly terminate socket connections:
	//
	// 1. Process A sends any last-minute data that it needs to send
	// 2. Process A calls shutdown(comm_sock, SHUT_WR)
	// 3. Process B detects a return value of 0 in a read() or recv()
	//      call
	// 4. Process B sends any last-minute data that it needs to send
	// 5. Process A reads until read() or recv() returns 0
	// 6. Both processes close() their sockets
}
