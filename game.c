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

	char tick_str[str_sz];
	tick2time_calendar_str(game->tick, tick_str, str_sz);
	sdl_render_text_pos(renderer, tick_str, GAME_STATS_FG, TEXT_POS_TOPLEFT);

	char ups_time_str[str_sz];
	unit2time_str(game->ups, ups_time_str, str_sz);
	char ups_str[str_sz];
	snprintf(ups_str, str_sz, "Per second: %s", ups_time_str);
	sdl_render_text_pos(renderer, ups_str, GAME_STATS_FG, TEXT_POS_TOPRIGHT);

	char cell_size_str[str_sz];
	snprintf(cell_size_str, str_sz, "World: %dx%d, 1 cell = %d m", game->size.w,
	    game->size.h, game->cell_size);
	sdl_render_text_pos(renderer, cell_size_str, GAME_STATS_FG, TEXT_POS_BOTTOMRIGHT);

	char cam_str[str_sz];
	snprintf(cam_str, str_sz, "Offset: (%d, %d)", game->cam.x, game->cam.y);
	sdl_render_text_pos(renderer, cam_str, GAME_STATS_FG, TEXT_POS_BOTTOMLEFT);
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
		if (are_same_poss(&DA_ITEM(game->humans, i)->pos, pos)) {
			return (false);
		}
	}
	return (true);
}
int
px2world(Game *game, int px)
{
	return (ceilf((float)px / CELL_SIZE_PX) * game->cell_size);
}
bool
is_world_pos_visible(Game *game, Point *pos)
{
	int rightmost_x = game->cam.x + px2world(game, game->win_size.w);
	int bottommost_y = game->cam.y + px2world(game, game->win_size.h);
	return (pos->x >= game->cam.x && pos->y >= game->cam.y && pos->x <=
	    rightmost_x && pos->y <= bottommost_y);
}
Point *
get_random_world_pos(Game *game, Point *pos)
{
	pos->x = arc4random_uniform(game->size.w);
	pos->y = arc4random_uniform(game->size.h);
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
Grid_pos *
idx2game_grid_pos(Game *game, int idx, Grid_pos *grid_pos)
{
	return (idx2grid_pos(idx, game->grid_size.cols, grid_pos));
}
Point *
pos2screen(Game *game, Point *pos, Point *screen_pos)
{
	screen_pos->x = floorf((float)(pos->x - game->cam.x) / game->cell_size) * CELL_SIZE_PX;
	screen_pos->y = floorf((float)(pos->y - game->cam.y) / game->cell_size) * CELL_SIZE_PX;
	return (screen_pos);
}
Grid_pos *
pos2grid_pos(Game *game, Point *pos, Grid_pos *grid_pos)
{
	Point screen_pos;
	pos2screen(game, pos, &screen_pos);
	grid_pos->row = floorf((float)screen_pos.y / CELL_SIZE_PX);
	grid_pos->col = floorf((float)screen_pos.x / CELL_SIZE_PX);
	return (grid_pos);
}
int
pos2cell_idx(Game *game, Point *pos)
{
	Grid_pos grid_pos;
	pos2grid_pos(game, pos, &grid_pos);
	return grid_pos2idx(&grid_pos, game->grid_size.cols);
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
init_game_cells(Game *game)
{
	game->cells = DA_INITIALIZER(Cells);
}
Cell *
create_game_cell(Game *game, size_t idx)
{
	Grid_pos grid_pos;
	idx2game_grid_pos(game, idx, &grid_pos);
	Cell *cell = scalloc(1, sizeof(Cell));
	cell->grid_pos = grid_pos;
	return (cell);
}
Cell *
get_set_game_cell(Game *game, size_t idx)
{
	if (!DA_HAS(game->cells, idx)) {
		Cell *cell = create_game_cell(game, idx);
		DA_PUSH(game->cells, cell);
		return (cell);
	}
	return (DA_ITEM(game->cells, idx));
}
void
compute_game_cells(Game *game)
{
	size_t i;
	DA_RESET_ITEMS(game->cells, i);
	DA_FOREACH(game->humans, i) {
		Human *human = DA_ITEM(game->humans, i);
		if (is_world_pos_visible(game, &human->pos)) {
			int idx = pos2cell_idx(game, &human->pos);
			Cell *cell = get_set_game_cell(game, idx);
			DA_PUSH(cell->humans, human);
		}
	}
}

void
init_game_cam(Game *game)
{
	game->cam = (Point){0, 0};
}

void
set_game_win_size(Game *game, int win_w, int win_h)
{
	game->win_size = (Size){win_w, win_h};
	game->grid_size = (Grid_size){win_h / CELL_SIZE_PX, win_w / CELL_SIZE_PX};
}
void
update_game_win_size(Game *game, int win_w, int win_h)
{
	set_game_win_size(game, win_w, win_h);
	compute_game_cells(game);
}

void
init_game(Game *game, int win_w, int win_h)
{
	set_game_win_size(game, win_w, win_h);
	game->size = (Size){GAME_W, GAME_H};
	game->cell_size = CELL_SIZE_INITIAL;
	game->is_paused = false;
	game->tick_total = 0;
	game->tick = 0;
	game_set_ups(game, UPS_DEFAULT);
#ifndef NDEBUG
	game->is_stats = true;
#else
	game->is_stats = false;
#endif /* DEBUG */
	init_game_cam(game);
	init_game_humans(game);
	init_game_cells(game);
	compute_game_cells(game);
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
handle_game_panning(Game *game, Sint32 diff_x, Sint32 diff_y)
{
	game->cam.x += (diff_x * game->cell_size / CELL_SIZE_PX);
	game->cam.y += (diff_y * game->cell_size / CELL_SIZE_PX);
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
	DA_FREE(game->humans, i);
}
void
free_game(Game *game)
{
	free_game_humans(game);
}
