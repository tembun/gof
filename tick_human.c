#include <assert.h>
#include <float.h>
#include <stdbool.h>

#include "game.h"
#include "human.h"
#include "tick.h"
#include "tick_human.h"
#include "utils.h"

static void sleep_action(Game *game, Human *human, int tick);
static bool maybe_sleep(Game *game, Human *human, int tick);
static void wander_action(Game *game, Human *human, int tick);
static bool maybe_head(Game *game, Human *human, int tick);
static void head_action(Game *game, Human *human, int tick);
static void switch_to_eat(Game *game, Human *human, int tick);
static void eat_action(Game *game, Human *human, int tick);
static void switch_to_unset(Game *game, Human *human, int tick);
static void unset_action(Game *game, Human *human, int tick);

static int
get_next_hunger_tick(Human *human, int tick)
{
	int hunger_ticks;
	if (human->hunger < human_hunger_strong_threshold)
		hunger_ticks = human_hunger_mild_ticks;
	else
		hunger_ticks = human_hunger_strong_ticks;
	return (tick + hunger_ticks);
}
static void
update_next_hunger_tick(Human *human, int tick)
{
	human->next_hunger_tick = get_next_hunger_tick(human, tick);
}
static void
set_hunger(Human *human, int hunger, int tick)
{
	human->hunger = MIN(MAX(hunger, HUMAN_HUNGER_MIN), HUMAN_HUNGER_MAX);
	update_next_hunger_tick(human, tick);
}
static void
satisfy_hunger(Human *human, int tick)
{
	set_hunger(human, HUMAN_HUNGER_MIN, tick);
}
static void
update_hunger(Human *human, int tick)
{
	if (tick < human->next_hunger_tick)
		return;
	set_hunger(human, human->hunger + 1, tick);
}

