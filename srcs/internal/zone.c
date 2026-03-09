#include "malloc_internal.h"

/* Get the fixed slot size for a zone type */
size_t get_slot_size(zone_type_t type) {
	if (type == ZONE_TINY)
		return TINY_SLOT_SIZE;
	if (type == ZONE_SMALL)
		return SMALL_SLOT_SIZE;
	return 0;
}

/* Calculate total zone size needed (page-aligned) */
static size_t calc_zone_size(zone_type_t type, size_t alloc_size) {
	if (type == ZONE_LARGE)
		return ALIGN(ZONE_HEADER_SIZE + alloc_size);
	return (type == ZONE_TINY) ? TINY_ZONE_SIZE : SMALL_ZONE_SIZE;
}

/* Create and initialize a new memory zone via mmap */
t_zone *create_zone(zone_type_t type, size_t alloc_size) {
	size_t zone_size = calc_zone_size(type, alloc_size);
	size_t page_size = PAGE_SIZE;
	zone_size = ((zone_size + page_size - 1) / page_size) * page_size;

	void *mem = mmap(NULL, zone_size, PROT_READ | PROT_WRITE,
	                 MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (mem == MAP_FAILED)
		return NULL;

	t_zone *zone = (t_zone *)mem;
	zone->next = NULL;
	zone->type = type;
	zone->total_size = zone_size;

	if (type == ZONE_LARGE) {
		zone->slot_size = alloc_size;
		zone->slot_count = 1;
		zone->free_slots = 0;
		zone->data_start = (char *)zone + ZONE_HEADER_SIZE;
	} else {
		zone->slot_size = get_slot_size(type);
		size_t bitmap_words = BITMAP_WORDS(MIN_ALLOC_PER_ZONE);
		zone->data_start =
		  (char *)zone + ZONE_HEADER_SIZE + bitmap_words * sizeof(uint64_t);
		zone->data_start = (void *)ALIGN((size_t)zone->data_start);
		size_t data_space = zone_size - ((char *)zone->data_start - (char *)zone);
		zone->slot_count = data_space / zone->slot_size;
		zone->free_slots = zone->slot_count;
		for (size_t i = 0; i < bitmap_words; i++)
			zone->bitmap[i] = 0;
	}

	zone->next = g_zones;
	g_zones = zone;
	return zone;
}

/* Find an existing zone of given type with available slots */
t_zone *find_zone_for_alloc(zone_type_t type) {
	t_zone *zone = g_zones;
	while (zone) {
		if (zone->type == type && zone->free_slots > 0)
			return zone;
		zone = zone->next;
	}
	return NULL;
}

/* Find the zone that contains a given pointer */
t_zone *find_zone_containing(void *ptr) {
	t_zone *zone = g_zones;
	while (zone) {
		void *start = zone->data_start;
		void *end = (char *)zone + zone->total_size;
		if (ptr >= start && ptr < end)
			return zone;
		zone = zone->next;
	}
	return NULL;
}

/* Remove a zone from global list and unmap it */
void remove_zone(t_zone *zone) {
	if (!zone)
		return;
	if (g_zones == zone) {
		g_zones = zone->next;
	} else {
		t_zone *prev = g_zones;
		while (prev && prev->next != zone)
			prev = prev->next;
		if (prev)
			prev->next = zone->next;
	}
	munmap(zone, zone->total_size);
}

/* Find first free slot in bitmap - O(1) average case */
int bitmap_find_free(t_zone *zone) {
	size_t words = BITMAP_WORDS(zone->slot_count);
	for (size_t i = 0; i < words; i++) {
		if (zone->bitmap[i] != ~0ULL) {
			uint64_t word = zone->bitmap[i];
			for (int bit = 0; bit < 64; bit++) {
				int slot = i * 64 + bit;
				if (slot >= (int)zone->slot_count)
					return -1;
				if (!(word & (1ULL << bit)))
					return slot;
			}
		}
	}
	return -1;
}

/* Mark a slot as allocated in the bitmap */
void bitmap_set(t_zone *zone, int slot) {
	zone->bitmap[slot / 64] |= (1ULL << (slot % 64));
}

/* Mark a slot as free in the bitmap */
void bitmap_clear(t_zone *zone, int slot) {
	zone->bitmap[slot / 64] &= ~(1ULL << (slot % 64));
}

/* Check if a slot is currently allocated */
t_bool bitmap_is_set(t_zone *zone, int slot) {
	return (zone->bitmap[slot / 64] & (1ULL << (slot % 64))) != 0;
}

/* Convert slot number to memory address */
void *slot_to_ptr(t_zone *zone, int slot) {
	return (char *)zone->data_start + (slot * zone->slot_size);
}

/* Convert pointer to slot number - validates alignment */
int ptr_to_slot(t_zone *zone, void *ptr) {
	if (ptr < zone->data_start)
		return -1;
	size_t offset = (char *)ptr - (char *)zone->data_start;
	if (offset % zone->slot_size != 0)
		return -1;
	int slot = offset / zone->slot_size;
	if (slot < 0 || (size_t)slot >= zone->slot_count)
		return -1;
	return slot;
}

/* Validate that a pointer is a valid allocated slot */
t_bool is_valid_ptr(t_zone *zone, void *ptr) {
	int slot = ptr_to_slot(zone, ptr);
	if (slot < 0)
		return FALSE;
	return bitmap_is_set(zone, slot);
}
