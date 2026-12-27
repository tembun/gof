#include <SDL2/SDL.h>

#include <math.h>
#include <stdbool.h>

#include "game.h"
#include "sdl.h"
#include "utils.h"

typedef struct {
	int count;
	Uint32 color;
} Color_distribution_item;
DA_STRUCT(Color_distribution, Color_distribution_item);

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
	DA_FOREACH(game->seeds, i) {
		if (are_same_poss(&DA_ITEM(game->seeds, i)->pos, pos)) {
			return (false);
		}
	}
	return (true);
}
int
px2world(Game *game, int px)
{
	return (floorf((float)px / CELL_SIZE_PX) * game->cell_size);
}
int
world2px(Game *game, int world)
{
	return (world / game->cell_size) * CELL_SIZE_PX;
}
Point *
screen2world(Game *game, Point *screen_pos, Point *world_pos)
{
	world_pos->x = px2world(game, screen_pos->x);
	world_pos->y = px2world(game, screen_pos->y);
	return (world_pos);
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
	screen_pos->x = (
		(int)floorf((float)pos->x / game->cell_size) -
		(int)floorf((float)game->cam.x / game->cell_size)
	    ) * CELL_SIZE_PX;

	screen_pos->y = (
		(int)floorf((float)pos->y / game->cell_size) -
		(int)floorf((float)game->cam.y / game->cell_size)
	    ) * CELL_SIZE_PX;

	return (screen_pos);
}
Grid_pos *
_screen2grid_pos(Point *screen_pos, Grid_pos *grid_pos)
{
	grid_pos->row = floorf(screen_pos->y / CELL_SIZE_PX);
	grid_pos->col = floorf(screen_pos->x / CELL_SIZE_PX);
	return (grid_pos);
}
Grid_pos *
screen2grid_pos(Game *game, Point *screen_pos, Grid_pos *grid_pos)
{
	Point max_world_pos;
	Point world_bl = {
		.x = game->size.w,
		.y = game->size.h,
	};
	pos2screen(game, &world_bl, &max_world_pos);
	Grid_pos max_grid_pos;
	_screen2grid_pos(&max_world_pos, &max_grid_pos);
	max_grid_pos.row = MAX(max_grid_pos.row - 1, 0);
	max_grid_pos.col = MAX(max_grid_pos.col - 1, 0);
	_screen2grid_pos(screen_pos, grid_pos);
	grid_pos->row = MIN(grid_pos->row, max_grid_pos.row);
	grid_pos->col = MIN(grid_pos->col, max_grid_pos.col);
	return (grid_pos);
}
Grid_pos *
pos2grid_pos(Game *game, Point *pos, Grid_pos *grid_pos)
{
	Point screen_pos;
	pos2screen(game, pos, &screen_pos);
	return (screen2grid_pos(game, &screen_pos, grid_pos));
}
Point *
grid_pos2screen(Grid_pos *grid_pos, Point *pos)
{
	pos->x = grid_pos->col * CELL_SIZE_PX;
	pos->y = grid_pos->row * CELL_SIZE_PX;
	return (pos);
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
	for (int i = 0; i < HUMANS_COUNT_INITIAL; i++) {
		Point pos;
		Human *human = create_human(get_random_free_world_pos(game, &pos));
		DA_PUSH(game->humans, human);
	}
}

Seed *
create_random_seed(Game *game)
{
	Point pos;
	Seed_type type = get_random_seed_type();
	return (create_seed(type, get_random_free_world_pos(game, &pos)));
}
void
init_game_seeds(Game *game)
{
	for (int i = 0; i < SEEDS_COUNT_INITIAL; i++) {
		Seed *seed = create_random_seed(game);
		DA_PUSH(game->seeds, seed);
	}
}

