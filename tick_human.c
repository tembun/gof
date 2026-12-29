#include <assert.h>
#include <stdbool.h>

#include "game.h"
#include "human.h"
#include "tick.h"
#include "tick_human.h"
#include "utils.h"

static bool maybe_sleep(Game *game, Human *human, int tick);
static void sleep_action(Game *game, Human *human, int tick);

static bool
is_wander_angle_valid(Game *game, Human *human, float angle, Point *res_pos)
{
	return (is_world_pos_valid(game, offset_pos(&human->pos, angle,
		    human->wander_speed, res_pos)) && is_world_pos_free(game, res_pos));
}
static void
get_rand_wander_info(Game *game, Human *human, float *angle, Point *res_pos)
{
	do {
		*angle = rand_angle();
	} while (!is_wander_angle_valid(game, human, *angle, res_pos));
}
static bool
update_wander_angle_and_get_info(Game *game, Human *human, float *angle, Point *res_pos)
{
	int angle_diff = rand_float_mirror_range(human_max_abs_wandering_angle_diff);
	int maybe_angle = human->state_data.wander.angle += angle_diff;
	Point maybe_res_pos;
	bool is_valid = is_wander_angle_valid(game, human, maybe_angle, &maybe_res_pos);
	if (!is_valid)
		return (false);
	*angle = maybe_angle;
	*res_pos = maybe_res_pos;
	return (true);
}
static bool
maybe_update_wander_angle_and_get_info(Game *game, Human *human, float *angle, Point *res_pos)
{
	if (!luck(human_change_wandering_angle_chance))
		return (false);
	return (update_wander_angle_and_get_info(game, human, angle, res_pos));
}
static void
wander_action(Game *game, Human *human, int tick)
{
	float angle;
	Point res_pos;
	/* We're not wandering yet - start doing that! */
	if (human->state != HUMAN_STATE_WANDER) {
		human->state = HUMAN_STATE_WANDER;
		get_rand_wander_info(game, human, &angle, &res_pos);
		goto wandering_at_updated_angle;
	}

	/*
	 * We're already wandering.
	 */
	/* Maybe we shall stop wandering and go to sleep? */
	if (maybe_sleep(game, human, tick))
		return;
	/*
	 * So far we don't go to bed - can continue wandering.
	 */
	angle = human->state_data.wander.angle;
	bool is_angle_updated = maybe_update_wander_angle_and_get_info(game, human, &angle, &res_pos);
	if (!is_angle_updated && !is_wander_angle_valid(game, human, angle, &res_pos))
		get_rand_wander_info(game, human, &angle, &res_pos);
wandering_at_updated_angle:
	human->state_data.wander.angle = angle;
	set_human_pos(game, human, &res_pos);
}

static bool
maybe_sleep(Game *game, Human *human, int tick)
{
	if (tick < human->sleep_at)
		return (false);
	human->state_data.sleep.wake_at = HUMAN_WAKE_AT_UNSET;
	sleep_action(game, human, tick);
	return (true);
}
static void
update_state_after_sleep(Game *game, Human *human, int tick)
{
	wander_action(game, human, tick);
}
static int
get_bed_time_daywise_tick(void)
{
	int bed_time_origin_ticks = time2tick(&human_bed_time_origin);
	int bed_time_offset_max_ticks = time2tick(&human_bed_time_offset_max);
	int bed_time_offset = rand_int_mirror_range(bed_time_offset_max_ticks);
	return (bed_time_origin_ticks + bed_time_offset);
}
static int
get_next_bed_time(int tick)
{
	int next_bed_time_tick_daywise = get_bed_time_daywise_tick();
	return (daywise_tick2next_tick(next_bed_time_tick_daywise, tick));
}
static int
get_sleep_dur(Human *human)
{
	int sleep_dur_offset_max_ticks = time2tick(&human_sleep_dur_offset_max);
	int sleep_dur_offset = rand_int_mirror_range(sleep_dur_offset_max_ticks);
	return (human->sleep_dur_base + sleep_dur_offset);
}
static void
wakeup(Game *game, Human *human, int tick)
{
	human->state_data.sleep.wake_at = HUMAN_WAKE_AT_UNSET;
	/*
	 * First thing to do in the morning - decide at what time we'll go to
	 * bed next time.
	 */
	human->sleep_at = get_next_bed_time(tick);
	update_state_after_sleep(game, human, tick);
}
static int
get_wake_at(Human *human, int tick)
{
	int sleep_dur = get_sleep_dur(human);
	return (tick + sleep_dur);
}
static void
sleep_action(Game *game, Human *human, int tick)
{
	/* We're not sleeping yet */
	if (human->state != HUMAN_STATE_SLEEP)
		/* zzz... */
		human->state = HUMAN_STATE_SLEEP;
	if (human->state_data.sleep.wake_at == HUMAN_WAKE_AT_UNSET) {
		/* Just about to go to bed - pick the time to wake up */
		int wake_at = get_wake_at(human, tick);
		human->state_data.sleep.wake_at = wake_at;
	}

	/* If it's time to wake up */
	if (human->state_data.sleep.wake_at == tick) {
		wakeup(game, human, tick);
		return;
	}
	/* Still sleeping; don't wake up yet */
}

static bool
unset_action_try_sleep(Game *game, Human *human, int tick)
{
	/*
	 * Check, maybe it's a "middle of the night" and we shall sleep.
	 */
	assert(human->sleep_at == HUMAN_SLEEP_AT_UNSET);
	int daywise_tick = tick2daywise_tick(tick);
	/* At what time we potentially might have gone to bed */
	int bed_time_daywise_tick = get_bed_time_daywise_tick();
	/* What time we potentially might have planned to sleep */
	int sleep_dur = get_sleep_dur(human);
	/* At what daywise time we might have planned to wake up */
	int wakeup_daywise_tick = daywise_tick_shift(bed_time_daywise_tick, sleep_dur);
	/* Why aren't we in bed?! */
	if (is_tick_between_daywise(daywise_tick, bed_time_daywise_tick, wakeup_daywise_tick)) {
		int wake_at = daywise_tick2next_tick(wakeup_daywise_tick, tick);
		human->state_data.sleep.wake_at = wake_at;
		sleep_action(game, human, tick);
		return (true);
	} else {
		/*
		 * It's not a bed time - we'll do anything but sleep.
		 * We also need to set next bed time, and we can use already
		 * generated value for that.
		 */
		human->sleep_at = daywise_tick2next_tick(bed_time_daywise_tick, tick);
		return (false);
	}
}
static bool
unset_action_try_wander(Game *game, Human *human, int tick)
{
	wander_action(game, human, tick);
	return (true);
}
static void
unset_action(Game *game, Human *human, int tick)
{
	/* First check if we must be sleeping now */
	if (unset_action_try_sleep(game, human, tick))
		goto done;
	/* This cannot (should not) fail */
	unset_action_try_wander(game, human, tick);
done:
	assert(human->state != HUMAN_STATE_UNSET);
}

void
tick_action_human(Game *game, Human *human, int tick)
{
	switch (human->state) {
	case HUMAN_STATE_UNSET:
		unset_action(game, human, tick);
		break;
	case HUMAN_STATE_SLEEP:
		sleep_action(game, human, tick);
		break;
	case HUMAN_STATE_WANDER:
		wander_action(game, human, tick);
		break;
	}
}
