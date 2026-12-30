#include <assert.h>

#include "human.h"
#include "tick.h"
#include "utils.h"

Time human_bed_time_origin = {
	.hours = 22,
	.mins = 30,
};
Time human_bed_time_offset_max = {
	.hours = 6,
	.mins = 0,
};
Time human_sleep_dur_min = {
	.hours = 6,
	.mins = 30,
};
Time human_sleep_dur_max = {
	.hours = 12,
	.mins = 30,
};
Time human_sleep_dur_offset_max = {
	.hours = 1,
	.mins = 30,
};

float human_speed_min = 1.8; /* km/h */
float human_speed_max = 3.1; /* km/h */
float human_change_wandering_angle_chance = 1.0f;
float human_max_abs_wandering_angle_diff = 100.0f;

int human_hunger_strong_threshold = 5;
int human_hunger_extreme_threshold = 8;
float human_mild_hunger_start_heading_chance = 7.0;
int human_hunger_mild_ticks = 10;
int human_hunger_strong_ticks = 30;
int human_meal_dur_mins_min = 30;
int human_meal_dur_mins_max = 90;
const int human_fav_fruits_count = 3;
int human_seek_fav_fruit_chance = 40;

float human_sight_speed_avg_ratio = 5.0;

static int
get_sight(Human *human)
{
	int speed_min = kmh2mtick(human_speed_min);
	int speed_max = kmh2mtick(human_speed_max);
	float speed_avg = (speed_min + speed_max) / 2.0f;
	return human_sight_speed_avg_ratio * (2.0f * speed_avg - human->speed);
}
bool
is_visible_to_human(Human *human, Point *pos)
{
	int min_x = human->pos.x - human->sight;
	int max_x = human->pos.x + human->sight;
	int min_y = human->pos.y - human->sight;
	int max_y = human->pos.y + human->sight;
	return (pos->x >= min_x && pos->x <= max_x && pos->y >= min_y && pos->y <= max_y);
}

static Seed_type *
get_fav_fruits(Seed_type *result)
{
	return ((Seed_type *)uniq_rand_numbers(0, SEED_TYPES_COUNT - 1, human_fav_fruits_count, (int *)result));
}

Human *
create_human(Point *pos)
{
	Human *human = scalloc(1, sizeof(Human));
	human->pos = *pos;
	human->state = HUMAN_STATE_UNSET;

	int bed_time_offset_max_ticks = time2tick(&human_bed_time_offset_max);
	human->bed_time_offset = arc4random_uniform(bed_time_offset_max_ticks + 1);

	int sleep_dur_min_ticks = time2tick(&human_sleep_dur_min);
	int sleep_dur_max_ticks = time2tick(&human_sleep_dur_max);
	human->sleep_dur_base = rand_int(sleep_dur_min_ticks, sleep_dur_max_ticks);

	human->sleep_at = HUMAN_SLEEP_AT_UNSET;

	float speed_kmh = rand_float(human_speed_min, human_speed_max);
	human->speed = kmh2mtick(speed_kmh);

	human->sight = get_sight(human);
	human->hunger = HUMAN_HUNGER_MIN;
	human->fav_fruits = smalloc(human_fav_fruits_count * sizeof(*human->fav_fruits));
	get_fav_fruits(human->fav_fruits);
	assert(human->fav_fruits != NULL);

	return (human);
}
void
free_human(Human *human)
{
	free(human->fav_fruits);
	free(human);
}
