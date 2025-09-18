#include "malloc.h"
#include "malloc_internal.h"

void ft_putnbr(size_t n, int base, char *charset, int fd) {
	char buffer[64];
	int i = 0;

	if (n == 0) {
		write(fd, "0", 1);
		return;
	}
	while (n > 0) {
		buffer[i++] = charset[n % base];
		n /= base;
	}
	while (i > 0) {
		write(fd, &buffer[--i], 1);
	}
}

void ft_putstr(const char *str, int fd) {
	if (!str)
		return;

	const char *start = str;
	size_t len = 0;
	while (*str) {
		len++;
		str++;
	}
	if (len > 0)
		write(fd, start, len);
}

void ft_putaddr(void *addr, int fd) {
	ft_putstr("0x", fd);
	ft_putnbr((size_t)addr, 16, "0123456789ABCDEF", fd);
}

void print_hex_dump(void *addr, size_t size) {
	if (!addr || size == 0)
		return;

	unsigned char *data = (unsigned char *)addr;
	char hex_chars[] = "0123456789abcdef";

	for (size_t i = 0; i < size; i++) {
		// Print address at start of each line (every 16 bytes)
		if (i % 16 == 0) {
			if (i > 0)
				ft_putstr("\n", 1);
			ft_putaddr((void *)(data + i), 1);
			ft_putstr(": ", 1);
		}

		// Print byte in hex with proper formatting
		char hex_byte[3];
		hex_byte[0] = hex_chars[data[i] >> 4];
		hex_byte[1] = hex_chars[data[i] & 0x0F];
		hex_byte[2] = ' ';
		write(1, hex_byte, 3);

		// Print ASCII representation at end of line or end of data
		if ((i + 1) % 16 == 0 || i == size - 1) {
			// Calculate how many bytes we printed on this line
			size_t bytes_on_line = (i % 16) + 1;
			// Add padding spaces for incomplete lines
			for (size_t j = bytes_on_line; j < 16; j++)
				ft_putstr("   ", 1);
			ft_putstr(" |", 1);
			// Print ASCII characters
			size_t line_start = i - bytes_on_line + 1;
			for (size_t j = line_start; j <= i; j++) {
				if (data[j] >= 32 && data[j] <= 126)
					write(1, &data[j], 1);
				else
					write(1, ".", 1);
			}
			ft_putstr("|", 1);
		}
	}
	ft_putstr("\n", 1);
}

void print_mem(void) {
	if (!g_zones) {
		ft_putstr("No memory allocations\n", 1);
		return;
	}

	size_t total_bytes = 0;
	t_zone *zone = g_zones;

	ft_putstr("\n===== MEMORY BLOCK SUMMARY =====\n", 1);

	while (zone) {
		// Print zone type and address
		const char *zone_type;
		switch (zone->type) {
		case ZONE_TINY:
			zone_type = "TINY : ";
			break;
		case ZONE_SMALL:
			zone_type = "SMALL : ";
			break;
		default:
			zone_type = "LARGE : ";
			break;
		}

		ft_putstr(zone_type, 1);
		ft_putaddr(zone->start, 1);
		ft_putstr("\n", 1);

		// Print allocated blocks in this zone
		t_block *block = zone->blocks;
		while (block) {
			if (!block->is_free) {
				void *start = &(block->padding);
				void *end = (char *)start + block->size - 1;

				ft_putaddr(start, 1);
				ft_putstr(" - ", 1);
				ft_putaddr(end, 1);
				ft_putstr(" : ", 1);
				ft_putnbr(block->size, 10, "0123456789", 1);
				ft_putstr(" bytes\n", 1);

				total_bytes += block->size;
			}
			block = block->next;
		}
		zone = zone->next;
	}

	ft_putstr("Total : ", 1);
	ft_putnbr(total_bytes, 10, "0123456789", 1);
	ft_putstr(" bytes\n", 1);
}
