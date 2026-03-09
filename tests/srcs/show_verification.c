/* Comprehensive show_alloc_mem verification */
#include "malloc.h"
#include <string.h>
#include <unistd.h>

int ft_printf(char *string, ...);

void print(const char *s) {
	write(1, s, strlen(s));
}

/* Test 1: Basic show_alloc_mem with all zone types */
void test_basic_show(void) {
	ft_printf("=== Test 1: Basic show_alloc_mem ===\n\n");
	
	void *tiny1 = malloc(42);
	void *tiny2 = malloc(84);
	void *small1 = malloc(512);
	void *small2 = malloc(1000);
	void *large1 = malloc(10000);
	void *large2 = malloc(100000);
	
	ft_printf("Expected output:\n");
	ft_printf("  - TINY zone with 2 allocations (42 and 84 bytes)\n");
	ft_printf("  - SMALL zone with 2 allocations (512 and 1000 bytes)\n");
	ft_printf("  - LARGE zones with individual allocations (10000 and 100000 bytes)\n\n");
	
	ft_printf("Actual output:\n");
	show_alloc_mem();
	
	free(tiny1);
	free(tiny2);
	free(small1);
	free(small2);
	free(large1);
	free(large2);
	
	ft_printf("\n");
}

/* Test 2: Empty state (no allocations) */
void test_empty_show(void) {
	ft_printf("=== Test 2: Empty state (no active allocations) ===\n\n");
	
	void *ptr1 = malloc(100);
	void *ptr2 = malloc(500);
	void *ptr3 = malloc(5000);
	
	free(ptr1);
	free(ptr2);
	free(ptr3);
	
	ft_printf("After allocating and freeing all, show_alloc_mem should show:\n");
	ft_printf("  - Empty zones OR zones with no active allocations\n\n");
	
	show_alloc_mem();
	ft_printf("\n");
}

/* Test 3: Many allocations in same zone */
void test_many_same_zone(void) {
	ft_printf("=== Test 3: Many allocations in TINY zone ===\n\n");
	
	void *ptrs[10];
	for (int i = 0; i < 10; i++) {
		ptrs[i] = malloc(50 + i);
	}
	
	ft_printf("Should show TINY zone with 10 allocations:\n\n");
	show_alloc_mem();
	
	for (int i = 0; i < 10; i++) {
		free(ptrs[i]);
	}
	ft_printf("\n");
}

/* Test 4: Fragmented allocations (some freed) */
void test_fragmented_show(void) {
	ft_printf("=== Test 4: Fragmented allocations ===\n\n");
	
	void *ptr1 = malloc(100);
	void *ptr2 = malloc(200);
	void *ptr3 = malloc(300);
	void *ptr4 = malloc(400);
	void *ptr5 = malloc(500);
	
	/* Free some allocations to create fragmentation */
	free(ptr2);
	free(ptr4);
	
	ft_printf("After freeing some allocations (ptr2, ptr4):\n");
	ft_printf("Should show remaining: 100, 300, 500 bytes\n\n");
	
	show_alloc_mem();
	
	free(ptr1);
	free(ptr3);
	free(ptr5);
	ft_printf("\n");
}

/* Test 5: Address ordering verification */
void test_address_ordering(void) {
	ft_printf("=== Test 5: Address ordering verification ===\n\n");
	
	void *large1 = malloc(50000);
	void *large2 = malloc(60000);
	void *large3 = malloc(70000);
	
	ft_printf("Addresses should be displayed in increasing order:\n");
	ft_printf("  ptr1: %p\n", large1);
	ft_printf("  ptr2: %p\n", large2);
	ft_printf("  ptr3: %p\n", large3);
	ft_printf("\nshow_alloc_mem output:\n");
	
	show_alloc_mem();
	
	free(large1);
	free(large2);
	free(large3);
	ft_printf("\n");
}

/* Test 6: Size accuracy verification */
void test_size_accuracy(void) {
	ft_printf("=== Test 6: Size accuracy ===\n\n");
	
	void *ptr1 = malloc(42);
	void *ptr2 = malloc(1337);
	void *ptr3 = malloc(12345);
	
	ft_printf("Allocated sizes: 42, 1337, 12345 bytes\n");
	ft_printf("show_alloc_mem should display exact ranges:\n\n");
	
	show_alloc_mem();
	
	free(ptr1);
	free(ptr2);
	free(ptr3);
	ft_printf("\n");
}

/* Test 7: Extended display (if implemented) */
void test_extended_display(void) {
	ft_printf("=== Test 7: Extended display (show_alloc_mem_ex) ===\n\n");
	
	void *tiny = malloc(64);
	void *small = malloc(512);
	void *large = malloc(10000);
	
	ft_printf("Testing show_alloc_mem_ex() if available...\n\n");
	
	#ifdef BONUS
	show_alloc_mem_ex();
	#else
	ft_printf("show_alloc_mem_ex() not available (bonus feature)\n");
	show_alloc_mem();
	#endif
	
	free(tiny);
	free(small);
	free(large);
	ft_printf("\n");
}

/* Test 8: Total size calculation */
void test_total_calculation(void) {
	ft_printf("=== Test 8: Total size calculation ===\n\n");
	
	void *ptr1 = malloc(1000);
	void *ptr2 = malloc(2000);
	void *ptr3 = malloc(3000);
	
	ft_printf("Allocated: 1000 + 2000 + 3000 = 6000 bytes\n");
	ft_printf("Total shown should be close to 6000 (accounting for alignment/overhead):\n\n");
	
	show_alloc_mem();
	
	free(ptr1);
	free(ptr2);
	free(ptr3);
	ft_printf("\n");
}

int main(void) {
	ft_printf("\n╔════════════════════════════════════════════════════════════╗\n");
	ft_printf("║          show_alloc_mem() VERIFICATION TESTS               ║\n");
	ft_printf("╚════════════════════════════════════════════════════════════╝\n\n");
	
	test_basic_show();
	test_empty_show();
	test_many_same_zone();
	test_fragmented_show();
	test_address_ordering();
	test_size_accuracy();
	test_extended_display();
	test_total_calculation();
	
	ft_printf("╔════════════════════════════════════════════════════════════╗\n");
	ft_printf("║  All show_alloc_mem tests completed                        ║\n");
	ft_printf("║  Manually verify:                                          ║\n");
	ft_printf("║    - Addresses in increasing order                         ║\n");
	ft_printf("║    - Correct zone categorization (TINY/SMALL/LARGE)        ║\n");
	ft_printf("║    - Accurate byte ranges and totals                       ║\n");
	ft_printf("╚════════════════════════════════════════════════════════════╝\n");
	
	return 0;
}
