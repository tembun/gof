#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

#include <err.h>
#include <stdbool.h>

#include "sdl.h"
#include "utils.h"

#define SDL_ERR() do { err(1, "SDL error: %s\n", SDL_GetError()); } while (0);

/*
 * Main font is used everywhere in the app (for simplicity).
 */
#define MAIN_FONT_NAME "TerminusBold.ttf"
static const char *main_font_path = "assets/fonts/" MAIN_FONT_NAME;
static const int main_font_size = 32;
static TTF_Font *main_font = NULL;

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
get_sdl_color(Uint32 hex, SDL_Color *color)
{
	get_color_components(hex, &(color->r), &(color->g), &(color->b), &(color->a));
}

SDL_Texture *
sdl_get_text_texture(SDL_Renderer *renderer, SDL_Surface **surface, const char str[], Uint32 hex)
{
	SDL_Color color;
	get_sdl_color(hex, &color);
	scp(*surface = TTF_RenderUTF8_Blended(main_font, str, color));
	return (scp(SDL_CreateTextureFromSurface(renderer, *surface)));
}
int
sdl_render_text_texture(SDL_Renderer *renderer, SDL_Texture *texture,
    SDL_Surface *surface, int x, int y)
{
	SDL_Rect dst = {x, y, surface->w, surface->h};
	return (scc(SDL_RenderCopy(renderer, texture, NULL, &dst)));
}
bool
sdl_render_text_xy(SDL_Renderer *renderer, const char str[], Uint32 hex, int x, int y)
{
	SDL_Surface *surface = NULL;
	SDL_Texture *texture = sdl_get_text_texture(renderer, &surface, str, hex);
	int result = sdl_render_text_texture(renderer, texture, surface, x, y);
	SDL_FreeSurface(surface);
	SDL_DestroyTexture(texture);
	return (result >= 0);
}
bool
sdl_render_text_pos(SDL_Renderer *renderer, const char str[], Uint32 hex, SDL_text_pos pos, Rect *text_rect)
{
	int x, y, w, h;
	const int padding = 10;
	SDL_Surface *surface = NULL;
	SDL_Texture *texture = sdl_get_text_texture(renderer, &surface, str, hex);
	SDL_GetWindowSize(SDL_RenderGetWindow(renderer), &w, &h);
	int max_x = w - padding - surface->w;
	int max_y = h - padding - surface->h;
	switch (pos) {
	case TEXT_POS_TOPLEFT:
		x = padding;
		y = padding;
		break;
	case TEXT_POS_TOPRIGHT:
		x = max_x;
		y = padding;
		break;
	case TEXT_POS_BOTTOMLEFT:
		x = padding;
		y = max_y;
		break;
	case TEXT_POS_BOTTOMRIGHT:
		x = max_x;
		y = max_y;
		break;
	}
	int result = sdl_render_text_texture(renderer, texture, surface, x, y);
	if (result >= 0 && text_rect != NULL) {
		text_rect->pos.x = x;
		text_rect->pos.y = y;
		text_rect->size.w = surface->w;
		text_rect->size.h = surface->h;
	}
	SDL_FreeSurface(surface);
	SDL_DestroyTexture(texture);
	return (result >= 0);
}

void
init_main_font(void)
{
	if (TTF_Init() < 0)
		err(1, "TTF_Init(): %s", TTF_GetError());
	if ((main_font = TTF_OpenFont(main_font_path, main_font_size)) == NULL)
		err(1, "TTF_OpenFont(): %s", TTF_GetError());
}
void
free_main_font(void)
{
	TTF_CloseFont(main_font);
	TTF_Quit();
}

void
init_sdl(SDL_Window **win, SDL_Renderer **renderer)
{
	scc(SDL_Init(SDL_INIT_VIDEO));
	atexit(SDL_Quit);
	init_main_font();
	*win = scp(SDL_CreateWindow("Game Of Fruits", 0, 0,
		800, 600, SDL_WINDOW_RESIZABLE));
	*renderer = scp(SDL_CreateRenderer(*win, -1, SDL_RENDERER_ACCELERATED));
	SDL_SetRenderDrawBlendMode(*renderer, SDL_BLENDMODE_BLEND);
}
void
free_sdl(void)
{
	free_main_font();
	SDL_Quit();
}
