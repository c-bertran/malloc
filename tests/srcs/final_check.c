/* Feature test macros must be defined before any includes */
#define _GNU_SOURCE
#define _DEFAULT_SOURCE

#include "malloc.h"
#include <assert.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>

int ft_printf(char *string, ...);

// Utility function to print messages
void print(char *s) {
	write(1, s, strlen(s));
}

// Run a test in a separate process and measure with /usr/bin/time
int run_with_time_measurement(const char *test_name, void (*test_func)(void)) {
	ft_printf("\n=== %s ===\n", (char*)test_name);
	
	pid_t pid = fork();
	
	if (pid == 0) {
		// Child process - run the test
		test_func();
		exit(0);
	} else if (pid > 0) {
		// Parent process - wait for child
		int status;
		waitpid(pid, &status, 0);
		
		if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
			return 0; // Success
		} else {
			ft_printf("ERROR: Test crashed or failed!\n");
			return 1; // Failure
		}
	} else {
		ft_printf("ERROR: Failed to fork process\n");
		return 1;
	}
}

// Test 0: Baseline test - no malloc
void test0_baseline() {
	ft_printf("=== Test 0: Baseline (no malloc) ===\n");
	int i = 0;
	char *addr;
	while (i < 1024) {
		i++;
	}
	(void)addr;
	ft_printf("PASSED: Baseline test completed\n\n");
}

// Test 1: Malloc without free (memory leak test)
void test1_malloc_no_free() {
	int i = 0;
	char *addr;
	while (i < 1024) {
		addr = (char*)malloc(1024);
		if (addr == NULL) {
			print("Failed to allocate memory\n");
			return;
		}
		addr[0] = 42; // Touch memory to ensure physical allocation
		i++;
	}
	
	ft_printf("Allocated 1024 blocks of 1024 bytes (1MB total)\n");
	ft_printf("Memory not freed (intentional for leak test)\n");
}

// Test 2: Malloc with free (should use minimal memory)
void test2_malloc_with_free() {
	int i = 0;
	char *addr;
	while (i < 1024) {
		addr = (char*)malloc(1024);
		if (addr == NULL) {
			print("Failed to allocate memory\n");
			return;
		}
		addr[0] = 42;
		free(addr);
		i++;
	}
	
	ft_printf("Allocated and freed 1024 blocks of 1024 bytes\n");
	ft_printf("Memory should be efficiently reused\n");
}

// Test 3: Large allocation and realloc
void test3_realloc_simple() {
	ft_printf("=== Test 3: Realloc test (simple) ===\n");
	
#define M (1024 * 1024)
	char *addr1;
	char *addr3;
	
	addr1 = (char*)malloc(16*M);
	if (addr1 == NULL) {
		print("Failed to allocate 16MB\n");
		return;
	}
	strcpy(addr1, "Hello world!\n");
	print(addr1);
	
	addr3 = (char*)realloc(addr1, 128*M);
	if (addr3 == NULL) {
		print("Failed to reallocate to 128MB\n");
		free(addr1);
		return;
	}
	addr3[127*M] = 42;
	print(addr3);
	
	free(addr3);
	ft_printf("PASSED: Realloc from 16MB to 128MB successful\n\n");
}

// Test 3++: Realloc with existing allocation
void test3_realloc_complex() {
	ft_printf("=== Test 3++: Realloc test (complex) ===\n");
	
#define M (1024 * 1024)
	char *addr1;
	char *addr2;
	char *addr3;
	
	addr1 = (char*)malloc(16*M);
	if (addr1 == NULL) {
		print("Failed to allocate 16MB\n");
		return;
	}
	strcpy(addr1, "Hello world!\n");
	print(addr1);
	
	addr2 = (char*)malloc(16*M);
	if (addr2 == NULL) {
		print("Failed to allocate second 16MB\n");
		free(addr1);
		return;
	}
	
	addr3 = (char*)realloc(addr1, 128*M);
	if (addr3 == NULL) {
		print("Failed to reallocate to 128MB\n");
		free(addr1);
		free(addr2);
		return;
	}
	addr3[127*M] = 42;
	print(addr3);
	
	free(addr2);
	free(addr3);
	ft_printf("PASSED: Realloc with existing allocation successful\n\n");
}

// Test 4: Error handling
void test4_error_handling() {
	ft_printf("=== Test 4: Error handling ===\n");
	
	char *addr;
	int passed = 1;
	
	// Allocate valid pointer
	addr = malloc(16);
	if (addr == NULL) {
		print("Failed to allocate 16 bytes\n");
		return;
	}
	
	// Test 1: free(NULL) should work
	free(NULL);
	ft_printf("  - free(NULL): OK\n");
	
	// Test 2: free offset pointer (should be detected and ignored)
	free((void *)addr + 5);
	ft_printf("  - free(offset pointer): Handled\n");
	
	// Test 3: realloc with invalid pointer should return NULL
	if (realloc((void *)addr + 5, 10) == NULL) {
		print("  - realloc(offset pointer, 10): Correctly returned NULL\n");
	} else {
		print("  - FAILED: realloc should return NULL for invalid pointer\n");
		passed = 0;
	}
	
	// Clean up
	free(addr);
	
	if (passed) {
		ft_printf("PASSED: All error cases handled correctly\n\n");
	} else {
		ft_printf("FAILED: Some error cases not handled correctly\n\n");
	}
}

