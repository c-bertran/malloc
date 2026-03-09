/* Page fault measurement tests */
#define _GNU_SOURCE
#define _DEFAULT_SOURCE

#include "malloc.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <sys/wait.h>

int ft_printf(char *string, ...);

/* Get current page fault count */
long get_page_faults(void) {
	struct rusage usage;
	if (getrusage(RUSAGE_SELF, &usage) != 0)
		return -1;
	return usage.ru_majflt + usage.ru_minflt;
}

/* Print page fault statistics */
void print_pagefault_stats(const char *test_name, long before, long after) {
	long faults = after - before;
	ft_printf("=== %s ===\n", (char*)test_name);
	ft_printf("Page faults: ");
	
	/* Print the number manually since ft_printf might not support %ld */
	char buffer[32];
	int i = 0;
	long n = faults;
	
	if (n == 0) {
		write(1, "0", 1);
	} else {
		if (n < 0) {
			write(1, "-", 1);
			n = -n;
		}
		long tmp = n;
		int digits = 0;
		while (tmp > 0) {
			tmp /= 10;
			digits++;
		}
		buffer[digits] = '\0';
		for (i = digits - 1; i >= 0; i--) {
			buffer[i] = '0' + (n % 10);
			n /= 10;
		}
		write(1, buffer, digits);
	}
	write(1, "\n", 1);
	write(1, "\n", 1);
	
	/* Scoring thresholds (5/5 scoring system) */
	if (strcmp(test_name, "Benchmark 1: malloc no free") == 0) {
		if (faults >= 255 && faults <= 272)
			ft_printf("Score: 5/5 (optimal: 255-272)\n");
		else if (faults >= 240 && faults <= 290)
			ft_printf("Score: 4/5 (good: 240-290)\n");
		else if (faults >= 220 && faults <= 320)
			ft_printf("Score: 3/5 (acceptable: 220-320)\n");
		else if (faults >= 200 && faults <= 350)
			ft_printf("Score: 2/5 (poor: 200-350)\n");
		else {
			ft_printf("Score: 1/5 (needs improvement: ");
			write(1, buffer, strlen(buffer));
			ft_printf(")\n");
		}
	}
	else if (strcmp(test_name, "Benchmark 2: malloc with free") == 0) {
		if (faults >= 70 && faults <= 85)
			ft_printf("Score: 5/5 (optimal: 70-85)\n");
		else if (faults >= 60 && faults <= 100)
			ft_printf("Score: 4/5 (good: 60-100)\n");
		else if (faults >= 50 && faults <= 120)
			ft_printf("Score: 3/5 (acceptable: 50-120)\n");
		else {
			ft_printf("Score: <3/5 (needs improvement: ");
			write(1, buffer, strlen(buffer));
			ft_printf(")\n");
		}
	}
	ft_printf("\n");
}

/* Benchmark 0: Baseline measurement (no malloc calls) */
void benchmark0_baseline(void) {
	long before = get_page_faults();
	
	int i = 0;
	char *addr;
	(void)addr;
	
	while (i < 1024) {
		i++;
	}
	
	long after = get_page_faults();
	print_pagefault_stats("Benchmark 0: baseline", before, after);
}

/* Benchmark 1: 1024 mallocs of 1024 bytes without free */
void benchmark1_malloc_no_free(void) {
	long before = get_page_faults();
	
	int i = 0;
	char *addr;
	
	while (i < 1024) {
		addr = (char*)malloc(1024);
		if (addr == NULL) {
			ft_printf("ERROR: malloc failed at iteration %d\n", i);
			return;
		}
		/* Touch memory to ensure physical allocation */
		addr[0] = 42;
		i++;
	}
	
	long after = get_page_faults();
	print_pagefault_stats("Benchmark 1: malloc no free", before, after);
	
	/* Memory intentionally not freed for measurement accuracy */
}

