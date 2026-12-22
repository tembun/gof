#ifndef SDL_H_
#define SDL_H_
int scc(int code);
void *scp(void *p);
void init_sdl(SDL_Window **win, SDL_Renderer **renderer);
void sdl_main_loop(SDL_Window *win, SDL_Renderer *renderer);
#endif /* SDL_H_ */
