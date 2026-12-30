#include <SDL2/SDL.h>

#include <err.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>

#include "utils.h"

Time min = {
	.mins = 1,
};
Time hour = {
	.hours = 1,
};
Time day = {
	.days = 1,
};

void *
smalloc(size_t size)
{
	void *ret;
	if ((ret = malloc(size)) == NULL)
		errx(1, "Can't malloc() %zu bytes", size);
	return (ret);
}
void *
srealloc(void* p, size_t size)
{
	void *ret;
	if ((ret = realloc(p, size)) == NULL)
		errx(1, "Can't realloc() %zu bytes", size);
	return (ret);
}
void *
scalloc(size_t n, size_t size)
{
	void *ret;
	if ((ret = calloc(n, size)) == NULL)
		errx(1, "Can't calloc() %zu objects %zu bytes each", n, size);
	return (ret);
}

void
swap(void *a, void *b, size_t size)
{
	unsigned char tmp[size];
	memcpy(tmp, a, size);
	memcpy(a, b, size);
	memcpy(b, tmp, size);
}

Point *
get_centered_rect_origin(Point *parent_pos, Size *parent_size, Size *child_size, Point *origin)
{
	origin->x = parent_pos->x + (parent_size->w - child_size->w) / 2;
	origin->y = parent_pos->y + (parent_size->h - child_size->h) / 2;
	return (origin);
}

void
get_color_components(Uint32 hex, Uint8 *r, Uint8 *g, Uint8 *b, Uint8 *a)
{
	*r = (hex >> (3 * 8)) & 0xFF;
	*g = (hex >> (2 * 8)) & 0xFF;
	*b = (hex >> (1 * 8)) & 0xFF;
	*a = (hex >> (0 * 8)) & 0xFF;
}
Uint32
join_hex_and_alpha(Uint24 hex, Uint8 alpha)
{
	return ((hex << 8) | alpha);
}

bool
time2str(const Time *time, char *str, size_t str_sz)
{
	if (time == NULL || str == NULL || str_sz <= 0)
		return (false);
	size_t pos = 0;
	size_t n;
#define TIME2STR_HANDLE(FIELD, WORD) do {				\
		if (time->FIELD > 0) {					\
			n = (size_t)snprintf(str + pos, str_sz - pos, "%d " WORD " ", time->FIELD); \
			if (n < 0 || n >= (str_sz - pos))		\
				return (false);				\
			pos += (size_t)n;				\
		}							\
	} while (0);
	TIME2STR_HANDLE(years, "year");
	TIME2STR_HANDLE(days, "day");
	n = (size_t)snprintf(str + pos, str_sz - pos, "%02d hours %02d mins",
	    time->hours, time->mins);
	return (n > 0 && n < (str_sz - pos));
}

bool
time2calendar_str(const Time *time, char *str, size_t str_sz)
{
	if (time == NULL || str == NULL || str_sz <= 0)
		return (false);
	size_t n = snprintf(str, str_sz, "Year %d day %d %02d:%02d", time->years,
	    time->days, time->hours, time->mins);
	return (n >= 0 && n < str_sz);
}

static const int64_t TIME_FACTORS[TIME_UNIT_COUNT] = {
	[TIME_MS] = 1LL,
	[TIME_S] = 1000LL,
	[TIME_M] = 60LL * 1000,
	[TIME_H] = 60LL * 60 * 1000,
	[TIME_D] = 24LL * 60 * 60 * 1000,
	[TIME_Y] = 365LL * 24 * 60 * 60 * 1000,
};
int64_t
time_convert(int64_t amount, Time_unit from, Time_unit to)
{
	if (from == to)
		return (amount);
	int64_t ms = roundf(amount * TIME_FACTORS[from]);
	return (ms / TIME_FACTORS[to]);
}

bool
are_same_poss(Point *pos1, Point *pos2)
{
	return (pos1->x == pos2->x && pos1->y == pos2->y);
}
bool
are_same_grid_poss(Grid_pos *grid_pos1, Grid_pos *grid_pos2)
{
	return (grid_pos1->row == grid_pos2->row && grid_pos1->col == grid_pos2->col);
}

Grid_pos *
idx2grid_pos(int idx, int cols, Grid_pos *grid_pos)
{
	grid_pos->row = floorf(idx / cols);
	grid_pos->col = (idx % cols);
	return (grid_pos);
}
int
grid_pos2idx(Grid_pos *grid_pos, int cols)
{
	return (grid_pos->row * cols + grid_pos->col);
}

int
round_down_to(int num, int to)
{
	return (num - (num % to));
}

