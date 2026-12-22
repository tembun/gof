#ifndef UTILS_H_
#define UTILS_H_
#include <SDL2/SDL.h>

#include <stdbool.h>

typedef struct {
	int years;
	int days;
	int hours;
	int mins;
} Time;

typedef enum {
	TIME_MS,
	TIME_S,
	TIME_M,
	TIME_H,
	TIME_D,
	TIME_Y,
	TIME_UNIT_COUNT,
} Time_unit;

void *smalloc(size_t size);
void *srealloc(void *p, size_t size);
void *scalloc(size_t n, size_t size);
int64_t time_convert(int64_t amount, Time_unit from, Time_unit to);
bool time2str(const Time *time, char *str, size_t str_sz);
bool time2calendar_str(const Time *time, char *str, size_t str_sz);
void get_color_components(Uint32 hex, Uint8 *r, Uint8 *g, Uint8 *b, Uint8 *a);
#endif /* UTILS_H_ */
