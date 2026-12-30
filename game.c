#include <SDL2/SDL.h>

#include <math.h>
#include <stdbool.h>

#include "config.h"
#include "game.h"
#include "sdl.h"
#include "tick.h"
#include "utils.h"

typedef struct {
	int count;
	Uint32 color;
} Color_distribution_item;
DA_STRUCT(Color_distribution, Color_distribution_item);

static bool
toggle_stats(Game *game)
{
	return (game->is_stats = !game->is_stats);
}
static void
render_stats(Game *game)
{
	const size_t str_sz = 128;
	Rect text_rect;

	char tick_str[str_sz];
	tick2time_calendar_str(game->tick, tick_str, str_sz);
	bool tick_str_rendered = sdl_render_text_pos(game->renderer, tick_str,
	    GAME_STATS_FG, TEXT_POS_TOPLEFT, &text_rect);
	if (tick_str_rendered) {
		char biota_str[str_sz];
		snprintf(biota_str, str_sz, "Humans: %zu, seeds: %zu",
		    DA_COUNT(game->humans), DA_COUNT(game->seeds));
#define STATS_GAP 10
		int x = text_rect.pos.x;
		int y = text_rect.pos.y + text_rect.size.h + STATS_GAP;
		sdl_render_text_xy(game->renderer, biota_str, GAME_STATS_FG, x, y);
	}

	char ups_time_str[str_sz];
	unit2time_str(game->ups, ups_time_str, str_sz);
	char ups_str[str_sz];
	snprintf(ups_str, str_sz, "Per second: %s", ups_time_str);
	sdl_render_text_pos(game->renderer, ups_str, GAME_STATS_FG, TEXT_POS_TOPRIGHT, NULL);

	char cell_size_str[str_sz];
	snprintf(cell_size_str, str_sz, "World: %dx%d, 1 cell = %d m", game->size.w,
	    game->size.h, game->cell_size);
	sdl_render_text_pos(game->renderer, cell_size_str, GAME_STATS_FG, TEXT_POS_BOTTOMRIGHT, NULL);

	char cam_str[str_sz];
	snprintf(cam_str, str_sz, "Offset: (%d, %d)", game->cam.x, game->cam.y);
	sdl_render_text_pos(game->renderer, cam_str, GAME_STATS_FG, TEXT_POS_BOTTOMLEFT, NULL);
}

static bool
toggle_pause(Game *game)
{
	return (game->is_paused = !game->is_paused);
}

