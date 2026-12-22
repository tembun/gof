#include <SDL2/SDL.h>

#include "game.h"
#include "sdl.h"

void
render_game(SDL_Renderer *renderer)
{
	sdl_set_draw_color(renderer, GAME_BG);
	scc(SDL_RenderClear(renderer));
}
