#include "malloc.h"
#include "malloc_internal.h"

void free(void *ptr) {
	if (!ptr)
		return;

	pthread_mutex_lock(&g_malloc_mutex);

	t_zone *zone = find_zone_containing(ptr);
	if (!zone) {
		pthread_mutex_unlock(&g_malloc_mutex);
		return;
	}

	/* LARGE zones are freed entirely */
	if (zone->type == ZONE_LARGE) {
		remove_zone(zone);
		pthread_mutex_unlock(&g_malloc_mutex);
		return;
	}

	/* TINY/SMALL: clear the bit in bitmap */
	int slot = ptr_to_slot(zone, ptr);
	if (slot < 0 || !bitmap_is_set(zone, slot)) {
		pthread_mutex_unlock(&g_malloc_mutex);
		return;
	}

	bitmap_clear(zone, slot);
	zone->free_slots++;

	logger("free", ptr, 0);
	pthread_mutex_unlock(&g_malloc_mutex);
}