Cell *
create_game_cell(Grid_pos *grid_pos)
{
	Cell *cell = scalloc(1, sizeof(Cell));
	cell->grid_pos = *grid_pos;
	return (cell);
}
Cell *
get_set_game_cell(Game *game, Grid_pos *grid_pos)
{
	size_t i;
	Cell *cell;
	DA_FOREACH(game->cells, i) {
		cell = DA_ITEM(game->cells, i);
		if (are_same_grid_poss(&cell->grid_pos, grid_pos))
			return (cell);
	}
	cell = create_game_cell(grid_pos);
	DA_PUSH(game->cells, cell);
	return (cell);
}
void
free_game_cells(Game *game)
{
	size_t i;
	DA_FOREACH(game->cells, i) {
		Cell *cell = DA_ITEM(game->cells, i);
		DA_FREE(cell->humans);
		DA_FREE(cell->seeds);
		free(cell);
	}
	DA_COUNT(game->cells) = 0;
}
void
compute_game_cells(Game *game)
{
	size_t i;
	free_game_cells(game);
	DA_FOREACH(game->humans, i) {
		Human *human = DA_ITEM(game->humans, i);
		if (is_world_pos_visible(game, &human->pos)) {
			Grid_pos grid_pos;
			pos2grid_pos(game, &human->pos, &grid_pos);
			Cell *cell = get_set_game_cell(game, &grid_pos);
			DA_PUSH(cell->humans, human);
		}
	}
	DA_FOREACH(game->seeds, i) {
		Seed *seed = DA_ITEM(game->seeds, i);
		if (is_world_pos_visible(game, &seed->pos)) {
			Grid_pos grid_pos;
			pos2grid_pos(game, &seed->pos, &grid_pos);
			Cell *cell = get_set_game_cell(game, &grid_pos);
			DA_PUSH(cell->seeds, seed);
		}
	}
}

Uint8
get_game_cell_color_alpha(int count, int max_count)
{
	float alpha = logf(1.0f + count) / logf(1.0f + max_count);
	return ((Uint8)(MIN(1.0f, alpha) * 255.0f));
}
typedef struct {
	size_t idx;
	float remainder;
} Color_distribution_remainder_item;
int
compare_color_distribution_remainders(const void *a, const void *b)
{
	const Color_distribution_remainder_item *item_a = a;
	const Color_distribution_remainder_item *item_b = b;
	if (item_a->remainder > item_b->remainder)
		return (-1);
	if (item_a->remainder < item_b->remainder)
		return (1);
	return (0);
}

