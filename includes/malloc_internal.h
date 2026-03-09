#ifndef FT_MALLOC_INTERNAL_H
#define FT_MALLOC_INTERNAL_H

#define _GNU_SOURCE

#include "bool.h"
#include <limits.h>
#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <unistd.h>

/* Debug mode - set to 1 to enable allocation logging */
#ifndef DEBUG_MALLOC
#define DEBUG_MALLOC 0
#endif

/* Memory alignment - all allocations are 16-byte aligned */
#define MALLOC_ALIGNMENT 16
/* Align size up to MALLOC_ALIGNMENT boundary */
#define ALIGN(size) (((size) + (MALLOC_ALIGNMENT - 1)) & ~(MALLOC_ALIGNMENT - 1))
/* System page size - used for zone size calculations */
#define PAGE_SIZE ((size_t)sysconf(_SC_PAGESIZE))

/* Size thresholds for zone types */
#define TINY_MAX_SIZE 128     /* Allocations <= 128 bytes go in TINY zones */
#define SMALL_MAX_SIZE 1024   /* Allocations <= 1024 bytes go in SMALL zones */
#define MIN_ALLOC_PER_ZONE 128 /* Minimum number of slots per pre-allocated zone */

/* Slot sizes - fixed size for each zone type */
#define TINY_SLOT_SIZE ALIGN(TINY_MAX_SIZE)   /* 128 bytes per TINY slot */
#define SMALL_SLOT_SIZE ALIGN(SMALL_MAX_SIZE) /* 1024 bytes per SMALL slot */

/* Bitmap configuration - uses uint64_t (64 bits per word) */
#define BITMAP_BITS 64
/* Calculate number of 64-bit words needed for N slots */
#define BITMAP_WORDS(slots) (((slots) + BITMAP_BITS - 1) / BITMAP_BITS)

/* Zone size calculations - includes header + bitmap + data slots */
#define ZONE_HEADER_SIZE ALIGN(sizeof(t_zone))
/* TINY zone: header + bitmap + 128 slots of 128 bytes each */
#define TINY_ZONE_SIZE                                                         \
	ALIGN(ZONE_HEADER_SIZE + BITMAP_WORDS(MIN_ALLOC_PER_ZONE) * 8 +               \
	      MIN_ALLOC_PER_ZONE * TINY_SLOT_SIZE)
/* SMALL zone: header + bitmap + 128 slots of 1024 bytes each */
#define SMALL_ZONE_SIZE                                                        \
	ALIGN(ZONE_HEADER_SIZE + BITMAP_WORDS(MIN_ALLOC_PER_ZONE) * 8 +               \
	      MIN_ALLOC_PER_ZONE * SMALL_SLOT_SIZE)

/* Determine zone type based on allocation size */
#define GET_ZONE_TYPE(size)                                                    \
	((size) <= TINY_MAX_SIZE    ? ZONE_TINY                                      \
	 : (size) <= SMALL_MAX_SIZE ? ZONE_SMALL                                     \
	                            : ZONE_LARGE)

/* Zone types */
typedef enum { ZONE_TINY, ZONE_SMALL, ZONE_LARGE } zone_type_t;

/*
 * Zone structure - manages a memory region with bitmap allocation
 * 
 * For TINY/SMALL zones:
 *   - Uses a bitmap to track which slots are allocated (1) or free (0)
 *   - Each bit in the bitmap represents one fixed-size slot
 *   - Provides O(1) allocation/deallocation
 *   - Zero fragmentation (all slots are the same size)
 * 
 * For LARGE zones:
 *   - One zone = one allocation (slot_count = 1)
 *   - Freed immediately with munmap when no longer needed
 */
typedef struct s_zone {
	struct s_zone *next; /* Next zone in global linked list */
	zone_type_t type;    /* ZONE_TINY, ZONE_SMALL, or ZONE_LARGE */
	size_t total_size;   /* Total size of this zone (for munmap) */
	size_t slot_size;    /* Size of each slot (128, 1024, or custom for LARGE) */
	size_t slot_count;   /* Number of slots in this zone */
	size_t free_slots;   /* Number of free slots remaining */
	void *data_start;    /* Pointer to start of usable data area */
	uint64_t bitmap[];   /* Flexible array - allocation bitmap (1=used, 0=free) */
} t_zone;

extern t_zone *g_zones;                /* Head of zones linked list */
extern pthread_mutex_t g_malloc_mutex; /* Mutex for thread safety */

void logger(const char *operation, void *ptr, size_t size);

/* Zone management */
t_zone *create_zone(zone_type_t type, size_t alloc_size);
t_zone *find_zone_for_alloc(zone_type_t type);
t_zone *find_zone_containing(void *ptr);
void remove_zone(t_zone *zone);

/* Bitmap operations - O(1) allocation/deallocation */
int bitmap_find_free(t_zone *zone);
void bitmap_set(t_zone *zone, int slot);
void bitmap_clear(t_zone *zone, int slot);
t_bool bitmap_is_set(t_zone *zone, int slot);

/* Slot arithmetic - convert between slot numbers and pointers */
void *slot_to_ptr(t_zone *zone, int slot);
int ptr_to_slot(t_zone *zone, void *ptr);
t_bool is_valid_ptr(t_zone *zone, void *ptr);
size_t get_slot_size(zone_type_t type);

/* System initialization */
void init_malloc_system(void);
size_t get_max_allocation_size(void);

/* Memory utilities - custom implementations to avoid libc */
void *block_memcpy(void *dest, const void *src, size_t n);
void *block_memset(void *s, int c, size_t n);

/* Display utilities */
void ft_putnbr(size_t n, int base, char *charset, int fd);
void ft_putstr(const char *str, int fd);
void ft_putaddr(void *addr, int fd);
void print_mem(void);

#endif