static void
set_ups(Game *game, int ups)
{
	int new_ups = ups;
	if (new_ups <= 0) {
		if (game->ups < UPS_DAYWISE_THRESHOLD)
			new_ups = UPS_DAYWISE_STEP_SMALL;
		else
			new_ups = UPS_STEP_SMALL;
	} else if (game->ups < UPS_DAYWISE_THRESHOLD && new_ups > UPS_DAYWISE_THRESHOLD)
		new_ups = UPS_DAYWISE_THRESHOLD;
	game->ups = new_ups;
	game->tps = unit2tick(game->ups);
}
static void
inc_ups(Game *game, int inc)
{
	set_ups(game, game->ups + inc);
}
static void
inc_ups_small(Game *game)
{
	inc_ups(game, game->ups < UPS_DAYWISE_THRESHOLD ?
	    UPS_DAYWISE_STEP_SMALL : UPS_STEP_SMALL);
}
static void
dec_ups_small(Game *game)
{
	inc_ups(game, -(game->ups <= UPS_DAYWISE_THRESHOLD ?
		UPS_DAYWISE_STEP_SMALL : UPS_STEP_SMALL));
}
static void
inc_ups_big(Game *game)
{
	inc_ups(game, game->ups < UPS_DAYWISE_THRESHOLD ?
	    UPS_DAYWISE_STEP_BIG : UPS_STEP_BIG);
}
static void
dec_ups_big(Game *game)
{
	inc_ups(game, -(game->ups <= UPS_DAYWISE_THRESHOLD ?
		UPS_DAYWISE_STEP_BIG : UPS_STEP_BIG));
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
static int
px2world(Game *game, int px)
{
	return (floorf((float)px / CELL_SIZE_PX) * game->cell_size);
}
static Point *
screen2world(Game *game, Point *screen_pos, Point *world_pos)
{
	world_pos->x = px2world(game, screen_pos->x);
	world_pos->y = px2world(game, screen_pos->y);
	return (world_pos);
}
static bool
is_world_pos_visible(Game *game, Point *pos)
{
	int rightmost_x = game->cam.x + px2world(game, game->win_size.w);
	int bottommost_y = game->cam.y + px2world(game, game->win_size.h);
	return (pos->x >= game->cam.x && pos->y >= game->cam.y && pos->x <=
	    rightmost_x && pos->y <= bottommost_y);
}
bool
is_world_pos_valid(Game *game, Point *pos)
{
	return (pos->x >= 0 && pos->x <= game->size.w && pos->y >=0 &&
	    pos->y <= game->size.h);
}
static Point *
get_random_world_pos(Game *game, Point *pos)
{
	pos->x = rand_int(0, game->size.w);
	pos->y = rand_int(0, game->size.h);
	return (pos);
}
static Point *
get_random_free_world_pos(Game *game, Point *pos)
{
	do {
		get_random_world_pos(game, pos);
	} while (!is_world_pos_free(game, pos));
	return (pos);
}
static Point *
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
static Grid_pos *
_screen2grid_pos(Point *screen_pos, Grid_pos *grid_pos)
{
	grid_pos->row = floorf(screen_pos->y / CELL_SIZE_PX);
	grid_pos->col = floorf(screen_pos->x / CELL_SIZE_PX);
	return (grid_pos);
}
static Grid_pos *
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
static Grid_pos *
pos2grid_pos(Game *game, Point *pos, Grid_pos *grid_pos)
{
	Point screen_pos;
	pos2screen(game, pos, &screen_pos);
	return (screen2grid_pos(game, &screen_pos, grid_pos));
}
static Point *
grid_pos2screen(Grid_pos *grid_pos, Point *pos)
{
	pos->x = grid_pos->col * CELL_SIZE_PX;
	pos->y = grid_pos->row * CELL_SIZE_PX;
	return (pos);
}

static void
init_humans(Game *game)
{
	for (int i = 0; i < HUMANS_COUNT_INITIAL; i++) {
		Point pos;
		Human *human = create_human(get_random_free_world_pos(game, &pos));
		DA_PUSH(game->humans, human);
	}
}

static Seed *
create_random_seed(Game *game)
{
	Point pos;
	Seed_type type = get_random_seed_type();
	return (create_seed(type, get_random_free_world_pos(game, &pos)));
}
static void
init_seeds(Game *game)
{
	for (int i = 0; i < SEEDS_COUNT_INITIAL; i++) {
		Seed *seed = create_random_seed(game);
		DA_PUSH(game->seeds, seed);
	}
}

static Cell *
create_cell(Grid_pos *grid_pos)
{
	Cell *cell = scalloc(1, sizeof(Cell));
	cell->grid_pos = *grid_pos;
	return (cell);
}
static Cell *
get_set_cell(Game *game, Grid_pos *grid_pos)
{
	size_t i;
	Cell *cell;
	DA_FOREACH(game->cells, i) {
		cell = DA_ITEM(game->cells, i);
		if (are_same_grid_poss(&cell->grid_pos, grid_pos))
			return (cell);
	}
	cell = create_cell(grid_pos);
	DA_PUSH(game->cells, cell);
	return (cell);
}
static void
free_cells(Game *game)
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
	free_cells(game);
	DA_FOREACH(game->humans, i) {
		Human *human = DA_ITEM(game->humans, i);
		if (is_world_pos_visible(game, &human->pos)) {
			Grid_pos grid_pos;
			pos2grid_pos(game, &human->pos, &grid_pos);
			Cell *cell = get_set_cell(game, &grid_pos);
			DA_PUSH(cell->humans, human);
		}
	}
	DA_FOREACH(game->seeds, i) {
		Seed *seed = DA_ITEM(game->seeds, i);
		if (is_world_pos_visible(game, &seed->pos)) {
			Grid_pos grid_pos;
			pos2grid_pos(game, &seed->pos, &grid_pos);
			Cell *cell = get_set_cell(game, &grid_pos);
			DA_PUSH(cell->seeds, seed);
		}
	}
}

static Uint8
get_cell_color_alpha(int count, int max_count)
{
	float alpha = logf(1.0f + count) / logf(1.0f + max_count);
	return ((Uint8)(MIN(1.0f, alpha) * 255.0f));
}
typedef struct {
	size_t idx;
	float remainder;
} Color_distribution_remainder_item;
static int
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

