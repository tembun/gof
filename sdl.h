#ifndef SDL_H_
#define SDL_H_
int scc(int code);
void *scp(void *p);
void init_sdl(SDL_Window **win, SDL_Renderer **renderer);
int sdl_set_draw_color(SDL_Renderer *renderer, Uint32 hex);
#endif /* SDL_H_ */
