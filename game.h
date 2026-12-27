#ifndef GAME_H_
#define GAME_H_
#include <SDL2/SDL.h>

#include "seed.h"
#include "human.h"
#include "utils.h"

#define LOCKED_BG 0xCCCCCCFF
#define GAME_BG 0xC1E6B0FF
#define GAME_STATS_FG 0xFF00FFFF
#define HUMAN_BG 0x000000

/* TODO: make width and height customizable (via text input). */
#define GAME_W 30000		/* In meters */
#define GAME_H 30000		/* In meters */
#define TICK_UNIT 30			/* Amount of minutes in one tick */
#define UPS_DEFAULT time_convert(1, TIME_D, TIME_M)
#define UPS_STEP_SMALL UPS_DEFAULT
#define UPS_STEP_BIG (UPS_STEP_SMALL) * 100
/* TODO: make initial seeds and humans count customizable (via text input). */
#define SEEDS_COUNT_INITIAL 750
#define HUMANS_COUNT_INITIAL 150
#define SEEDS_SATURATION_COUNT 50
#define HUMANS_SATURATION_COUNT 4

#define CELL_SIZE_PX 5
#define CELL_AREA_PX CELL_SIZE_PX * CELL_SIZE_PX
#define CELL_SIZE_INITIAL 150

#define ZOOM_FACTOR 0.1
#define ZOOM_IN_MULT (1.0f + ZOOM_FACTOR)
#define ZOOM_OUT_MULT (1.0f - ZOOM_FACTOR)

DA_STRUCT(Humans, Human);

DA_STRUCT(Seeds, Seed);

typedef struct {
	Grid_pos grid_pos;
	Humans humans;
	Seeds seeds;
} Cell;
DA_STRUCT(Cells, Cell);

typedef struct {
	SDL_Renderer *renderer;
	Size win_size;		/* Window size */
	Point mouse_pos;	/* Current pointer position */
	Size size;		/* World size in meters */
	Point cam;		/* Position of the "camera" */
	Cells cells;		/* Currently visible cells */
	int cell_size;		/* Cell size in meters */
	Grid_size grid_size;	/* How many cell rows and columns on the screen */
	bool is_paused;
	float tick_total;
	int tick;
	int ups;		/* Units per second */
	int tps;		/* Tick per second */
	bool is_stats;		/* Are stats visible on the screen */
	Humans humans;		/* All humans in the world */
	Seeds seeds;		/* All seeds in the world */
} Game;

int tick2unit(int tick);
int unit2tick(int unit);
bool unit2time(int unit, Time *time);
bool unit2time_str(int unit, char *str, size_t str_sz);
bool unit2time_calendar_str(int unit, char *str, size_t str_sz);
bool tick2time(int tick, Time *time);
bool tick2time_str(int tick, char *str, size_t str_sz);
bool tick2time_calendar_str(int tick, char *str, size_t str_sz);
void update_game_win_size(Game *game, int win_w, int win_h);
void init_game(Game *game, SDL_Renderer *renderer, int win_w, int win_h);
void game_tick(Game *game, Uint32 dt);
void handle_game_keypress(Game *game, SDL_Keycode key, SDL_Keymod mod);
void handle_game_panning(Game *game, Sint32 diff_x, Sint32 diff_y);
void handle_game_mouse_wheel(Game *game, Sint32 diff_y);
void handle_game_mouse_button_down(Game *game, Sint32 x, Sint32 y);
void handle_game_mouse_move_button_left(Game *game, Sint32 x, Sint32 y);
void handle_game_mouse_move(Game *game, Sint32 x, Sint32 y);
void update_game(Game *game, Uint32 dt);
void render_game(Game *game, SDL_Renderer *renderer);
void free_game(Game *game);
#endif /* GAME_H_ */