static void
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
static Color_distribution *
get_cell_color_distribution(Game *game, Cell *cell, Color_distribution *distribution)
{
	*distribution = DA_INITIALIZER(Color_distribution);
	size_t humans_count = DA_COUNT(cell->humans);
	size_t seeds_count = DA_COUNT(cell->seeds);
	size_t total_count = seeds_count + humans_count;
	Color_distribution_remainder_item remainders[SEED_TYPES_COUNT + 1];
	size_t remainders_count = 0;
	int distributed = 0;


	size_t sleeping_humans_count = 0;
	size_t awake_humans_count = 0;
	for (size_t i = 0; i < humans_count; i++) {
		Human *human = DA_ITEM(cell->humans, i);
		if (human->state == HUMAN_STATE_SLEEP)
			sleeping_humans_count++;
		else
			awake_humans_count++;
	}
#define ADD_HUMAN_DISTRIBUTION(count, bg_color)			\
	do {								\
		if ((count) > 0) {					\
			Uint8 alpha = get_cell_color_alpha((count), HUMANS_SATURATION_COUNT); \
			Uint32 color = join_hex_and_alpha((bg_color), alpha); \
			float percent = (float)(count) / total_count * 100; \
			add_color_distribution_item(distribution, remainders, &remainders_count, \
			    color, percent, &distributed);		\
		}							\
	} while (0)

	/*
	 * When tps is too high the sleep indicators stop making sense, since
	 * they turn into constant blinking.
	 */
	if (game->tps <= time2tick(&day) * max_tps_days_for_sleep_indicators) {
		ADD_HUMAN_DISTRIBUTION(awake_humans_count, HUMAN_BG);
		ADD_HUMAN_DISTRIBUTION(sleeping_humans_count, HUMAN_SLEEP_BG);
	} else {
		ADD_HUMAN_DISTRIBUTION(
			awake_humans_count + sleeping_humans_count, HUMAN_BG);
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
		Uint8 alpha = get_cell_color_alpha(seeds_count, SEEDS_SATURATION_COUNT);
		Uint32 color = join_hex_and_alpha(seed_configs[type].color, alpha);
		float percent = (float)count / total_count * 100;
		add_color_distribution_item(distribution, remainders, &remainders_count,
		    color, percent, &distributed);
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
static void
fill_cell(Game *game, Cell *cell, Color_distribution *distribution)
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
static void
render_cell(Game *game, Cell *cell)
{
	Color_distribution color_distribution;
	get_cell_color_distribution(game, cell, &color_distribution);
	fill_cell(game, cell, &color_distribution);
	size_t i;
	DA_FREE_ITEMS(color_distribution, i);
	DA_FREE(color_distribution);
}
static void
render_cells(Game *game)
{
	size_t i;
	DA_FOREACH(game->cells, i) {
		render_cell(game, DA_ITEM(game->cells, i));
	}
}

static bool cam_touched = false;
static void
set_cam(Game *game, int x, int y)
{
	game->cam = (Point){x, y};
	compute_game_cells(game);
}
static void
update_cam(Game *game, int diff_x, int diff_y)
{
	set_cam(game, game->cam.x + diff_x, game->cam.y + diff_y);
}
static void
align_cam(Game *game)
{
	set_cam(game, 0, 0);
}
static void
center_cam(Game *game)
{
	Point cam_pos;
	Point parent_pos = {0, 0};
	Size child_size = {
		.w = px2world(game, game->win_size.w),
		.h = px2world(game, game->win_size.h),
	};
	get_centered_rect_origin(&parent_pos, &game->size, &child_size, &cam_pos);
	set_cam(game, cam_pos.x, cam_pos.y);
}
static void
init_cam(Game *game)
{
	center_cam(game);
}

static void
handle_panning(Game *game, Sint32 diff_x, Sint32 diff_y)
{
	update_cam(game, diff_x * game->cell_size / CELL_SIZE_PX,
	    diff_y * game->cell_size / CELL_SIZE_PX);
	cam_touched = true;
}
static void
set_mouse_pos(Game *game, Sint32 x, Sint32 y)
{
	game->mouse_pos = (Point){x, y};
}

void
handle_game_mouse_button_down(Game *game, Sint32 x, Sint32 y)
{
	set_mouse_pos(game, x, y);
}

void
handle_game_mouse_move_button_left(Game *game, Sint32 x, Sint32 y)
{
	handle_panning(game, game->mouse_pos.x - x, game->mouse_pos.y - y);
	set_mouse_pos(game, x, y);
}
void
handle_game_mouse_move(Game *game, Sint32 x, Sint32 y)
{
	set_mouse_pos(game, x, y);
}

static void
set_win_size(Game *game, int win_w, int win_h)
{
	game->win_size = (Size){win_w, win_h};
	game->grid_size = (Grid_size){win_h / CELL_SIZE_PX, win_w / CELL_SIZE_PX};
	if (!cam_touched)
		center_cam(game);
}
void
update_game_win_size(Game *game, int win_w, int win_h)
{
	set_win_size(game, win_w, win_h);
	compute_game_cells(game);
}
static void
update_cell_size(Game *game, int cell_size)
{
	Point world_pos_before_zoom;
	screen2world(game, &game->mouse_pos, &world_pos_before_zoom);
	game->cell_size = cell_size;
	Point world_pos_after_zoom;
	screen2world(game, &game->mouse_pos, &world_pos_after_zoom);
	update_cam(game, world_pos_before_zoom.x - world_pos_after_zoom.x,
	    world_pos_before_zoom.y - world_pos_after_zoom.y);
	cam_touched = true;
	compute_game_cells(game);
}
static void
zoom_in(Game *game)
{
	update_cell_size(game, (int)ceilf(game->cell_size * ZOOM_IN_MULT));
}
static void
zoom_out(Game *game)
{
	update_cell_size(game, (int)ceilf(game->cell_size * ZOOM_OUT_MULT));
}
static void
zoom(Game *game, Sint32 diff_y)
{
	if (diff_y > 0)
		zoom_out(game);
	else
		zoom_in(game);
}
void
handle_game_mouse_wheel(Game *game, Sint32 diff_y)
{
	zoom(game, diff_y);
}

void
handle_game_keypress(Game *game, SDL_Keycode key, SDL_Keymod mod)
{
	switch (key) {
	case SDLK_SPACE:
		toggle_pause(game);
		break;
	case SDLK_v:
		toggle_stats(game);
		break;
	case SDLK_f:
		align_cam(game);
		break;
	case SDLK_c:
		center_cam(game);
		break;
	case SDLK_UP:
		if (mod == KMOD_LSHIFT)
			inc_ups_big(game);
		else
			inc_ups_small(game);
		break;
	case SDLK_DOWN:
		if (mod == KMOD_LSHIFT)
			dec_ups_big(game);
		else
			dec_ups_small(game);
		break;
	default:
		break;
	}
}

void
set_human_pos(Game *game, Human *human, Point *pos)
{
	human->pos = *pos;
	game->need_compute_cells = true;
}
bool
move_human_towards(Game *game, Human *human, Point *target)
{
	Point pos;
	bool moved = offset_pos_towards(&human->pos, target, human->speed, &pos);
	set_human_pos(game, human, &pos);
	return (moved);
}

void
init_game(Game *game, SDL_Renderer *renderer, int win_w, int win_h)
{
	game->renderer = renderer;
	game->seeds = DA_INITIALIZER(Seeds);
	game->humans = DA_INITIALIZER(Humans);
	game->cells = DA_INITIALIZER(Cells);
	set_win_size(game, win_w, win_h);
	game->size = (Size){GAME_W, GAME_H};
	game->cell_size = CELL_SIZE_INITIAL;
	game->is_paused = false;
	game->tick_total = 0;
	game->tick = 0;
	set_ups(game, UPS_DEFAULT);
	set_mouse_pos(game, 0, 0);
#ifndef NDEBUG
	game->is_stats = true;
#else
	game->is_stats = false;
#endif /* DEBUG */
	init_cam(game);
	init_seeds(game);
	init_humans(game);
	compute_game_cells(game);
}

void
update_game(Game *game, Uint32 dt)
{
	if (!game->is_paused)
		game_tick(game, dt);
}

static void
fill_world(Game *game)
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
static void
render_world(Game *game)
{
	fill_world(game);
	render_cells(game);
}
void
render_game(Game *game)
{
	sdl_set_draw_color(game->renderer, LOCKED_BG);
	scc(SDL_RenderClear(game->renderer));
	render_world(game);
	if (game->is_stats)
		render_stats(game);
}

static void
free_humans(Game *game)
{
	size_t i;
	DA_FOREACH(game->humans, i) {
		free_human(DA_ITEM(game->humans, i));
	}
	DA_FREE(game->humans);
}
static void
free_seeds(Game *game)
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
	free_humans(game);
	free_seeds(game);
	free_cells(game);
	DA_FREE(game->cells);
}
