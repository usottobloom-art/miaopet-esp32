#pragma once

#include <Arduino.h>

// Compatibility sheet for the upstream MIT UI classes. The public V4 game
// renders its original roster through PetSpriteGenerator; this tiny neutral
// blob only keeps legacy screen classes linkable without brand artwork.
#define N_SPRITES_PER_DIGIMON 12
#define SPRITES_DIGIMON_RESOLUTION 16
#define SPRITE_DIGIMON_WALK_0 0
#define SPRITE_DIGIMON_WALK_1 1
#define SPRITE_DIGIMON_HAPPY 2
#define SPRITE_DIGIMON_ANGRY_1 3
#define SPRITE_DIGIMON_ATTACK_1 4
#define SPRITE_DIGIMON_EATING1 5
#define SPRITE_DIGIMON_EATING2 6
#define SPRITE_DIGIMON_SURPRISED 7
#define SPRITE_DIGIMON_TIRED 8
#define SPRITE_DIGIMON_INJURED_1 9
#define SPRITE_DIGIMON_INJURED_2 10
#define SPRITE_DIGIMON_SLEEPING 11

static const unsigned short
    DIGIMON[3][N_SPRITES_PER_DIGIMON][SPRITES_DIGIMON_RESOLUTION]
        PROGMEM = {};
