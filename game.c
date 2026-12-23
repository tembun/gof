#include <SDL2/SDL.h>

#include <math.h>
#include <stdbool.h>

#include "game.h"
#include "sdl.h"
#include "utils.h"

inline int
tick2unit(int tick)
{
	return (tick * TICK_UNIT);
}
inline int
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
unit2time_calendar_str(int unit, char *str, size_t str_sz)
{
	Time time;
	if (!unit2time(unit, &time))
		return (false);
	return (time2calendar_str(&time, str, str_sz));
}
bool
tick2time(int tick, Time *time)
{
	return (unit2time(tick2unit(tick), time));
}
bool
tick2time_str(int tick, char *str, size_t str_sz)
{
	Time time;
	if (!tick2time(tick, &time))
		return (false);
	return (time2str(&time, str, str_sz));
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
game_tick(Game *game, Uint32 dt)
{
	game->tick_total += game->tps * (dt / 1000.0f);
	game->tick = (int)roundf(game->tick_total);
}

void
render_game_stats(Game *game, SDL_Renderer *renderer)
{
	const size_t str_sz = 128;
#define GAME_STATS_COLOR 0xFF00FFFF

	char tick_str[str_sz];
	tick2time_calendar_str(game->tick, tick_str, str_sz);
	sdl_render_text_pos(renderer, tick_str, GAME_STATS_COLOR, TEXT_POS_TOPLEFT);

	char ups_str[str_sz];
	unit2time_str(game->ups, ups_str, str_sz);
	sdl_render_text_pos(renderer, ups_str, GAME_STATS_COLOR, TEXT_POS_TOPRIGHT);
}

bool
game_toggle_pause(Game *game)
{
	return (game->is_paused = !game->is_paused);
}

bool
game_toggle_stats(Game *game)
{
	return (game->is_stats = !game->is_stats);
}

void
game_set_ups(Game *game, int ups)
{
	int new_ups = ups;
	if (new_ups <= 0)
		new_ups = UPS_STEP_SMALL;
	game->ups = new_ups;
	game->tps = unit2tick(game->ups);
}
void
game_inc_ups(Game *game, int inc)
{
	game_set_ups(game, game->ups + inc);
}
void
game_inc_ups_small(Game *game)
{
	game_inc_ups(game, UPS_STEP_SMALL);
}
void
game_dec_ups_small(Game *game)
{
	game_inc_ups(game, -UPS_STEP_SMALL);
}
void
game_inc_ups_big(Game *game)
{
	game_inc_ups(game, UPS_STEP_BIG);
}
void
game_dec_ups_big(Game *game)
{
	game_inc_ups(game, -UPS_STEP_BIG);
}

bool
is_world_pos_free(Game *game, Point *pos)
{
	size_t i;
	DA_FOREACH(game->humans, i) {
		if (are_same_poss(DA_ITEM(game->humans, i)->pos, pos)) {
			return (false);
		}
	}
	return (true);
}
Point *
get_random_world_pos(Game *game, Point *pos)
{
	pos->x = arc4random_uniform(game->w);
	pos->y = arc4random_uniform(game->h);
	return (pos);
}
Point *
get_random_free_world_pos(Game *game, Point *pos)
{
	do {
		get_random_world_pos(game, pos);
	} while (!is_world_pos_free(game, pos));
	return (pos);
}

void
init_game_humans(Game *game)
{
	game->humans = DA_INITIALIZER(Humans);
	for (int i = 0; i < HUMANS_COUNT_INITIAL; i++) {
		Point *pos = scalloc(1, sizeof(Point));
		get_random_free_world_pos(game, pos);
		Human *human = create_human(get_random_free_world_pos(game, pos));
		DA_PUSH(game->humans, human);
	}
}

void
init_game(Game *game)
{
	game->w = GAME_W;
	game->h = GAME_H;
	game->is_paused = false;
	game->tick_total = 0;
	game->tick = 0;
	game_set_ups(game, UPS_DEFAULT);
#ifndef NDEBUG
	game->is_stats = true;
#else
	game->is_stats = false;
#endif /* DEBUG */
	init_game_humans(game);
}

void
handle_game_keypress(Game *game, SDL_Keycode key, SDL_Keymod mod)
{
	switch (key) {
	case SDLK_SPACE:
		game_toggle_pause(game);
		break;
	case SDLK_v:
		game_toggle_stats(game);
		break;
	case SDLK_UP:
		if (mod == KMOD_LSHIFT)
			game_inc_ups_big(game);
		else
			game_inc_ups_small(game);
		break;
	case SDLK_DOWN:
		if (mod == KMOD_LSHIFT)
			game_dec_ups_big(game);
		else
			game_dec_ups_small(game);
		break;
	default:
		break;
	}
}

void
update_game(Game *game, Uint32 dt)
{
	if (!game->is_paused)
		game_tick(game, dt);
}

void
render_game(Game *game, SDL_Renderer *renderer)
{
	sdl_set_draw_color(renderer, GAME_BG);
	scc(SDL_RenderClear(renderer));
	if (game->is_stats)
		render_game_stats(game, renderer);
}

void
free_game_humans(Game *game)
{
	size_t i;
	DA_FOREACH(game->humans, i) {
		free_human(DA_ITEM(game->humans, i));
	}
	DA_FREE(game->humans);
}
void
free_game(Game *game)
{
	free_game_humans(game);
}
