#include "malloc.h"
#include "malloc_internal.h"

void *realloc(void *ptr, size_t size) {
	if (!ptr)
		return malloc(size);

	if (size == 0) {
		free(ptr);
		return NULL;
	}

	pthread_mutex_lock(&g_malloc_mutex);

	t_zone *zone = find_zone_containing(ptr);
	if (!zone) {
		pthread_mutex_unlock(&g_malloc_mutex);
		return NULL;
	}

	/* Validate pointer for TINY/SMALL zones */
	if (zone->type != ZONE_LARGE) {
		int slot = ptr_to_slot(zone, ptr);
		if (slot < 0 || !bitmap_is_set(zone, slot)) {
			pthread_mutex_unlock(&g_malloc_mutex);
			return NULL;
		}
	}

	size_t old_size = zone->slot_size;
	zone_type_t new_type = GET_ZONE_TYPE(size);

	/* If new size fits in same zone type, keep current pointer */
	if (zone->type != ZONE_LARGE && zone->type == new_type) {
		pthread_mutex_unlock(&g_malloc_mutex);
		return ptr;
	}

	pthread_mutex_unlock(&g_malloc_mutex);

	/* Need to allocate new zone - copy and free old */
	void *new_ptr = malloc(size);
	if (!new_ptr)
		return NULL;

	size_t copy_size = (old_size < size) ? old_size : size;
	block_memcpy(new_ptr, ptr, copy_size);
	free(ptr);

	return new_ptr;
}
