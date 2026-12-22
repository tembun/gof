#include <SDL2/SDL.h>

#include <err.h>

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