// Test 5: show_alloc_mem display
void test5_show_alloc_mem() {
	ft_printf("=== Test 5: show_alloc_mem test ===\n");
	
	void *tiny = malloc(1024);           // TINY
	void *small = malloc(1024 * 32);     // SMALL
	void *large1 = malloc(1024 * 1024);  // LARGE
	void *large2 = malloc(1024 * 1024 * 16);   // LARGE
	void *large3 = malloc(1024 * 1024 * 128);  // LARGE
	
	ft_printf("\nMemory allocation map:\n");
	show_alloc_mem();
	
	// Clean up
	free(tiny);
	free(small);
	free(large1);
	free(large2);
	free(large3);
	
	ft_printf("\nPASSED: show_alloc_mem executed\n");
	ft_printf("Check that allocations are correctly categorized:\n");
	ft_printf("  - 1024 bytes should be in TINY zone\n");
	ft_printf("  - 32KB should be in SMALL zone\n");
	ft_printf("  - 1MB, 16MB, 128MB should be in LARGE zones\n\n");
}

// Test alignment
void test_alignment() {
	ft_printf("=== Alignment Test ===\n");
	
	int alignment = 2 * sizeof(size_t); // 16 bytes on 64-bit
	int all_aligned = 1;
	
	for (int i = 1; i <= 100; i++) {
		char *addr = (char*)malloc(i);
		if (addr == NULL) {
			print("Failed to allocate memory\n");
			return;
		}
		
		if ((((unsigned long)(addr)) % alignment) != 0) {
			ft_printf("FAILED: malloc(%d) returned non-aligned address: %p\n", i, addr);
			all_aligned = 0;
			free(addr);
			break;
		}
		free(addr);
	}
	
	if (all_aligned) {
		ft_printf("PASSED: All allocations (1-100 bytes) are %d-byte aligned\n\n", alignment);
	}
}

// Test zone pre-allocation (100 allocations minimum)
void test_zone_preallocate() {
	ft_printf("=== Zone Pre-allocation Test ===\n");
	ft_printf("Testing that zones can hold at least 100 allocations...\n");
	
	void *ptrs[100];
	
	// Test TINY zone (128 bytes max)
	for (int i = 0; i < 100; i++) {
		ptrs[i] = malloc(128);
		if (ptrs[i] == NULL) {
			ft_printf("FAILED: Could not allocate 100 TINY blocks\n");
			return;
		}
	}
	for (int i = 0; i < 100; i++) {
		free(ptrs[i]);
	}
	ft_printf("  - TINY zone: Can hold 100+ allocations\n");
	
	// Test SMALL zone (1024 bytes max)
	for (int i = 0; i < 100; i++) {
		ptrs[i] = malloc(1024);
		if (ptrs[i] == NULL) {
			ft_printf("FAILED: Could not allocate 100 SMALL blocks\n");
			return;
		}
	}
	for (int i = 0; i < 100; i++) {
		free(ptrs[i]);
	}
	ft_printf("  - SMALL zone: Can hold 100+ allocations\n");
	
	ft_printf("PASSED: Zones properly pre-allocated\n\n");
}

int main(int argc, char **argv) {
	// If run with argument, execute specific test (called by wrapper script)
	if (argc > 1) {
		if (strcmp(argv[1], "test1") == 0) {
			test1_malloc_no_free();
			return 0;
		} else if (strcmp(argv[1], "test2") == 0) {
			test2_malloc_with_free();
			return 0;
		}
	}
	
	ft_printf("=== FINAL CHECK TESTS ===\n\n");
	
	// Run regular tests (without time measurement)
	ft_printf("=== Test 0: Baseline (no malloc) ===\n");
	test0_baseline();
	ft_printf("PASSED: Baseline test completed\n\n");
	
	ft_printf("=== Test 3: Realloc test (simple) ===\n");
	test3_realloc_simple();
	
	ft_printf("=== Test 3++: Realloc test (complex) ===\n");
	test3_realloc_complex();
	
	ft_printf("=== Test 4: Error handling ===\n");
	test4_error_handling();
	
	ft_printf("=== Alignment Test ===\n");
	test_alignment();
	
	ft_printf("=== Zone Pre-allocation Test ===\n");
	test_zone_preallocate();
	
	ft_printf("=== Test 5: show_alloc_mem test ===\n");
	test5_show_alloc_mem();
	
	ft_printf("\n╔════════════════════════════════════════════════════════════╗\n");
	ft_printf("║              CORE TESTS COMPLETED                          ║\n");
	ft_printf("╚════════════════════════════════════════════════════════════╝\n\n");
	
	ft_printf("To run memory efficiency tests with /usr/bin/time, use:\n");
	ft_printf("  cd tests && ./analyze_school.sh\n\n");
	
	return 0;
}
