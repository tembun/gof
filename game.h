#ifndef GAME_H_
#define GAME_H_
#include <SDL2/SDL.h>

#include "seed.h"
#include "human.h"
#include "utils.h"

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
	bool need_compute_cells;
} Game;

void compute_game_cells(Game *game);
void set_human_pos(Game *game, Human *human, Point *pos);
bool move_human_towards(Game *game, Human *human, Point *target);
void init_game(Game *game, SDL_Renderer *renderer, int win_w, int win_h);
bool is_world_pos_valid(Game *game, Point *pos);
bool is_world_pos_free(Game *game, Point *pos);
void update_game_win_size(Game *game, int win_w, int win_h);
void handle_game_keypress(Game *game, SDL_Keycode key, SDL_Keymod mod);
void handle_game_mouse_wheel(Game *game, Sint32 diff_y);
void handle_game_mouse_button_down(Game *game, Sint32 x, Sint32 y);
void handle_game_mouse_move_button_left(Game *game, Sint32 x, Sint32 y);
void handle_game_mouse_move(Game *game, Sint32 x, Sint32 y);
void update_game(Game *game, Uint32 dt);
void render_game(Game *game);
void free_game(Game *game);
#endif /* GAME_H_ */