void
add_color_distribution_item(Color_distribution *distribution,
    Color_distribution_remainder_item *remainders, size_t *remainders_count,
    Uint32 color, float percent,int *distributed)
{
	Color_distribution_item *item = scalloc(1, sizeof(Color_distribution_item));
	float exact = CELL_AREA_PX * percent / 100;
	int count = floorf(exact);
	item->count = count;
	item->color = color;
	DA_PUSH(*distribution, item);
	*distributed += count;
	Color_distribution_remainder_item remainder_item = {
		DA_COUNT(*distribution) - 1,
		exact - count,
	};
	remainders[(*remainders_count)++] = remainder_item;
}
Color_distribution *
get_game_cell_color_distribution(Cell *cell, Color_distribution *distribution)
{
	*distribution = DA_INITIALIZER(Color_distribution);
	size_t humans_count = DA_COUNT(cell->humans);
	size_t seeds_count = DA_COUNT(cell->seeds);
	size_t total_count = seeds_count + humans_count;
	Color_distribution_remainder_item remainders[SEED_TYPES_COUNT + 1];
	size_t remainders_count = 0;
	int distributed = 0;

	if (humans_count > 0) {
		Uint8 alpha = get_game_cell_color_alpha(
			humans_count, HUMANS_SATURATION_COUNT
		    );

		Uint32 color = join_hex_and_alpha(HUMAN_BG, alpha);

		float percent = (float)humans_count / total_count * 100;

		add_color_distribution_item(
			distribution, remainders, &remainders_count, color, percent, &distributed
		    );
	}

	for (int type = 0; type < SEED_TYPES_COUNT; type++) {
		size_t count = 0;
		for (size_t i = 0; i < seeds_count; i++) {
			Seed *seed = DA_ITEM(cell->seeds, i);
			if (seed->type == (Seed_type)type)
				count++;
		}
		if (count == 0)
			continue;
		Uint8 alpha = get_game_cell_color_alpha(
			seeds_count, SEEDS_SATURATION_COUNT
		    );
		Uint32 color = join_hex_and_alpha(seed_configs[type].color, alpha);
		float percent = (float)count / total_count * 100;
		add_color_distribution_item(
			distribution, remainders, &remainders_count, color, percent, &distributed
		    );
	}

	qsort(remainders, remainders_count, sizeof(remainders[0]),
	    compare_color_distribution_remainders);
	int remaining = CELL_AREA_PX - distributed;
	for (int i = 0; i < remaining; i++) {
		size_t idx = remainders[i].idx;
		DA_ITEM(*distribution, idx)->count++;
	}
	return distribution;
}
void
fill_game_cell(Game *game, Cell *cell, Color_distribution *distribution)
{
	size_t i;
	Point cell_screen_pos;
	grid_pos2screen(&cell->grid_pos, &cell_screen_pos);
	int cell_idx = 0;
	DA_FOREACH(*distribution, i) {
		Color_distribution_item *item = DA_ITEM(*distribution, i);
		sdl_set_draw_color(game->renderer, item->color);
		for (int j = 0; j < item->count; j++) {
			int idx = cell_idx;
			Grid_pos grid_pos;
			idx2grid_pos(idx, CELL_SIZE_PX, &grid_pos);
			int x = cell_screen_pos.x + grid_pos.col;
			int y = cell_screen_pos.y + grid_pos.row;
			SDL_Rect rect = {
				x,
				y,
				1,
				1,
			};
			scc(SDL_RenderFillRect(game->renderer, &rect));
			cell_idx++;
		}
	}
}
void
render_game_cell(Game *game, Cell *cell)
{
	Color_distribution color_distribution;
	get_game_cell_color_distribution(cell, &color_distribution);
	fill_game_cell(game, cell, &color_distribution);
	size_t i;
	DA_FREE_ITEMS(color_distribution, i);
	DA_FREE(color_distribution);
}
void
render_game_cells(Game *game)
{
	size_t i;
	DA_FOREACH(game->cells, i) {
		render_game_cell(game, DA_ITEM(game->cells, i));
	}
}

static bool cam_touched = false;
void
set_game_cam(Game *game, int x, int y)
{
	game->cam = (Point){x, y};
	compute_game_cells(game);
}
void
update_game_cam(Game *game, int diff_x, int diff_y)
{
	set_game_cam(game, game->cam.x + diff_x, game->cam.y + diff_y);
}
void
align_cam(Game *game)
{
	set_game_cam(game, 0, 0);
}
void
center_cam(Game *game)
{
	Point cam_pos;
	Point parent_pos = {0, 0};
	Size child_size = {
		.w = px2world(game, game->win_size.w),
		.h = px2world(game, game->win_size.h),
	};
	get_centered_rect_origin(&parent_pos, &game->size, &child_size, &cam_pos);
	set_game_cam(game, cam_pos.x, cam_pos.y);
}
void
init_game_cam(Game *game)
{
	center_cam(game);
}

void
handle_game_panning(Game *game, Sint32 diff_x, Sint32 diff_y)
{
	update_game_cam(game, diff_x * game->cell_size / CELL_SIZE_PX,
	    diff_y * game->cell_size / CELL_SIZE_PX);
	cam_touched = true;
}
void
set_game_mouse_pos(Game *game, Sint32 x, Sint32 y)
{
	game->mouse_pos = (Point){x, y};
}

void
handle_game_mouse_button_down(Game *game, Sint32 x, Sint32 y)
{
	set_game_mouse_pos(game, x, y);
}

void
handle_game_mouse_move_button_left(Game *game, Sint32 x, Sint32 y)
{
	handle_game_panning(game, game->mouse_pos.x - x, game->mouse_pos.y - y);
	set_game_mouse_pos(game, x, y);
}
void
handle_game_mouse_move(Game *game, Sint32 x, Sint32 y)
{
	set_game_mouse_pos(game, x, y);
}

