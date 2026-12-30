#ifndef UTILS_H_
#define UTILS_H_
#include <SDL2/SDL.h>

#include <stdbool.h>
#include <stdint.h>

#include "types.h"

#define ABS(a) ((a) > 0 ? (a) : -(a))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

#define UINT32_RANGE ((double)UINT32_MAX + 1.0)

#define _DA_CAP_COEFF 2
#define _DA_CAP_INIT 256
#define DA_STRUCT(type_name, item_type)	\
	typedef struct {			\
		size_t len;			\
		size_t cap;			\
		item_type **items;		\
	} type_name
#define DA_INITIALIZER(type)			\
	(type){ 0, 0, NULL }
#define DA_ITEMS(da)				\
	((da).items)
#define DA_ITEM(da, idx)			\
	((da).items[idx])
#define DA_COUNT(da) \
	((da).len)
#define DA_SIZE(da) \
	(sizeof (*(DA_ITEMS(da))))
#define DA_HAS(da, i) \
	(i < DA_COUNT(da))
#define DA_PUSH(da, item)						\
	do {								\
		if ((da).len >= (da).cap)				\
			(da).items = srealloc((da).items, (((da).cap *= _DA_CAP_COEFF) || \
				((da).cap = _DA_CAP_INIT), (da).cap) * DA_SIZE(da)); \
		DA_ITEM(da, (da).len++) = item;			\
	} while (0)
#define DA_REMOVE(da, idx)						\
	do {								\
		if (idx >= (da).len)					\
			break;						\
		DA_COUNT(da)--;					\
		if (idx == (da).len)					\
			break;						\
		memmove((da).items + idx, (da).items + idx + 1, ((da).len - idx) * sizeof(*(da).items)); \
	} while (0)
#define DA_FOREACH(da, var)			\
	for (var = 0; var < DA_COUNT(da); var++)
#define DA_SHUFFLE(da) do {				\
		shuffle(DA_ITEMS(da), DA_COUNT(da), DA_SIZE(da));	\
	} while (0)
#define DA_FREE_ITEMS(da, var)				\
	do {						\
		DA_FOREACH(da, var) {			\
			free(DA_ITEM(da, var));	\
		}				\
		DA_COUNT(da) = 0;		\
	} while (0)
#define DA_FREE(da)				\
	do {					\
		free(DA_ITEMS(da));		\
		(da).cap = 0;			\
	} while (0)

typedef struct {
	int years;
	int days;
	int hours;
	int mins;
} Time;
extern Time min;
extern Time hour;
extern Time day;

typedef enum {
	TIME_MS,
	TIME_S,
	TIME_M,
	TIME_H,
	TIME_D,
	TIME_Y,
	TIME_UNIT_COUNT,
} Time_unit;

typedef union {
	void *p;
	int integer;
} Chance_func_data;
typedef void (*Chance_func)(void *result, Chance_func_data data);
typedef struct {
	double prob;
	Chance_func func;
	Chance_func_data data;
} Chance_entry;

#define ANGLE_DEG_MIN 0.0f
#define ANGLE_DEG_MAX 360.0f

void *smalloc(size_t size);
void *srealloc(void *p, size_t size);
void *scalloc(size_t n, size_t size);
void swap(void *a, void *b, size_t size);
Point *get_centered_rect_origin(Point *parent_pos, Size *parent_size, Size *child_size, Point *origin);
int64_t time_convert(int64_t amount, Time_unit from, Time_unit to);
bool time2str(const Time *time, char *str, size_t str_sz);
bool time2calendar_str(const Time *time, char *str, size_t str_sz);
void get_color_components(Uint32 hex, Uint8 *r, Uint8 *g, Uint8 *b, Uint8 *a);
Uint32 join_hex_and_alpha(Uint24 hex, Uint8 alpha);
bool are_same_poss(Point *pos1, Point *pos2);
bool are_same_grid_poss(Grid_pos *grid_pos1, Grid_pos *grid_pos2);
Grid_pos *idx2grid_pos(int idx, int cols, Grid_pos *grid_pos);
int grid_pos2idx(Grid_pos *grid_pos, int cols);
int round_down_to(int num, int to);
float rand_float(float min, float max);
float rand_float_mirror_range(float num);
int rand_int(int min, int max);
int rand_int_mirror_range(int num);
void chance(const Chance_entry *entries, size_t count, void *result);
int *uniq_rand_numbers(int min, int max, int count, int *result);
void * shuffle(void *arr, size_t count, size_t size);
bool luck(float prob);
float rand_angle(void);
bool contains(const void *arr, size_t count, size_t size, const void *val);
bool is_between(int target, int num1, int num2);
bool is_between_wrap_around(int target, int num1, int num2, int wrap_at);
float get_distance(Point *pos1, Point *pos2);
Point *offset_pos(Point *pos, float angle, int distance, Point *res);
bool offset_pos_towards(Point *pos, Point *target, int step, Point *res);
#endif /* UTILS_H_ */
