/* Check the SH3 compiler helpers against the host's 64-bit arithmetic. */
#include <assert.h>
#include <stdint.h>
#include "../src/ce/compat/arith.c"

static struct words split(uint64_t value)
{
	struct words parts = { (uint32_t)value, (uint32_t)(value >> 32) };
	return parts;
}

static uint64_t join(struct words *value)
{
	return ((uint64_t)value->high << 32) | value->low;
}

int main(void)
{
	static const int64_t values[] = {
		0, 1, -1, 65535, -65535, 65536, INT32_MIN, INT32_MAX,
		UINT32_MAX, (int64_t)INT32_MIN * 65536, INT64_MIN, INT64_MAX
	};
	unsigned i, j;
	for (i = 0; i < sizeof(values) / sizeof(*values); i++) {
		int64_t x = values[i];
		for (j = 0; j < sizeof(values) / sizeof(*values); j++) {
			int64_t y = values[j];
			struct words a = split(x), b = split(y), tmp = a;
			assert(_lti64(&a, &b) == (x < y));
			assert(_gti64(&a, &b) == (x > y));
			assert(join(_muli64(&tmp, &tmp, &b)) == (uint64_t)x * y);
			assert(join(_addi64(&tmp, &a, &b)) == (uint64_t)x + y);
			if (y && !(x == INT64_MIN && y == -1))
				assert(join(_divi64(&tmp, &a, &b)) == (uint64_t)(x / y));
		}
		for (j = 0; j < 64; j++) {
			struct words a = split(x);
			assert(join(_rshi64(&a, &a, j)) == (uint64_t)(x >> j));
		}
	}
	return 0;
}