void
set_game_win_size(Game *game, int win_w, int win_h)
{
	game->win_size = (Size){win_w, win_h};
	game->grid_size = (Grid_size){win_h / CELL_SIZE_PX, win_w / CELL_SIZE_PX};
	if (!cam_touched)
		center_cam(game);
}
void
update_game_win_size(Game *game, int win_w, int win_h)
{
	set_game_win_size(game, win_w, win_h);
	compute_game_cells(game);
}
void
update_game_cell_size(Game *game, int cell_size)
{
	Point world_pos_before_zoom;
	screen2world(game, &game->mouse_pos, &world_pos_before_zoom);
	game->cell_size = cell_size;
	Point world_pos_after_zoom;
	screen2world(game, &game->mouse_pos, &world_pos_after_zoom);
	update_game_cam(game, world_pos_before_zoom.x - world_pos_after_zoom.x,
	    world_pos_before_zoom.y - world_pos_after_zoom.y);
	cam_touched = true;
	compute_game_cells(game);
}
void
zoom_game_in(Game *game)
{
	update_game_cell_size(game, (int)ceilf(game->cell_size * ZOOM_IN_MULT));
}
void
zoom_game_out(Game *game)
{
	update_game_cell_size(game, (int)ceilf(game->cell_size * ZOOM_OUT_MULT));
}
void
zoom_game(Game *game, Sint32 diff_y)
{
	if (diff_y > 0)
		zoom_game_out(game);
	else
		zoom_game_in(game);
}
void
handle_game_mouse_wheel(Game *game, Sint32 diff_y)
{
	zoom_game(game, diff_y);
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
	case SDLK_f:
		align_cam(game);
		break;
	case SDLK_c:
		center_cam(game);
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
init_game(Game *game, SDL_Renderer *renderer, int win_w, int win_h)
{
	game->renderer = renderer;
	game->seeds = DA_INITIALIZER(Seeds);
	game->humans = DA_INITIALIZER(Humans);
	game->cells = DA_INITIALIZER(Cells);
	set_game_win_size(game, win_w, win_h);
	game->size = (Size){GAME_W, GAME_H};
	game->cell_size = CELL_SIZE_INITIAL;
	game->is_paused = false;
	game->tick_total = 0;
	game->tick = 0;
	game_set_ups(game, UPS_DEFAULT);
	set_game_mouse_pos(game, 0, 0);
#ifndef NDEBUG
	game->is_stats = true;
#else
	game->is_stats = false;
#endif /* DEBUG */
	init_game_cam(game);
	init_game_seeds(game);
	init_game_humans(game);
	compute_game_cells(game);
}

void
update_game(Game *game, Uint32 dt)
{
	if (!game->is_paused)
		game_tick(game, dt);
}

void
fill_game_world(Game *game)
{
	Point world_tl = {0, 0};
	Point world_br = {game->size.w, game->size.h};
	Point screen_tl;
	Point screen_br;
	pos2screen(game, &world_tl, &screen_tl);
	pos2screen(game, &world_br, &screen_br);
	int left = MAX(0, screen_tl.x);
	int top = MAX(0, screen_tl.y);
	int right = MIN(game->win_size.w, screen_br.x);
	int bottom = MIN(game->win_size.h, screen_br.y);
	if (left >= right || top >= bottom)
		return;
	SDL_Rect rect = {
		.x = left,
		.y = top,
		.w = right - left,
		.h = bottom - top,
	};
	sdl_set_draw_color(game->renderer, GAME_BG);
	scc(SDL_RenderFillRect(game->renderer, &rect));
}
void
render_game_world(Game *game)
{
	fill_game_world(game);
	render_game_cells(game);
}
void
render_game(Game *game, SDL_Renderer *renderer)
{
	sdl_set_draw_color(renderer, LOCKED_BG);
	scc(SDL_RenderClear(renderer));
	render_game_world(game);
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
free_game_seeds(Game *game)
{
	size_t i;
	DA_FOREACH(game->seeds, i) {
		free_seed(DA_ITEM(game->seeds, i));
	}
	DA_FREE(game->seeds);
}
void
free_game(Game *game)
{
	free_game_humans(game);
	free_game_seeds(game);
	free_game_cells(game);
	DA_FREE(game->cells);
}
