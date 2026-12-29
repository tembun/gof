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

float human_wander_speed_min = 1.8; /* km/h */
float human_wander_speed_max = 3.1; /* km/h */
float human_change_wandering_angle_chance = 1.0f;
float human_max_abs_wandering_angle_diff = 100.0f;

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

	float wander_speed_kmh = rand_float(human_wander_speed_min, human_wander_speed_max);
	human->wander_speed = kmh2mtick(wander_speed_kmh);
	return (human);
}
void
free_human(Human *human)
{
	free(human);
}
