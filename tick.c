#include <assert.h>
#include <stdbool.h>

#include "config.h"
#include "game.h"
#include "tick.h"
#include "tick_human.h"
#include "utils.h"

int
tick2unit(int tick)
{
	return (tick * TICK_UNIT);
}
int
unit2tick(int unit)
{
	return (unit / TICK_UNIT);
}
bool
unit2time(int unit, Time *time)
{
	if (time == NULL)
		return (false);
	time->years = unit / (60 * 24 * 365);
	time->days = (unit / (60 * 24)) % 365;
	time->hours = (unit / 60) % 24;
	time->mins = unit % 60;
	return (true);
}
bool
unit2time_str(int unit, char *str, size_t str_sz)
{
	Time time;
	if (!unit2time(unit, &time))
		return (false);
	return (time2str(&time, str, str_sz));
}
bool
tick2time(int tick, Time *time)
{
	return (unit2time(tick2unit(tick), time));
}
bool
tick2time_calendar_str(int tick, char *str, size_t str_sz)
{
	Time time;
	if (!tick2time(tick, &time))
		return (false);
	return (time2calendar_str(&time, str, str_sz));
}
int
time2tick(Time *time)
{
	int years_ticks = unit2tick(time_convert(time->years, TIME_Y, TIME_M));
	int days_ticks = unit2tick(time_convert(time->days, TIME_D, TIME_M));
	int hours_ticks = unit2tick(time_convert(time->hours, TIME_H, TIME_M));
	int min_ticks = unit2tick(time_convert(time->mins, TIME_M, TIME_M));
	return (years_ticks + days_ticks + hours_ticks + min_ticks);
}
int
tick2daywise_tick(int tick)
{
	Time time;
	tick2time(tick, &time);
	time.years = 0;
	time.days = 0;
	return (time2tick(&time));
}
int
daywise_tick2next_tick(int daywise_tick, int current_tick)
{
	int current_daywise_tick = tick2daywise_tick(current_tick);
	int daywise_tick_diff = daywise_tick - current_daywise_tick;
	int current_tick_delta;
	/* Next daywise tick is effectively tomorrow */
	if (daywise_tick_diff < 0)
		current_tick_delta = time2tick(&day) + daywise_tick_diff;
	else
		current_tick_delta = daywise_tick_diff;
	assert(current_tick_delta >= 0);
	return (current_tick + current_tick_delta);
}
int
daywise_tick_shift(int daywise_tick, int diff)
{
	int day_ticks = time2tick(&day);
	return (daywise_tick + diff) % day_ticks;
}
int
is_tick_between_daywise(int target, int num1, int num2)
{
	int day_ticks = time2tick(&day);
	return (is_between_wrap_around(target, num1, num2, day_ticks));
}
int
kmh2mtick(float kmh)
{
	int hour_ticks = time2tick(&hour);
	int meters = kmh * 1000;
	return meters / hour_ticks;
}

void
tick_action(Game *game, int tick)
{
	size_t i;
	DA_FOREACH(game->humans, i) {
		tick_action_human(game, DA_ITEM(game->humans, i), tick);
	}
}
void
tick_actions_batch(Game *game, int from_tick, int count)
{
	int to_tick = from_tick + count;
	for (int tick = from_tick; tick < to_tick; tick++)
		tick_action(game, tick);
}
void
game_tick(Game *game, Uint32 dt)
{
	int old_tick = game->tick;
	game->tick_total += game->tps * (dt / 1000.0f);
	game->tick = (int)roundf(game->tick_total);
	int tick_diff = game->tick - old_tick;
	tick_actions_batch(game, old_tick, tick_diff);
	if (game->need_compute_cells) {
		compute_game_cells(game);
		game->need_compute_cells = false;
	}
}
