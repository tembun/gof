#ifndef TYPES_H_
#define TYPES_H_
#include <SDL2/SDL.h>

typedef Uint32 Uint24;

typedef struct {
	int x;
	int y;
} Point;
typedef struct {
	int w;
	int h;
} Size;
typedef struct {
	Point pos;
	Size size;
} Rect;
typedef struct {
	int row;
	int col;
} Grid_pos;
typedef struct {
	int cols;
	int rows;
} Grid_size;
#endif /* TYPES_H_ */
