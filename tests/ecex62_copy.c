#include <stdio.h>
#include <riscv-pk/encoding.h>
#include <stdint.h>
#include <inttypes.h>

int main(void) {
	printf("Welcome to ECE562\n");

	uint64_t a = 1;
	uint64_t b = 2;
	uint64_t c = a + b;
	printf("Welcome to ECE562\n");
	printf("The results of addition is %" PRIu64 "\n", c);
	return 0;
}

