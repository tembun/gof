#ifndef SDL_H_
#define SDL_H_
#include "SDL2/SDL.h"

typedef enum {
	TEXT_POS_TOPLEFT,
	TEXT_POS_TOPRIGHT,
	TEXT_POS_BOTTOMLEFT,
	TEXT_POS_BOTTOMRIGHT,
} SDL_text_pos;

typedef Uint32 Uint24;

#define SDL_MOUSE_BUTTON_LEFT 1

int scc(int code);
void *scp(void *p);
int sdl_set_draw_color(SDL_Renderer *renderer, Uint32 hex);
int sdl_render_text_xy(SDL_Renderer *renderer, const char str[], Uint32 color, int x, int y);
int sdl_render_text_pos(SDL_Renderer *renderer, const char str[], Uint32 color, SDL_text_pos pos);
void init_sdl(SDL_Window **win, SDL_Renderer **renderer);
void free_sdl(void);
#endif /* SDL_H_ */
