#ifndef RC_ENGINE_H
#define RC_ENGINE_H
#include "model.h"
#include "app_input.h"
#define RC_ENGINE_REVISION 10
#define RC_TITLE 0
#define RC_PLAY_SCENE 1
#define RC_HELP 2
#define RC_ENGINE_KIND 15
typedef void (*rc_draw_text)(unsigned char,unsigned char,const char*,unsigned char);
typedef struct {
    unsigned int revision;
    void (*draw)(unsigned char,unsigned char,rc_draw_text);
    unsigned char (*choose)(const app_input_state_t*,rc_draw_text);
} rc_menu_api;
extern const rc_menu_api* rc_menu;
typedef struct {
    unsigned int revision;
    const uint8_t* map;
    int16_t (*sine_at)(uint8_t);
    const rc_item* items;
    /* Zero-initialized/current world: retry or advance the campaign. */
    void (*new_game)(rc_game*,rc_player*);
    uint8_t (*tick)(rc_game*,const rc_player*,uint8_t,uint8_t);
    void (*project)(const rc_player*,int16_t,int16_t,int16_t*,int16_t*);
    uint8_t (*cell)(int16_t,int16_t);
    void (*restore)(const rc_game*);
    const char* (*message)(uint8_t);
    uint8_t* column;
} rc_engine_api;
#if defined(RC_ENGINE_CLIENT)
extern const rc_engine_api* rc_engine;
unsigned char rc_engine_load(void);
unsigned char rc_menu_draw(unsigned char scene,unsigned char muted,rc_draw_text text);
#define rc_map (rc_engine->map)
#define rc_sin rc_engine->sine_at
#define rc_items (rc_engine->items)
#define rc_game_new rc_engine->new_game
#define rc_game_tick rc_engine->tick
#define rc_project rc_engine->project
#define rc_cell rc_engine->cell
#endif
#endif