static bool
is_wander_angle_valid(Game *game, Human *human, float angle, Point *res_pos)
{
	return (is_world_pos_valid(game, offset_pos(&human->pos, angle,
		    human->speed, res_pos)) && is_world_pos_free(game, res_pos));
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
make_wander_move(Game *game, Human *human, bool randomize)
{
	float angle = human->state_data.wander.angle;
	Point res_pos;
	if (randomize ||
	    (!maybe_update_wander_angle_and_get_info(game, human, &angle, &res_pos) &&
		!is_wander_angle_valid(game, human, angle, &res_pos)))
		get_rand_wander_info(game, human, &angle, &res_pos);
	human->state_data.wander.angle = angle;
	set_human_pos(game, human, &res_pos);
}
static void
enter_wander(Game *game, Human *human)
{
	float angle;
	Point res_pos;
	get_rand_wander_info(game, human, &angle, &res_pos);
	human->state_data.wander.angle = angle;
	human->state = HUMAN_STATE_WANDER;
}
static void
switch_to_wander(Game *game, Human *human, int tick)
{
	enter_wander(game, human);
	wander_action(game, human, tick);
}
static void
wander_action(Game *game, Human *human, int tick)
{
	/* Maybe we shall stop wandering and go to sleep? */
	if (maybe_sleep(game, human, tick))
		return;
	/* Maybe we're hungry and should head to some fruit tree? */
	if (maybe_head(game, human, tick))
		return;
	/* Continue wandering (either in the same direction or in the new one) */
	make_wander_move(game, human, false);
}

static int
get_sleep_dur(Human *human)
{
	int sleep_dur_offset_max_ticks = time2tick(&human_sleep_dur_offset_max);
	int sleep_dur_offset = rand_int_mirror_range(sleep_dur_offset_max_ticks);
	return (human->sleep_dur_base + sleep_dur_offset);
}
static int
get_wake_at(Human *human, int tick)
{
	return (tick + get_sleep_dur(human));
}
static void
enter_sleep(Human *human, int tick, int *wake_at)
{
	/* Pick the time to wake up */
	if (wake_at != NULL)
		human->state_data.sleep.wake_at = *wake_at;
	else
		human->state_data.sleep.wake_at = get_wake_at(human, tick);
	/* zzz... */
	human->state = HUMAN_STATE_SLEEP;
}
static void
switch_to_sleep(Game *game, Human *human, int tick, int *wake_at)
{
	enter_sleep(human, tick, wake_at);
	sleep_action(game, human, tick);
}
static bool
maybe_sleep(Game *game, Human *human, int tick)
{
	if (tick < human->sleep_at)
		return (false);
	switch_to_sleep(game, human, tick, NULL);
	return (true);
}
static void
update_state_after_sleep(Game *game, Human *human, int tick)
{
	switch_to_wander(game, human, tick);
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
static void
wakeup(Game *game, Human *human, int tick)
{
	/*
	 * First thing to do in the morning - decide at what time we'll go to
	 * bed next time.
	 */
	human->sleep_at = get_next_bed_time(tick);
	update_state_after_sleep(game, human, tick);
}
static void
sleep_action(Game *game, Human *human, int tick)
{
	/* If it's time to wake up */
	if (human->state_data.sleep.wake_at == tick) {
		wakeup(game, human, tick);
		return;
	}
	/* Still sleeping; don't wake up yet */
}

static bool
get_head_target(Game *game, Human *human, Point *target)
{
	bool status;
	size_t i;
	Seeds candidates = DA_INITIALIZER(Seeds);
	/* TODO: for now assume that all trees has unlimited amount of fruits */
	/*
	 * Collect all potential candidates that we will choose from.
	 */
	DA_FOREACH(game->seeds, i) {
		Seed *seed = DA_ITEM(game->seeds, i);
		if (!is_visible_to_human(human, &seed->pos))
			continue;
		DA_PUSH(candidates, seed);
		*target = seed->pos;
	}
	/* If no candidates found - we can't head then */
	if (DA_COUNT(candidates) == 0) {
		status = false;
		goto finish_head_target_search;
	}
	/*
	 * If we're not in a terrible hunger - we can afford to either look for
	 * our favourite things, or just pick up a random one, even if it's not
	 * the closest.
	 */
	if (human->hunger < human_hunger_extreme_threshold) {
		DA_SHUFFLE(candidates);
		/* Purposely start looking for our favourite fruits */
		if (luck(human_seek_fav_fruit_chance)) {
			DA_FOREACH(candidates, i) {
				Seed *candidate = DA_ITEM(candidates, i);
				if (!contains(human->fav_fruits, human_fav_fruits_count,
					sizeof(*human->fav_fruits, candidate->type),
					&candidate->type))
					continue;
				*target = candidate->pos;
				status = true;
				goto finish_head_target_search;
			}
		}
		/*
		 * If we didn't find our favourite fruit among the candidate, or
		 * we just even didn't intend to look for a particular thing -
		 * pick a random one.
		 */
		*target = DA_ITEM(candidates, 0)->pos;
	} else {
		/*
		 * If the hunger is extreme, then pick up the closest candidate,
		 * even if it's not our favourite.
		 */
		Point target_tmp;
		float min_distance = FLT_MAX;
		DA_FOREACH(candidates, i) {
			Seed *candidate = DA_ITEM(candidates, i);
			float distance = get_distance(&human->pos, &candidate->pos);
			if (distance >= min_distance) {
				continue;
			}
			min_distance = distance;
			target_tmp = candidate->pos;
		}
		*target = target_tmp;
	}
	status = true;
finish_head_target_search:
	DA_FREE(candidates);
	return (status);
}
static void
update_state_after_head(Game *game, Human *human, int tick)
{
	switch_to_eat(game, human, tick);
}
static void
enter_head(Human *human, Point *target)
{
	human->state_data.head.target = *target;
	human->state = HUMAN_STATE_HEAD;
}
static void
switch_to_head(Game *game, Human *human, int tick, Point *target)
{
	enter_head(human, target);
	head_action(game, human, tick);
}
static bool
maybe_head(Game *game, Human *human, int tick)
{
	/*
	 * Doesn't make sense to even start thinking about heading when not
	 * hungry at all.
	 */
	if (human->hunger == 0)
		return (false);
	/* We're not in fact hungry, but sometimes we can still decide to head */
	if (human->hunger < human_hunger_strong_threshold)
		if (!luck(human_mild_hunger_start_heading_chance))
			return (false);
	/* We want to head.  Find a target now. */
	Point target;
	if (!get_head_target(game, human, &target))
		return (false);
	switch_to_head(game, human, tick, &target);
	return (true);

}
/* human->state_data.head.target must be set before calling this function */
static void
head_action(Game *game, Human *human, int tick)
{
	/*
	 * If not in an extreme hunger, we can afford ourselves to sleep,
	 * otherwise - keep heading.
	 */
	if (human->hunger < human_hunger_extreme_threshold)
		if (maybe_sleep(game, human, tick))
			return;
	bool moved = move_human_towards(game, human, &human->state_data.head.target);
	/* If already reached the target - update the state */
	if (!moved)
		update_state_after_head(game, human, tick);
}

static int
get_meal_dur(void)
{
	int mins = rand_int(human_meal_dur_mins_min, human_meal_dur_mins_max);
	return (time2tick(&min) * mins);
}
static int
get_finish_eat_at(int tick)
{
	return (tick + get_meal_dur());
}
static void
enter_eat(Human *human, int tick)
{
	human->state_data.eat.finish_at = get_finish_eat_at(tick);
	human->state = HUMAN_STATE_EAT;
}
static void
switch_to_eat(Game *game, Human *human, int tick)
{
	enter_eat(human, tick);
	eat_action(game, human, tick);
}
static void
update_state_after_eat(Game *game, Human *human, int tick)
{
	switch_to_unset(game, human, tick);
}
static void
eat_action(Game *game, Human *human, int tick)
{
	/* Finish eating */
	if (tick > human->state_data.eat.finish_at) {
		satisfy_hunger(human, tick);
		update_state_after_eat(game, human, tick);
	}
}


static bool
unset_action_try_sleep(Game *game, Human *human, int tick)
{
	/*
	 * Check, maybe it's a "middle of the night" and we shall sleep.
	 */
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
		switch_to_sleep(game, human, tick, &wake_at);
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
static void
enter_unset(Human *human)
{
	human->state = HUMAN_STATE_UNSET;
}
static void
switch_to_unset(Game *game, Human *human, int tick)
{
	enter_unset(human);
	unset_action(game, human, tick);
}
static void
unset_action(Game *game, Human *human, int tick)
{
	/* If the hunger is extremely strong, prefer to find some food to sleeping */
	if (human->hunger >= human_hunger_extreme_threshold) {
		if (maybe_head(game, human, tick))
			goto done;
	} else if (unset_action_try_sleep(game, human, tick))
		/* If we're not in severe hunger - we may try to sleep */
		goto done;
	/* If nothing else seems appropriate now - just wander */
	switch_to_wander(game, human, tick);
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
	case HUMAN_STATE_HEAD:
		head_action(game, human, tick);
		break;
	case HUMAN_STATE_EAT:
		eat_action(game, human, tick);
		break;
	}
	update_hunger(human, tick);
}
