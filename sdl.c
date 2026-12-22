#include <SDL2/SDL.h>

#include <err.h>
#include <stdbool.h>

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

void
init_sdl(SDL_Window **win, SDL_Renderer **renderer)
{
	scc(SDL_Init(SDL_INIT_VIDEO));
	atexit(SDL_Quit);
	*win = scp(SDL_CreateWindow("Game Of Fruits", 0, 0,
		800, 600, SDL_WINDOW_RESIZABLE));
	*renderer = scp(SDL_CreateRenderer(*win, -1, SDL_RENDERER_ACCELERATED));
}

void
sdl_main_loop(SDL_Window *win, SDL_Renderer *renderer)
{
	bool quit = false;
	while (!quit) {
		SDL_Event ev;
		while (SDL_PollEvent(&ev)) {
			switch (ev.type) {
			case SDL_QUIT:
				quit = 1;
				break;
			default:
				break;
			}
		}
		scc(SDL_SetRenderDrawColor(renderer, 10, 60, 70, 255));
		scc(SDL_RenderClear(renderer));
		SDL_RenderPresent(renderer);
	}
	SDL_Quit();
}
