#include "malloc_internal.h"

/* Print number in specified base to file descriptor */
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
	while (i > 0)
		write(fd, &buffer[--i], 1);
}

/* Print string to file descriptor */
void ft_putstr(const char *str, int fd) {
	if (!str)
		return;
	size_t len = 0;
	while (str[len])
		len++;
	if (len > 0)
		write(fd, str, len);
}

/* Print memory address in hex format */
void ft_putaddr(void *addr, int fd) {
	ft_putstr("0x", fd);
	ft_putnbr((size_t)addr, 16, "0123456789ABCDEF", fd);
}

/* Custom memcpy - copy n bytes from src to dest */
void *block_memcpy(void *dest, const void *src, size_t n) {
	unsigned char *d = (unsigned char *)dest;
	const unsigned char *s = (const unsigned char *)src;
	while (n--)
		*d++ = *s++;
	return dest;
}

/* Custom memset - fill n bytes of s with byte c */
void *block_memset(void *s, int c, size_t n) {
	unsigned char *p = (unsigned char *)s;
	while (n--)
		*p++ = (unsigned char)c;
	return s;
}

/* Print memory allocation summary in required format */
void print_mem(void) {
	if (!g_zones) {
		ft_putstr("No memory allocations\n", 1);
		return;
	}

	size_t total_bytes = 0;
	t_zone *zone = g_zones;

	while (zone) {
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
		ft_putaddr(zone, 1);
		ft_putstr("\n", 1);

		/* For LARGE zones, print single allocation */
		if (zone->type == ZONE_LARGE) {
			void *start = zone->data_start;
			void *end = (char *)start + zone->slot_size - 1;
			ft_putaddr(start, 1);
			ft_putstr(" - ", 1);
			ft_putaddr(end, 1);
			ft_putstr(" : ", 1);
			ft_putnbr(zone->slot_size, 10, "0123456789", 1);
			ft_putstr(" bytes\n", 1);
			total_bytes += zone->slot_size;
		} else {
			/* For TINY/SMALL zones, iterate bitmap and print used slots */
			for (size_t i = 0; i < zone->slot_count; i++) {
				if (bitmap_is_set(zone, i)) {
					void *start = slot_to_ptr(zone, i);
					void *end = (char *)start + zone->slot_size - 1;
					ft_putaddr(start, 1);
					ft_putstr(" - ", 1);
					ft_putaddr(end, 1);
					ft_putstr(" : ", 1);
					ft_putnbr(zone->slot_size, 10, "0123456789", 1);
					ft_putstr(" bytes\n", 1);
					total_bytes += zone->slot_size;
				}
			}
		}
		zone = zone->next;
	}

	ft_putstr("Total : ", 1);
	ft_putnbr(total_bytes, 10, "0123456789", 1);
	ft_putstr(" bytes\n", 1);
}
