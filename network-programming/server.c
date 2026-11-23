#include <string.h>
#include <sys/socket.h> // Provides BSD sockets and functions for configuring
			// them
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <unistd.h>


int main(void) {

	// A TCP server needs to do the following:
	// 1. Create a listening socket. This is the socket on
	//     which the server listens / waits for new connection
	//     requests.
	// 2. Bind the listening socket to a specific network interface
	//    (via its IP address) and TCP port number. Or, you can
	//    in fact bind a listening socket to any/all network interfaces
	//    on the device. The port number is the TCP server's local
	//    port number. A listening socket only has one port number;
	//    it's the local port number. The local port number is
	//    chosen by you.
	// 3. You then configure the listening socket to listen.
	// 4. You then call accept(). This will wait until a connection
	//    request has been received and enqueued in the listening
	//    socket's backlog. It will then accept the next request
	//    in the backlog, creating a NEW BSD SOCKET dedicated to
	//    that connection. I'll refer to this socket as a
	//    communication socket.
	// 5. The server can begin read()'ing and write()'ing from
	//    / to the communication socket.
	
	int listening_socket_fd = socket(AF_INET6, SOCK_STREAM, 0);

	// Create sockaddr_in6 structure and initialize all its
	// fields to zero.
	struct sockaddr_in6 bind_address = {0};
	bind_address.sin6_family = AF_INET6;
	bind_address.sin6_port = htons(56127);
	bind_address.sin6_addr = in6addr_any;

	// Most machines are configured with one or more loopback
	// addresses. For IPv4, the standard loopback address
	// is 127.0.0.1. For IPv6, the standard loopback address
	// is ::1. If a machine is configured with a loopback address,
	// then messages sent to that address will be received by the
	// machine itself.
	//
	// There's also a common loopback hostname: localhost.

	int bind_result = bind(
		listening_socket_fd,
		(struct sockaddr*) &bind_address,
		sizeof(struct sockaddr_in6)
	);

	if (bind_result != 0) {
		fprintf(stderr, "Error: bind()\n");
		return 1;
	}

	// As clients attempt to connect to the server, their
	// requests will be stored in a queue, known as a backlog.
	// The moment the server accepts a request, it's removed
	// from the backlog, and a communication socket is created
	// to represent the connection.
	int listen_result = listen(listening_socket_fd, SOMAXCONN);

	if (listen_result != 0) {
		fprintf(stderr, "Error: listen()\n");
		return 1;
	}

	struct sockaddr_in6 client_addr = {0};
	socklen_t client_addr_len = 0;
	int comm_socket_fd = accept(
		listening_socket_fd,
		(struct sockaddr*) &client_addr,
		&client_addr_len
	);

	if (comm_socket_fd == -1) {
		fprintf(stderr, "Error: accept()\n");
		close(listening_socket_fd);
		return 1;
	}

	// A network interface is a sort of device (physical or virtual)
	// through which the machine can receive data.
	//
	// A TCP port number is a number that is used to help identify
	// a TCP socket, given the network interface. A port number
	// is a 2-byte unsigned integer, so it must be between
	// 0 and 65535. You should use 50000+.
	
	char buffer[1024] = {0};
	read(comm_socket_fd, buffer, 1023);

	printf("%s\n", buffer);

	write(comm_socket_fd, "Hello, to you too!", strlen("Hello, to you too!"));

	close(comm_socket_fd);
	close(listening_socket_fd);
}
