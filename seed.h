#ifndef SEED_H_
#define SEED_H_
#include "sdl.h"
#include "utils.h"

typedef enum {
	SEED_MANGO,
	SEED_JACKFRUIT,
	SEED_PAPAYA,
	SEED_WATERMELON,
	SEED_DURIAN,
	SEED_TYPES_COUNT,
} Seed_type;

typedef struct {
	int popularity;		/* 1-100 how frequently we want to see it */
	Uint24 color;
	char *name;
} Seed_config;

extern const Seed_config seed_configs[SEED_TYPES_COUNT];

typedef struct {
	Point pos;
	Seed_type type;
} Seed;

Seed_type get_random_seed_type(void);
Seed *create_seed(Seed_type type, Point *pos);
void free_seed(Seed *seed);
#endif /* SEED_H_ */
