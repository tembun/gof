#include <SDL2/SDL.h>

#include "utils.h"

void
get_color_components(Uint32 hex, Uint8 *r, Uint8 *g, Uint8 *b, Uint8 *a)
{
	*r = (hex >> (3 * 8)) & 0xFF;
	*g = (hex >> (2 * 8)) & 0xFF;
	*b = (hex >> (1 * 8)) & 0xFF;
	*a = (hex >> (0 * 8)) & 0xFF;
}
