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
int time2tick(Time *time);
int tick2daywise_tick(int tick);
int daywise_tick2next_tick(int daywise_tick, int current_tick);
int daywise_tick_shift(int daywise_tick, int diff);
int is_tick_between_daywise(int target, int num1, int num2);
int kmh2mtick(float kmh);
void tick_action(Game *game, int tick);
void tick_actions_batch(Game *game, int from_tick, int count);
void game_tick(Game *game, Uint32 dt);
#endif /* TICK_H_ */
