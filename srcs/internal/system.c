#include "malloc_internal.h"

/* Initialize malloc system - called once on first allocation */
void init_malloc_system(void) {
	static t_bool initialized = FALSE;
	if (!initialized) {
		pthread_mutex_init(&g_malloc_mutex, NULL);
		initialized = TRUE;
	}
}

/* Get maximum allocation size based on system limits */
size_t get_max_allocation_size(void) {
	static size_t cached_max_size = 0;
	if (cached_max_size == 0) {
		struct rlimit rl;
		if (getrlimit(RLIMIT_DATA, &rl) == 0)
			cached_max_size = rl.rlim_cur / 2;
		else
			cached_max_size = (1UL << 30);
	}
	return cached_max_size;
}
