#include "wall.h"
#include "foreground.h"
uint8_t rc_wall_pair_tag(uint8_t column) RC_WALL_CALL {
    return !(column&1) && (column<RC_PAIR_BLOCK_FIRST || column>44) && !rc_actor_columns[column]
        ?(uint8_t)(column+1):255;
}
