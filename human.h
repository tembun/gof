#ifndef HUMAN_H_
#define HUMAN_H_
#include "utils.h"

extern Time human_bed_time_origin;
extern Time human_bed_time_offset_max;
extern Time human_sleep_dur_min;
extern Time human_sleep_dur_max;
extern Time human_sleep_dur_offset_max;

extern float human_wander_speed_min;
extern float human_wander_speed_max;

extern float human_change_wandering_angle_chance;
extern float human_max_abs_wandering_angle_diff;

typedef enum {
	HUMAN_STATE_UNSET,
	HUMAN_STATE_SLEEP,
	HUMAN_STATE_WANDER,
} Human_state;
typedef enum {
	HUMAN_WAKE_AT_UNSET,
} Human_wake_at_special;
typedef struct {
	int wake_at;		/* Daywise tick when we shall wake up */
} Human_sleep_data;
typedef enum {
	HUMAN_SLEEP_AT_UNSET,
} Human_sleep_at_special;

typedef struct {
	float angle;		/* Angle we're moving in */
} Human_wander_data;

typedef union {
	Human_sleep_data sleep;
	Human_wander_data wander;
} Human_state_data;
typedef struct {
	Point pos;
	Human_state state;
	Human_state_data state_data; /* Data associated with the current state */
	int bed_time_offset;	/* Offset (in ticks) from default bed time */
	int sleep_dur_base;	/* Typical (average) sleep duration */
	int sleep_at;		/* At what time shall we go to bed next time */
	int wander_speed;	/* At what speed (m/tick) we prefer to wander */
} Human;

Human *create_human(Point *pos);
void free_human(Human *human);
#endif /* HUMAN_H_ */
