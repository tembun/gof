/*
 * gof -- Game of Fruits
 */

#include <SDL2/SDL.h>

#include <stdio.h>
#include <stdlib.h>

#include "sdl.h"

int
main(int argc, char **argv)
{
	SDL_Window *win;
	SDL_Renderer *renderer;
	init_sdl(&win, &renderer);
	sdl_main_loop(win, renderer);
	return (0);
}
