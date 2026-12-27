#include <stdbool.h>

#include "config.h"
#include "game.h"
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

void
tick(Game *game, Uint32 dt)
{
	game->tick_total += game->tps * (dt / 1000.0f);
	game->tick = (int)roundf(game->tick_total);
}
