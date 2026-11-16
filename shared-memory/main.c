#include <pthread.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <stdio.h>
#include <unistd.h>

struct shared_struct {
	int a;
	pthread_cond_t cond;
	pthread_mutex_t mutex;
};

int main(void) {
	// Processes each get their own virtual address space.
	// Generally speaking, this means they do not share memory
	// by default.
	
	// When a process forks a child, the child inherits a copy
	// of its parent's page table. However, all the pages are marked
	// as copy-on-write.
	
	// However, it is possible to opt in to shared memory
	// between processes.
	//
	// If the processes are closely related (parent/child),
	// then to share memory between them, all you need to
	// know about is mmap() with anonymous mappings.
	// 
	// Anonymous mappings let you map virtual memory to
	// physical pages on the system managed by the kernel
	// that are NOT associated with any files. Anonymous
	// mappings can be shared across processes; 
	//
	// mmap() has a flags parameter; the corresponding argument
	// must include exactly one of three constants:
	// MAP_PRIVATE, MAP_SHARED, MAP_SHARED_WITH_VALIDATION
	// . If the mapping is anonymous, then MAP_PRIVATE means
	// that modifications to the mapped memory region are not
	// shared with other processes. If it's MAP_SHARED, then
	// modifications to the mapped memory region are shared
	// with other processes. Specifically, the way this works,
	// is that shared anonymous mappings have copy-on-write disabled.
	//
	// If the processes are unrelated, then instead,
	// sharing memory between them requires understanding
	// shared memory objects (shm objects), ftruncate(),
	// and mmap() with shared mappings

	struct shared_struct* shared_memory = mmap(
		NULL,
		sizeof(struct shared_struct),
		PROT_WRITE | PROT_READ,
		MAP_SHARED | MAP_ANONYMOUS,
		-1,
		0
	);

	shared_memory->a = 0;

	pthread_mutexattr_t mutexattr;
	pthread_mutexattr_init(&mutexattr);
	pthread_mutexattr_setpshared(&mutexattr, PTHREAD_PROCESS_SHARED);
	pthread_mutex_init(&shared_memory->mutex, &mutexattr);
	pthread_mutexattr_destroy(&mutexattr);

	pthread_condattr_t condattr;
	pthread_condattr_init(&condattr);
	pthread_condattr_setpshared(&condattr, PTHREAD_PROCESS_SHARED);
	pthread_cond_init(&shared_memory->cond, &condattr);
	pthread_condattr_destroy(&condattr);

	pid_t fork_result = fork();

	if (fork_result == 0) {
		// Child
		pthread_mutex_lock(&shared_memory->mutex);
		shared_memory->a = 1; // MAP_SHARED disables copy-on-write,
				      // so this does NOT copy the physical
				      // page; the child and parent still
				      // share the same page(s) for this
				      // mapping. The parent observes
				      // this modification.
		pthread_mutex_unlock(&shared_memory->mutex);
		pthread_cond_signal(&shared_memory->cond);
		munmap(shared_memory, sizeof(struct shared_struct));
		return 0;
	} else {
		// parent
		int term_info;
		pthread_mutex_lock(&shared_memory->mutex);
		while (shared_memory->a == 0) {
			pthread_cond_wait(
				&shared_memory->cond,
				&shared_memory->mutex
			);
		}
		printf("%d\n", shared_memory->a); // Prints 1
		pthread_mutex_unlock(&shared_memory->mutex);
		
		waitpid(fork_result, &term_info, 0);
		munmap(shared_memory, sizeof(struct shared_struct));
	}


	// Two process here
}
