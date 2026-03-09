#include "malloc.h"
#include "malloc_internal.h"

t_zone *g_zones = NULL;
pthread_mutex_t g_malloc_mutex = PTHREAD_MUTEX_INITIALIZER;

/* Allocate memory in TINY or SMALL zone using bitmap */
static void *alloc_tiny_small(size_t size) {
	zone_type_t type = GET_ZONE_TYPE(size);
	t_zone *zone = find_zone_for_alloc(type);

	if (!zone)
		zone = create_zone(type, size);
	if (!zone)
		return NULL;

	int slot = bitmap_find_free(zone);
	if (slot < 0)
		return NULL;

	bitmap_set(zone, slot);
	zone->free_slots--;
	return slot_to_ptr(zone, slot);
}

/* Allocate memory for LARGE allocation (one zone = one alloc) */
static void *alloc_large(size_t size) {
	t_zone *zone = create_zone(ZONE_LARGE, size);
	if (!zone)
		return NULL;
	return zone->data_start;
}

void *malloc(size_t size) {
	void *result;

	if (size == 0)
		size = 1;
	if (size > SIZE_MAX - PAGE_SIZE)
		return NULL;

	init_malloc_system();
	pthread_mutex_lock(&g_malloc_mutex);

	if (size > get_max_allocation_size()) {
		pthread_mutex_unlock(&g_malloc_mutex);
		return NULL;
	}

	if (size <= SMALL_MAX_SIZE)
		result = alloc_tiny_small(size);
	else
		result = alloc_large(size);

	logger("malloc", result, size);
	pthread_mutex_unlock(&g_malloc_mutex);
	return result;
}
