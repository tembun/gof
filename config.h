#define LOCKED_BG 0xCCCCCCFF
#define GAME_BG 0xC1E6B0FF
#define GAME_STATS_FG 0xFF00FFFF
#define HUMAN_BG 0x0017F7
#define HUMAN_SLEEP_BG 0x000000

/* TODO: make width and height customizable (via text input). */
#define GAME_W 30000		/* In meters */
#define GAME_H 30000		/* In meters */
#define TICK_UNIT 30		/* Amount of minutes in one tick */
#define UPS_DEFAULT time_convert(1, TIME_D, TIME_M)
#define UPS_STEP_SMALL UPS_DEFAULT
#define UPS_STEP_BIG (UPS_STEP_SMALL) * 100
#define UPS_DAYWISE_THRESHOLD time_convert(1, TIME_D, TIME_M)
#define UPS_DAYWISE_STEP_SMALL tick2unit(1)
#define UPS_DAYWISE_STEP_BIG (UPS_DAYWISE_STEP_SMALL) * 2

/* TODO: make initial seeds and humans count customizable (via text input). */
#define SEEDS_COUNT_INITIAL 750
#define HUMANS_COUNT_INITIAL 150
#define SEEDS_SATURATION_COUNT 50
#define HUMANS_SATURATION_COUNT 4

#define CELL_SIZE_PX 5
#define CELL_AREA_PX CELL_SIZE_PX * CELL_SIZE_PX
#define CELL_SIZE_INITIAL 150

#define ZOOM_FACTOR 0.1
#define ZOOM_IN_MULT (1.0f + ZOOM_FACTOR)
#define ZOOM_OUT_MULT (1.0f - ZOOM_FACTOR)

static int max_tps_days_for_sleep_indicators = 3;
