#ifndef GAME_H
#define GAME_H

#include "raylib.h"
#include <stdbool.h>

#define NUM_QUESTS    18
#define NUM_SPOTS     27
#define MAX_COLLIDERS 400
#define MAX_TREES     110
#define WORLD_HALF    66.0f
#define ITEM_REACH    2.6f
#define NPC_REACH     4.2f

typedef enum {
    ITEM_BOWL, ITEM_TART, ITEM_LADDER, ITEM_PAIL, ITEM_POT, ITEM_PUMPKIN,
    ITEM_WATERCAN, ITEM_SHEEP, ITEM_HORN, ITEM_BONE, ITEM_SPOON, ITEM_PIE,
    ITEM_COIN, ITEM_CANDLE, ITEM_FIDDLE, ITEM_BREAD, ITEM_LANTERN, ITEM_ROD
} ItemId;

typedef enum { KIND_PERSON, KIND_EGG, KIND_CAT, KIND_PAIR } NpcKind;
typedef enum { HAT_NONE, HAT_CROWN, HAT_BONNET, HAT_CAP, HAT_NIGHTCAP, HAT_STRAW, HAT_TOP } Hat;
typedef enum { BUBBLE_NONE, BUBBLE_WANT, BUBBLE_NO, BUBBLE_THANKS } Bubble;
typedef enum { ITEM_GROUND, ITEM_HELD, ITEM_DELIVERED } ItemState;
typedef enum { TARGET_NONE, TARGET_ITEM, TARGET_NPC } TargetType;

typedef struct {
    const char *name;
    float x, z;
    float yOff;          /* height above the ground (Humpty sits on the wall) */
    Color body, accent;
    Hat hat;
    bool dress;
    float scale;
    NpcKind kind;
    /* runtime */
    bool done;
    Bubble bubble;
    float bubbleTimer;
} Npc;

typedef struct { float x, z; ItemState state; } Item;
typedef struct { float x, z, r; } Circle;
typedef struct { float x, z, size; int type; } Tree;
typedef struct { TargetType type; int index; } Target;

typedef struct {
    float x, z;
    float facing;        /* radians, 0 = +z */
    float walkPhase;
    bool moving;
    int held;            /* item index or -1 */
} Player;

typedef struct {
    Npc npcs[NUM_QUESTS];      /* npc i wants item i */
    Item items[NUM_QUESTS];
    Player player;
    int score;
    bool won;
    float time;
    Circle col[MAX_COLLIDERS];
    int ncol;
    Tree trees[MAX_TREES];
    int ntrees;
} Game;

extern Game G;
extern const char *ITEM_NAMES[NUM_QUESTS];
extern const float SPOTS[NUM_SPOTS][2];
extern const float PATHS[][4];
extern const int NUM_PATHS;

/* shared place coordinates (x, z) */
#define HILL_X 48.0f
#define HILL_Z (-8.0f)
#define HILL_R 15.0f
#define HILL_H 5.0f

/* game.c */
void   GameInit(unsigned seed);
float  GroundHeight(float x, float z);
void   GameMovePlayer(float dx, float dz);
Target GameFindTarget(void);
void   GameAction(void);
void   GameDrop(void);
void   GameUpdate(float dt);
bool   GameBlocked(float x, float z, float radius);

/* draw.c */
void DrawItemModel(int id);
void DrawWorld(float t);
void DrawActors(float t);

#endif
