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
main_loop(SDL_Renderer *renderer, Game *game)
{
	bool quit = false;
	Uint32 prev_t = SDL_GetTicks();
	Sint32 prev_x = 0;
	Sint32 prev_y = 0;
	while (!quit) {
		SDL_Event ev;
		Uint32 current_t = SDL_GetTicks();
		Uint32 dt = current_t - prev_t;
		prev_t = current_t;
		while (SDL_PollEvent(&ev)) {
			switch (ev.type) {
			case SDL_QUIT:
				quit = 1;
				break;
			case SDL_KEYDOWN: {
				SDL_Keysym keysym = ev.key.keysym;
				switch (keysym.sym) {
				case SDLK_q:
					quit = 1;
					break;
				default:
					handle_game_keypress(game, keysym.sym, keysym.mod);
					break;
				}
				break;
			}
			case SDL_MOUSEBUTTONDOWN:
				prev_x = ev.button.x;
				prev_y = ev.button.y;
				break;
			case SDL_MOUSEMOTION:
				switch (ev.button.button) {
				case SDL_MOUSE_BUTTON_LEFT:
					handle_game_panning(game, prev_x - ev.button.x,
					    prev_y - ev.button.y);
					prev_x = ev.button.x;
					prev_y = ev.button.y;
					break;
				default:
					break;
				}
				break;
			case SDL_MOUSEWHEEL:
				handle_game_mouse_wheel(game, ev.wheel.y);
				break;
			case SDL_WINDOWEVENT:
				switch (ev.window.event) {
				case SDL_WINDOWEVENT_RESIZED: {
					int win_w = ev.window.data1;
					int win_h = ev.window.data2;
					update_game_win_size(game, win_w, win_h);
					break;
				}
				default:
					break;
				}
				break;
			default:
				break;
			}
		}
		update_game(game, dt);
		render_game(game, renderer);
		SDL_RenderPresent(renderer);
	}
}

int
main(void)
{
	SDL_Window *win;
	SDL_Renderer *renderer;
	init_sdl(&win, &renderer);
	Game game;
	int win_w, win_h;
	SDL_GetWindowSize(win, &win_w, &win_h);
	init_game(&game, renderer, win_w, win_h);
	main_loop(renderer, &game);
	free_game(&game);
	free_sdl();
	return (0);
}
