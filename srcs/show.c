#include "malloc.h"
#include "malloc_internal.h"

void show_alloc_mem(void) {
	pthread_mutex_lock(&g_malloc_mutex);
	print_mem();
	pthread_mutex_unlock(&g_malloc_mutex);
}

void show_alloc_mem_ex(void) {
	pthread_mutex_lock(&g_malloc_mutex);

	if (!g_zones) {
		ft_putstr("\n===== NO MEMORY ALLOCATIONS =====\n", 1);
		pthread_mutex_unlock(&g_malloc_mutex);
		return;
	}

	size_t total_bytes = 0, total_zones = 0, total_used = 0, total_free = 0,
	       total_blocks = 0, total_free_blocks = 0, total_max_free_blocks = 0;
	t_zone *zone = g_zones;

	ft_putstr("\n===== MEMORY BLOCK DETAIL =====\n", 1);
	while (zone) {
		++total_zones;
		total_bytes += zone->total_size;

		t_block *block = zone->blocks;
		ft_putstr("Zone at ", 1);
		ft_putaddr(zone, 1);
		ft_putstr(" (", 1);
		if (zone->type == ZONE_TINY)
			ft_putstr("TINY", 1);
		else if (zone->type == ZONE_SMALL)
			ft_putstr("SMALL", 1);
		else
			ft_putstr("LARGE", 1);
		ft_putstr("): blocks at ", 1);
		ft_putaddr(zone->blocks, 1);
		ft_putstr("\n", 1);
		while (block) {
			++total_blocks;
			if (block->is_free) {
				total_free += block->size;
				++total_free_blocks;
				if (block->size > total_max_free_blocks)
					total_max_free_blocks = block->size;
			} else {
				size_t dump_size = block->size < 64 ? block->size : 64;

				total_used += block->size;
				ft_putstr("Block at ", 1);
				ft_putaddr(block, 1);
				ft_putstr(":\n", 1);
				ft_putstr("  Size: ", 1);
				ft_putnbr(block->size, 10, "0123456789", 1);
				ft_putstr(" bytes\n", 1);
				ft_putstr("  Magic: 0x", 1);
				ft_putnbr(block->magic, 16, "0123456789ABCDEF", 1);
				ft_putstr("\n", 1);
				ft_putstr("  Data preview:\n", 1);
				print_hex_dump(&(block->padding), dump_size);
				ft_putstr("\n", 1);
			}
			block = block->next;
		}
		zone = zone->next;
	}

	ft_putstr("\n===== MEMORY ALLOCATION STATISTICS =====\n", 1);
	ft_putstr("Total zones: ", 1);
	ft_putnbr(total_zones, 10, "0123456789", 1);
	ft_putstr("\nTotal memory: ", 1);
	ft_putnbr(total_bytes, 10, "0123456789", 1);
	ft_putstr(" bytes\n", 1);
	ft_putstr("Memory usage: ", 1);
	ft_putnbr(total_used, 10, "0123456789", 1);
	ft_putstr(" bytes used, ", 1);
	ft_putnbr(total_free, 10, "0123456789", 1);
	ft_putstr(" bytes free\n", 1);
	if (total_bytes > 0) {
		ft_putstr("Usage ratio: ", 1);
		ft_putnbr((total_used * 100) / total_bytes, 10, "0123456789", 1);
		ft_putstr("% used, ", 1);
		ft_putnbr((total_free * 100) / total_bytes, 10, "0123456789", 1);
		ft_putstr("% free\n", 1);
	}

	ft_putstr("\n===== MEMORY FRAGMENTATION STATISTICS =====\n", 1);
	ft_putstr("Fragmentation metrics:\n", 1);
	ft_putstr("  Total blocks: ", 1);
	ft_putnbr(total_blocks, 10, "0123456789", 1);
	ft_putstr("\n  Free blocks: ", 1);
	ft_putnbr(total_free_blocks, 10, "0123456789", 1);
	ft_putstr("\n  Fragmentation: ", 1);
	if (total_blocks > 0) {
		ft_putnbr((total_free_blocks * 100) / total_blocks, 10, "0123456789", 1);
		ft_putstr("%\n", 1);
	}
	ft_putstr("  Largest free block: ", 1);
	ft_putnbr(total_max_free_blocks, 10, "0123456789", 1);
	ft_putstr(" bytes\n", 1);

	print_mem();

	pthread_mutex_unlock(&g_malloc_mutex);
}
