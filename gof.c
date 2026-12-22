/*
 * gof -- Game of Fruits
 */

#include <SDL2/SDL.h>

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "sdl.h"

int
main(int argc, char **argv)
{
	scc(SDL_Init(SDL_INIT_VIDEO));
	atexit(SDL_Quit);
	const SDL_Window *win = scp(SDL_CreateWindow("Game Of Fruits", 0, 0,
		800, 600, SDL_WINDOW_RESIZABLE));
	SDL_Renderer *renderer = scp(SDL_CreateRenderer(win, -1,
		SDL_RENDERER_ACCELERATED));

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

	return (0);
}