double
rand_good(void)
{
	return ((double)arc4random() / UINT32_RANGE);
}
float
rand_float(float min, float max)
{
	if (min > max)
		abort();
	return min + (max - min) * (float)(rand_good());
}
float
rand_float_mirror_range(float num)
{
	float abs_num = fabsf(num);
	return rand_float(-abs_num, num);
}
int
rand_int(int min, int max)
{
	if (min > max)
		abort();
	uint32_t range = (uint32_t)((int64_t)max - min + 1);
	uint32_t threshold = -range % range;
	uint32_t r;
	do {
		r = arc4random();
	} while (r < threshold);
	return (int)((int64_t)min + (r % range));
}
int
rand_int_mirror_range(int num)
{
	int abs_num = ABS(num);
	return (rand_int(-abs_num, num));
}
void
chance(const Chance_entry *entries, size_t count, void *result)
{
	double prob_sum = 0.0;
	for (size_t i = 0; i < count; i++) {
		double prob = entries[i].prob;
		if (!isfinite(prob) || prob < 0.0) {
			fprintf(stderr, "Incorrect probability value: %f\n", prob);
			abort();
		}
		prob_sum += prob;
	}

	if (!isfinite(prob_sum) || prob_sum <= 0.0) {
		fprintf(stderr, "Incorrect probability sum: %f\n", prob_sum);
		abort();
	}

	double random = rand_good();
	double prob_total = 0.0;
	for (size_t i = 0; i < count; i++) {
		double prob_current = entries[i].prob / prob_sum;
		prob_total += prob_current;

		if (random < prob_total) {
			entries[i].func(result, entries[i].data);
			return;
		}
	}
	fprintf(stderr, "Incorrect probability sum: %f\n", prob_sum);
	abort();
}
void *
shuffle(void *arr, size_t count, size_t size)
{
	unsigned char *bytes = arr;
	size_t max_i = count * size;
	for (size_t i = 0; i < max_i - size; i += size) {
		size_t j = rand_int(i / size, count - 1) * size;
		swap(bytes + i, bytes + j, size);
	}
	return (arr);
}
bool
luck(float prob)
{
	return rand_int(0, 100) <= (int)prob;
}
int *
uniq_rand_numbers(int min, int max, int count, int *result)
{
	int range = max - min + 1;
	if (result == NULL || count <= 0 || count > range)
		return (result);
	int nums[range];
	for (int i = 0; i < range; i++)
		nums[i] = min + i;
	for (int i = 0; i < count; i++) {
		int j = i + (int)(rand_good() * (range - i));
		int tmp = nums[i];
		nums[i] = nums[j];
		nums[j] = tmp;
		result[i] = nums[i];
	}
	return (result);
}
float
rand_angle(void)
{
	return rand_float(ANGLE_DEG_MIN, ANGLE_DEG_MAX);
}

bool
contains(const void *arr, size_t count, size_t size, const void *val)
{
	const unsigned char *bytes = arr;
	for (size_t i = 0; i < count; i++) {
		if (memcmp(bytes + i * size, val, size) == 0)
			return (true);
	}
	return (false);
}

/* Is target within the range [MIN(num1, num2), MAX(num1, num2)) */
bool
is_between(int target, int num1, int num2)
{
	return target >= (num1 < num2 ? num1 : num2) && target < (num1 > num2 ? num1 : num2);
}
bool
is_between_wrap_around(int target, int num1, int num2, int wrap_at)
{
	return (target - num1 + wrap_at) % wrap_at <= (num2 - num1 + wrap_at) % wrap_at;
}

float
get_distance(Point *pos1, Point *pos2)
{
	int dx = pos2->x - pos1->x;
	int dy = pos2->y - pos1->y;
	return sqrtf((float)dx * dx + (float)dy * dy);
}
Point *
offset_pos(Point *pos, float angle, int distance, Point *res)
{
	float rad = angle * (M_PI / 180.0f);
	res->x = pos->x + (int)roundf(sinf(rad) * distance);
	res->y = pos->y - (int)roundf(cosf(rad) * distance);
	return (res);
}
bool
offset_pos_towards(Point *pos, Point *target, int step, Point *res)
{
	int dx = target->x - pos->x;
	int dy = target->y - pos->y;
	float total_distance = get_distance(pos, target);
#define MIN_DISTANCE 1
	if ((int)total_distance <= MIN_DISTANCE) {
		*res = *pos;
		return (false);
	}
	float move = fminf(step, total_distance - MIN_DISTANCE);
	res->x = pos->x + (int)roundf(dx * move / total_distance);
	res->y = pos->y + (int)roundf(dy * move / total_distance);
	return (true);
}
