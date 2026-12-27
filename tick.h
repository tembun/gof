#ifndef TICK_H_
#define TICK_H_
#include "game.h"
#include "utils.h"

int tick2unit(int tick);
int unit2tick(int unit);
bool unit2time(int unit, Time *time);
bool unit2time_str(int unit, char *str, size_t str_sz);
bool tick2time(int tick, Time *time);
bool tick2time_calendar_str(int tick, char *str, size_t str_sz);
void tick(Game *game, Uint32 dt);
#endif /* TICK_H_ */
