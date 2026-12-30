/* Adapted from pElinks ce/arith.c. */
/* SHCL passes 64-bit values by address and returns the result address. */
struct words {
	unsigned int low;
	unsigned int high;
};

static unsigned int divide_word(unsigned int numerator, unsigned int divisor,
				unsigned int *remainder)
{
	unsigned int bit = 1;
	unsigned int quotient = 0;

	if (divisor == 0) {
		*remainder = numerator;
		return ~0U;
	}
	while (divisor <= (numerator >> 1)) {
		divisor <<= 1;
		bit <<= 1;
	}
	while (bit != 0) {
		if (numerator >= divisor) {
			numerator -= divisor;
			quotient |= bit;
		}
		divisor >>= 1;
		bit >>= 1;
	}
	*remainder = numerator;
	return quotient;
}

unsigned int _divlu(unsigned int a, unsigned int b)
{
	unsigned int remainder;
	return divide_word(a, b, &remainder);
}

unsigned int _modlu(unsigned int a, unsigned int b)
{
	unsigned int remainder;
	divide_word(a, b, &remainder);
	return remainder;
}

static unsigned int magnitude(int value)
{
	return value < 0 ? 0U - (unsigned int)value : (unsigned int)value;
}

int _divls(int a, int b)
{
	unsigned int quotient = _divlu(magnitude(a), magnitude(b));

	return (a < 0) == (b < 0) ? (int)quotient : (int)(0U - quotient);
}

int _modls(int a, int b)
{
	unsigned int remainder = _modlu(magnitude(a), magnitude(b));

	return a < 0 ? (int)(0U - remainder) : (int)remainder;
}

static int compare_words(const struct words *a, const struct words *b)
{
	if (a->high != b->high)
		return a->high > b->high ? 1 : -1;
	if (a->low != b->low)
		return a->low > b->low ? 1 : -1;
	return 0;
}

static void subtract(struct words *a, const struct words *b)
{
	a->high -= b->high + (a->low < b->low);
	a->low -= b->low;
}

static void divide_words(struct words *quotient, struct words *remainder,
			 const struct words *numerator, const struct words *divisor)
{
	struct words q = { 0, 0 };
	struct words r = { 0, 0 };
	int index;

	if (!numerator->high && !divisor->high) {
		q.low = divide_word(numerator->low, divisor->low, &r.low);
	} else {
		for (index = 63; index >= 0; --index) {
			unsigned int carry = r.high >> 31;
			unsigned int input = index >= 32 ?
				numerator->high >> (index - 32) : numerator->low >> index;

			r.high = (r.high << 1) | (r.low >> 31);
			r.low = (r.low << 1) | (input & 1);
			if (carry || compare_words(&r, divisor) >= 0) {
				subtract(&r, divisor);
				if (index >= 32)
					q.high |= 1U << (index - 32);
				else
					q.low |= 1U << index;
			}
		}
	}
	*quotient = q;
	*remainder = r;
}

struct words *_divui64(struct words *result, const struct words *a, const struct words *b)
{
	struct words remainder;
	divide_words(result, &remainder, a, b);
	return result;
}

struct words *_negi64(struct words *result, const struct words *value)
{
	unsigned int low = 0U - value->low;

	result->high = ~value->high + (low == 0);
	result->low = low;
	return result;
}

int _lti64(const struct words *a, const struct words *b)
{
	if ((a->high ^ b->high) & 0x80000000U)
		return (a->high & 0x80000000U) != 0;
	return compare_words(a, b) < 0;
}

struct words *_divi64(struct words *result, const struct words *a, const struct words *b)
{
	struct words dividend;
	struct words divisor;
	int negative = (int)((a->high ^ b->high) >> 31);

	if ((int)a->high < 0) {
		_negi64(&dividend, a);
		a = &dividend;
	}
	if ((int)b->high < 0) {
		_negi64(&divisor, b);
		b = &divisor;
	}
	_divui64(result, a, b);
	if (negative)
		_negi64(result, result);
	return result;
}

int _gti64(const struct words *a, const struct words *b)
{
	return _lti64(b, a);
}

struct words *_itoi64(struct words *result, int value)
{
	result->low = (unsigned int)value;
	result->high = value < 0 ? ~0U : 0;
	return result;
}

int _i64toi(const struct words *value)
{
	return (int)value->low;
}

struct words *_addi64(struct words *result, const struct words *a, const struct words *b)
{
	unsigned int low = a->low + b->low;
	result->high = a->high + b->high + (low < a->low);
	result->low = low;
	return result;
}

struct words *_rshi64(struct words *result, const struct words *a, unsigned count)
{
	int high = (int)a->high;

	if (!count) *result = *a;
	else if (count < 32) {
		result->low = (a->low >> count) | (a->high << (32 - count));
		result->high = high >> count;
	} else {
		result->low = high >> (count - 32);
		result->high = high >> 31;
	}
	return result;
}

/* Keep the low 64 bits. Split the low words to retain their carries. */
struct words *_muli64(struct words *result, const struct words *a, const struct words *b)
{
	unsigned int al = a->low & 65535, ah = a->low >> 16;
	unsigned int bl = b->low & 65535, bh = b->low >> 16;
	unsigned int low = al * bl, x = ah * bl, y = al * bh;
	unsigned int middle = (low >> 16) + (x & 65535) + (y & 65535);

	result->high = a->high * b->low + a->low * b->high + ah * bh +
		(x >> 16) + (y >> 16) + (middle >> 16);
	result->low = (middle << 16) | (low & 65535);
	return result;
}
