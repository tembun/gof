#include <SDL2/SDL.h>

#include <err.h>

#include "utils.h"

#define SDL_ERR() do { err(1, "SDL error: %s\n", SDL_GetError()); } while (0);

int
scc(int code)
{
	if (code < 0)
		SDL_ERR();
	return (code);
}

void *
scp(void *p)
{
	if (p == NULL)
		SDL_ERR();
	return (p);
}

int
sdl_set_draw_color(SDL_Renderer *renderer, Uint32 hex)
{
	Uint8 r, g, b, a;

	get_color_components(hex, &r, &g, &b, &a);
	return (scc(SDL_SetRenderDrawColor(renderer, r, g, b, a)));
}

void
init_sdl(SDL_Window **win, SDL_Renderer **renderer)
{
	scc(SDL_Init(SDL_INIT_VIDEO));
	atexit(SDL_Quit);
	*win = scp(SDL_CreateWindow("Game Of Fruits", 0, 0,
		800, 600, SDL_WINDOW_RESIZABLE));
	*renderer = scp(SDL_CreateRenderer(*win, -1, SDL_RENDERER_ACCELERATED));
}
