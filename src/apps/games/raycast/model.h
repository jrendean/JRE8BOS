#ifndef RC_MODEL_H
#define RC_MODEL_H
#include <stdint.h>
#define RC_RAYS 80
#define RC_MAP_SIZE 16
#define RC_ENEMIES 5
#define RC_ITEMS 3
#define RC_LEVELS 3
#define RC_DOOR_X 7
#define RC_DOOR_Y 9
#define RC_DOOR_INDEX (RC_DOOR_Y*16+RC_DOOR_X)
#define RC_KEY 1
#define RC_MEDKIT 2
#define RC_NOTE_KEY 1
#define RC_NOTE_HEALTH 2
#define RC_NOTE_LOCKED 3
#define RC_NOTE_OPEN 4
#define RC_PLAY 0
#define RC_WON 1
#define RC_LOST 2
typedef struct {
    int16_t x,y;
    uint8_t angle;
} rc_player;
typedef struct {
    uint16_t distance;
    uint8_t material,side,texture;
} rc_hit;
typedef struct {int16_t x,y;uint8_t health;} rc_enemy;
typedef struct {int16_t x,y;uint8_t kind;} rc_item;
typedef struct {
    rc_enemy enemies[RC_ENEMIES];
    uint16_t ticks;
    uint8_t health,kills,state,cooldown,flash,hurt;
    uint8_t key,door_open,pickups,notice,message;
    uint8_t hit_flash,hit_target,attacker;
    uint8_t level;
} rc_game;
extern uint8_t rc_map[256];
extern uint8_t rc_stage;
/* 128 angle steps from 17 quarter-wave samples, with exact old even angles. */
int16_t rc_sin(uint8_t angle);
extern const rc_item rc_items[RC_ITEMS];
uint8_t rc_cell(int16_t x,int16_t y);
void rc_new(rc_player* p);
void rc_restore_level(const rc_game* g);
void rc_move(rc_player* p,int8_t forward,int8_t turn);
void rc_walk(rc_player* p,int8_t forward,int8_t strafe,uint8_t speed);
int8_t rc_ratio64(int16_t side,uint16_t depth);
uint8_t rc_damage_direction(const rc_player* p,const rc_enemy* enemy);
uint8_t rc_visible(const rc_player* p,int16_t x,int16_t y);
void rc_cast(const rc_player* p,int16_t dx,int16_t dy,rc_hit* hit);
void rc_ray(const rc_player* p,uint8_t column,rc_hit* hit);
/* Truncate a bounded signed Q8 product toward zero without long division. */
int16_t rc_q8(int32_t product);
void rc_game_new(rc_game* g,rc_player* p);
/* Restart an initialized world; advance after victory, wrapping after zone 3.
 * The frontend world starts zeroed. rc_game_new remains an unconditional
 * first-zone initializer for independent model callers. */
void rc_game_start(rc_game* g,rc_player* p);
/* shot=1, hit=2, hurt=4, won=8, locked=16, key=32, medkit=64, door=128. */
uint8_t rc_game_tick(rc_game* g,const rc_player* p,uint8_t fire,uint8_t use);
/* Camera-space Q8 coordinates, shared by aiming and sprite projection. */
void rc_project(const rc_player* p,int16_t x,int16_t y,int16_t* depth,int16_t* lateral);
#endif