/* Benchmark 2: 1024 mallocs of 1024 bytes with immediate free */
void benchmark2_malloc_with_free(void) {
	/* In isolated process, measure total PF (includes init overhead) */
	int i = 0;
	char *addr;
	
	while (i < 1024) {
		addr = (char*)malloc(1024);
		if (addr == NULL) {
			ft_printf("ERROR: malloc failed at iteration %d\n", i);
			return;
		}
		addr[0] = 42;
		free(addr);
		i++;
	}
	
	long after = get_page_faults();
	
	/* For isolated process, show total (includes init ~70 PF) */
	ft_printf("=== Benchmark 2: malloc with free ===\n");
	ft_printf("Total page faults (including init): ");
	
	char buffer[32];
	int i_buf = 0;
	long n = after;
	
	if (n == 0) {
		write(1, "0", 1);
	} else {
		long tmp = n;
		int digits = 0;
		while (tmp > 0) {
			tmp /= 10;
			digits++;
		}
		buffer[digits] = '\0';
		for (i_buf = digits - 1; i_buf >= 0; i_buf--) {
			buffer[i_buf] = '0' + (n % 10);
			n /= 10;
		}
		write(1, buffer, digits);
	}
	write(1, "\n", 1);
	
	/* Score based on TOTAL page faults */
	if (after >= 70 && after <= 85)
		ft_printf("Score: 5/5 (optimal: 70-85 total)\n");
	else if (after >= 60 && after <= 100)
		ft_printf("Score: 4/5 (good: 60-100 total)\n");
	else if (after >= 50 && after <= 120)
		ft_printf("Score: 3/5 (acceptable: 50-120 total)\n");
	else {
		ft_printf("Score: <3/5 (needs improvement: ");
		write(1, buffer, strlen(buffer));
		ft_printf(" total)\n");
	}
	ft_printf("\n");
}

/* Benchmark 3: Realloc stress test */
void benchmark3_realloc(void) {
	long before = get_page_faults();
	
#define MB (1024 * 1024)
	char *addr1 = (char*)malloc(16 * MB);
	if (!addr1) {
		ft_printf("ERROR: Failed to allocate 16MB\n");
		return;
	}
	
	strcpy(addr1, "Bonjour\n");
	write(1, addr1, strlen(addr1));
	
	char *addr2 = (char*)realloc(addr1, 128 * MB);
	if (!addr2) {
		ft_printf("ERROR: Failed to realloc to 128MB\n");
		free(addr1);
		return;
	}
	
	write(1, addr2, strlen(addr2));
	addr2[127 * MB] = 42;
	
	free(addr2);
	
	long after = get_page_faults();
	print_pagefault_stats("Benchmark 3: realloc", before, after);
}

/* Benchmark 4: Mixed allocation sizes */
void benchmark4_mixed_sizes(void) {
	long before = get_page_faults();
	
	void *ptrs[300];
	
	/* TINY allocations (<=128 bytes) */
	for (int i = 0; i < 100; i++) {
		ptrs[i] = malloc(64 + (i % 64));
		if (ptrs[i])
			((char*)ptrs[i])[0] = 42;
	}
	
	/* SMALL allocations (<=1024 bytes) */
	for (int i = 100; i < 200; i++) {
		ptrs[i] = malloc(256 + (i % 768));
		if (ptrs[i])
			((char*)ptrs[i])[0] = 42;
	}
	
	/* LARGE allocations (>1024 bytes) */
	for (int i = 200; i < 300; i++) {
		ptrs[i] = malloc(2048 + (i * 1024));
		if (ptrs[i])
			((char*)ptrs[i])[0] = 42;
	}
	
	/* Free all */
	for (int i = 0; i < 300; i++) {
		if (ptrs[i])
			free(ptrs[i]);
	}
	
	long after = get_page_faults();
	print_pagefault_stats("Benchmark 4: mixed sizes", before, after);
}

int main(int argc, char **argv) {
	if (argc > 1) {
		/* Run specific benchmark (for shell script integration) */
		if (strcmp(argv[1], "0") == 0)
			benchmark0_baseline();
		else if (strcmp(argv[1], "1") == 0)
			benchmark1_malloc_no_free();
		else if (strcmp(argv[1], "2") == 0)
			benchmark2_malloc_with_free();
		else if (strcmp(argv[1], "3") == 0)
			benchmark3_realloc();
		else if (strcmp(argv[1], "4") == 0)
			benchmark4_mixed_sizes();
		else
			ft_printf("Unknown benchmark: %s\n", argv[1]);
	} else {
		/* Run all benchmarks */
		ft_printf("\n╔════════════════════════════════════════════════════════════╗\n");
		ft_printf("║            MALLOC PAGE FAULT BENCHMARKS                    ║\n");
		ft_printf("╚════════════════════════════════════════════════════════════╝\n\n");
		
		benchmark0_baseline();
		benchmark1_malloc_no_free();
		benchmark3_realloc();
		benchmark4_mixed_sizes();
		
		ft_printf("╔════════════════════════════════════════════════════════════╗\n");
		ft_printf("║  Benchmark 2 must run in separate process:                ║\n");
		ft_printf("║    LD_LIBRARY_PATH=.. ./test_pagefault 2                  ║\n");
		ft_printf("║  Target scores: Bench1=255-272, Bench2=70-85 for 5/5      ║\n");
		ft_printf("╚════════════════════════════════════════════════════════════╝\n");
	}
	
	return 0;
}
