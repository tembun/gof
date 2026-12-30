#ifndef HUMAN_H_
#define HUMAN_H_
#include "seed.h"
#include "utils.h"

extern Time human_bed_time_origin;
extern Time human_bed_time_offset_max;
extern Time human_sleep_dur_min;
extern Time human_sleep_dur_max;
extern Time human_sleep_dur_offset_max;

extern float human_speed_min;
extern float human_speed_max;

extern float human_change_wandering_angle_chance;
extern float human_max_abs_wandering_angle_diff;

extern float human_mild_hunger_start_heading_chance;
extern int human_hunger_strong_threshold;
extern int human_hunger_extreme_threshold;
extern int human_hunger_mild_ticks;
extern int human_hunger_strong_ticks;
extern int human_meal_dur_mins_min;
extern int human_meal_dur_mins_max;
#define HUMAN_HUNGER_MIN 0
#define HUMAN_HUNGER_MAX 10
extern const int human_fav_fruits_count;
extern int human_seek_fav_fruit_chance;

extern float human_sight_speed_avg_ratio;

typedef enum {
	HUMAN_STATE_UNSET,
	HUMAN_STATE_SLEEP,
	HUMAN_STATE_WANDER,
	HUMAN_STATE_HEAD,	/* Heading to the target (tree) */
	HUMAN_STATE_EAT,	/* Eating delicious fruit */
} Human_state;
typedef struct {
	int wake_at;		/* Daywise tick when we shall wake up */
} Human_sleep_data;
typedef enum {
	HUMAN_SLEEP_AT_UNSET,
} Human_sleep_at_special;

typedef struct {
	float angle;		/* Angle we're moving in */
} Human_wander_data;

typedef struct {
	Point target;		/* Target we're heading to */
} Human_head_data;

typedef struct {
	int finish_at;		/* At what time should we finish our meal */
} Human_eat_data;

typedef union {
	Human_sleep_data sleep;
	Human_wander_data wander;
	Human_head_data head;
	Human_eat_data eat;
} Human_state_data;
typedef struct {
	Point pos;
	Human_state state;
	Human_state_data state_data; /* Data associated with the current state */
	int bed_time_offset;	/* Offset (in ticks) from default bed time */
	int sleep_dur_base;	/* Typical (average) sleep duration */
	int sleep_at;		/* At what time shall we go to bed next time */
	int speed;		/* At what speed (m/tick) we prefer to move */
	int hunger;		/* How hungry we are (0 - 10) */
	int next_hunger_tick;	/* Next tick we should increase hunger */
	Seed_type *fav_fruits;	/* A list of favourite (preferred) fruits */
	int sight;		/* How far we can see */
} Human;

Human *create_human(Point *pos);
void free_human(Human *human);
bool is_visible_to_human(Human *human, Point *pos);
#endif /* HUMAN_H_ */
