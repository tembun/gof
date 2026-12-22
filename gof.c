/*
 * gof -- Game of Fruits
 */

#include <SDL2/SDL.h>

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "game.h"
#include "sdl.h"

void
main_loop(SDL_Window *win, SDL_Renderer *renderer)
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
		render_game(renderer);
		SDL_RenderPresent(renderer);
	}
	SDL_Quit();
}

int
main(int argc, char **argv)
{
	SDL_Window *win;
	SDL_Renderer *renderer;
	init_sdl(&win, &renderer);
	main_loop(win, renderer);
	return (0);
}
