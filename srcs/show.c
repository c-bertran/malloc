#include "malloc.h"
#include "malloc_internal.h"

/* Display memory allocations - required for subject */
void show_alloc_mem(void) {
	pthread_mutex_lock(&g_malloc_mutex);
	print_mem();
	pthread_mutex_unlock(&g_malloc_mutex);
}

/* Extended memory display with zone statistics */
void show_alloc_mem_ex(void) {
	pthread_mutex_lock(&g_malloc_mutex);

	if (!g_zones) {
		ft_putstr("\n===== NO MEMORY ALLOCATIONS =====\n", 1);
		pthread_mutex_unlock(&g_malloc_mutex);
		return;
	}

	size_t total_bytes = 0, total_zones = 0, total_used = 0, total_free = 0;
	t_zone *zone = g_zones;

	ft_putstr("\n===== MEMORY DETAIL =====\n", 1);
	while (zone) {
		++total_zones;
		total_bytes += zone->total_size;

		ft_putstr("Zone at ", 1);
		ft_putaddr(zone, 1);
		ft_putstr(" (", 1);
		if (zone->type == ZONE_TINY)
			ft_putstr("TINY", 1);
		else if (zone->type == ZONE_SMALL)
			ft_putstr("SMALL", 1);
		else
			ft_putstr("LARGE", 1);
		ft_putstr(") slots: ", 1);
		ft_putnbr(zone->slot_count - zone->free_slots, 10, "0123456789", 1);
		ft_putstr("/", 1);
		ft_putnbr(zone->slot_count, 10, "0123456789", 1);
		ft_putstr("\n", 1);

		if (zone->type == ZONE_LARGE) {
			total_used += zone->slot_size;
		} else {
			for (size_t i = 0; i < zone->slot_count; i++) {
				if (bitmap_is_set(zone, i))
					total_used += zone->slot_size;
				else
					total_free += zone->slot_size;
			}
		}
		zone = zone->next;
	}

	ft_putstr("\n===== STATISTICS =====\n", 1);
	ft_putstr("Total zones: ", 1);
	ft_putnbr(total_zones, 10, "0123456789", 1);
	ft_putstr("\nTotal mapped: ", 1);
	ft_putnbr(total_bytes, 10, "0123456789", 1);
	ft_putstr(" bytes\nUsed slots: ", 1);
	ft_putnbr(total_used, 10, "0123456789", 1);
	ft_putstr(" bytes\nFree slots: ", 1);
	ft_putnbr(total_free, 10, "0123456789", 1);
	ft_putstr(" bytes\n", 1);

	print_mem();
	pthread_mutex_unlock(&g_malloc_mutex);
}
