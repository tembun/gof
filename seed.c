#include "seed.h"

const Seed_config seed_configs[SEED_TYPES_COUNT] = {
	[SEED_MANGO] = {
		.popularity = 70,
		.color = 0xAE00D4,
		.name = "mango",
	},
	[SEED_JACKFRUIT] = {
		.popularity = 70,
		.color = 0x6F7324,
		.name = "jackfruit",
	},
	[SEED_PAPAYA] = {
		.popularity = 90,
		.color = 0xFF7F12,
		.name = "papaya",
	},
	[SEED_WATERMELON] = {
		.popularity = 83,
		.color = 0xFF1313,
		.name = "watermelon",
	},
	[SEED_DURIAN] = {
		.popularity = 20,
		.color = 0x00BAFF,
		.name = "durian",
	},
};

void
get_random_seed_type_chance_func(void *result, Chance_func_data data)
{
	*(int *)result = data.integer;
}
Seed_type
get_random_seed_type(void)
{
	Seed_type type;
	Chance_entry entries[SEED_TYPES_COUNT];
	for (int i = 0; i < SEED_TYPES_COUNT; i++) {
		Seed_config config = seed_configs[i];
		entries[i] = (Chance_entry){
			.prob = (double)config.popularity,
			.func = get_random_seed_type_chance_func,
			.data.integer = i,
		};
	}
	chance(entries, SEED_TYPES_COUNT, &type);
	return (type);
}

Seed *
create_seed(Seed_type type, Point *pos)
{
	Seed *seed = scalloc(1, sizeof(Seed));
	seed->type = type;
	seed->pos = *pos;
	return (seed);
}

void
free_seed(Seed *seed)
{
	free(seed);
}
