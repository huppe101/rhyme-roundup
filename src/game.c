#include "game.h"
#include <math.h>
#include <string.h>

Game G;

const char *ITEM_NAMES[NUM_QUESTS] = {
    "bowl", "tart", "ladder", "pail", "soup pot", "pumpkin",
    "watering can", "sheep", "horn", "bone", "spoon", "pie",
    "coin", "candlestick", "fiddle", "bread", "lantern", "fishing rod"
};

#define C(r, g, b) { r, g, b, 255 }

static const Npc NPC_TABLE[NUM_QUESTS] = {
    /* name                      x        z      yOff body            accent          hat           dress  scale kind */
    { "Old King Cole",           -7.0f,  -96.0f, 0, C(120,40,140),  C(240,240,240), HAT_CROWN,    true,  1.15f, KIND_PERSON },   /* castle gate */
    { "Queen of Hearts",          7.0f,  -96.0f, 0, C(205,35,60),   C(60,30,30),    HAT_CROWN,    true,  1.10f, KIND_PERSON },
    { "Humpty Dumpty",           50.0f, -110.0f, 2, C(245,236,215), C(200,40,40),   HAT_NONE,     false, 1.10f, KIND_EGG },      /* on the back fence */
    { "Jack and Jill",         -179.0f, -121.0f, 0, C(60,110,200),  C(235,120,160), HAT_NONE,     false, 0.85f, KIND_PAIR },     /* hilltop well */
    { "Old Woman of the Shoe",  181.0f,   11.0f, 0, C(130,110,150), C(245,245,245), HAT_BONNET,   true,  1.00f, KIND_PERSON },   /* shoe yard */
    { "Peter",                   64.0f,  -50.0f, 0, C(70,140,70),   C(90,60,40),    HAT_STRAW,    false, 1.05f, KIND_PERSON },   /* pumpkin house */
    { "Mary",                   -45.0f,  110.0f, 0, C(240,140,170), C(250,240,200), HAT_BONNET,   true,  0.95f, KIND_PERSON },   /* flower rows */
    { "Bo Peep",               -122.0f,   60.0f, 0, C(120,180,235), C(255,255,255), HAT_BONNET,   true,  0.95f, KIND_PERSON },   /* open meadow */
    { "Little Boy Blue",       -122.0f, -116.0f, 0, C(40,80,200),   C(30,50,140),   HAT_CAP,      false, 0.85f, KIND_PERSON },   /* rolling meadow */
    { "Mother Hubbard",         -50.0f,  -56.0f, 0, C(140,90,60),   C(240,235,220), HAT_BONNET,   true,  1.00f, KIND_PERSON },   /* yellow cottage */
    { "Miss Muffet",           -119.0f,  -57.0f, 0, C(245,210,80),  C(110,70,40),   HAT_NONE,     true,  0.85f, KIND_PERSON },   /* big tree */
    { "Jack Horner",            -43.0f,   24.0f, 0, C(235,130,50),  C(70,45,30),    HAT_NONE,     false, 0.80f, KIND_PERSON },   /* teal cottage */
    { "The Crooked Man",       -156.0f,   -5.0f, 0, C(40,90,70),    C(35,35,40),    HAT_TOP,      false, 1.10f, KIND_PERSON },   /* crooked house gate */
    { "Jack Be Nimble",           7.0f,  127.0f, 0, C(200,50,50),   C(220,180,90),  HAT_NONE,     false, 0.90f, KIND_PERSON },   /* thatched cottage */
    { "The Fiddling Cat",       175.0f, -119.0f, 0, C(235,150,60),  C(250,240,225), HAT_NONE,     false, 1.00f, KIND_CAT },      /* by the cow on moon hill */
    { "Tommy Tucker",            43.0f,   36.0f, 0, C(40,150,150),  C(120,70,40),   HAT_CAP,      false, 0.85f, KIND_PERSON },   /* timbered house */
    { "Wee Willie Winkie",        5.0f,   -2.0f, 0, C(240,240,250), C(90,120,220),  HAT_NIGHTCAP, true,  0.90f, KIND_PERSON },   /* Banbury Cross */
    { "Simple Simon",           100.0f,  130.0f, 0, C(200,170,110), C(110,80,50),   HAT_STRAW,    false, 1.00f, KIND_PERSON },   /* river bank */
};

/* hiding places for lost items, spread over the screens */
const float SPOTS[NUM_SPOTS][2] = {
    {-150,-130}, {-140, -96}, {-110, -40}, {-196,  36}, {-150,  30}, {-190, 100}, {-130, 110},
    {-100,  84}, { -24, 100}, {  30, 112}, {  70, 104}, { 150, 112}, { 196,  92}, { 150,  60},
    { 196,  50}, { 140,  14}, { 109,  -8}, { 150, -40}, { 150,-100}, { 104,-124}, { 200, -96},
    { -20, -60}, {  26,   6}, { -70,-128}, { -29,  66}, {  76, -46}, {-196, -90},
};

/* ---- small deterministic RNG ---- */
static unsigned rngState = 1;
static unsigned Rnd(void) {
    rngState = rngState * 1664525u + 1013904223u;
    return rngState >> 8;
}

/* signed distance from a point to a solid, and the direction straight out of it */
static float SolidDist(const Solid *o, float x, float z, float *nx, float *nz) {
    float dx = x - o->x, dz = z - o->z;
    float lx = dx * o->c - dz * o->s, lz = dx * o->s + dz * o->c;      /* into the box's own axes */
    float qx = fabsf(lx) - o->hw, qz = fabsf(lz) - o->hd, ox, oz, d;
    if (qx > 0 || qz > 0) {                                            /* outside the core rectangle */
        ox = qx > 0 ? (lx < 0 ? -qx : qx) : 0;
        oz = qz > 0 ? (lz < 0 ? -qz : qz) : 0;
        d = sqrtf(ox * ox + oz * oz);
        ox /= d; oz /= d;
    } else if (qx > qz) { ox = lx < 0 ? -1 : 1; oz = 0; d = qx; }
    else { ox = 0; oz = lz < 0 ? -1 : 1; d = qz; }
    if (o->hw == 0 && o->hd == 0 && d < 1e-5f) { ox = 1; oz = 0; }
    *nx = ox * o->c + oz * o->s;
    *nz = -ox * o->s + oz * o->c;
    return d - o->r;
}

bool GameBlocked(float x, float z, float radius) {
    if (!WorldInside(x, z)) return true;
    float nx, nz;
    for (int i = 0; i < NUM_SOLIDS; i++)
        if (SolidDist(&SOLIDS[i], x, z, &nx, &nz) < radius) return true;
    return false;
}

void GameInit(unsigned seed) {
    static bool worldBuilt = false;
    if (!worldBuilt) {                    /* the valley and what blocks the way are the same every game */
        worldBuilt = true;
        SceneGenerate(NULL);
        for (int i = 0; i < NUM_QUESTS; i++)
            if (NPC_TABLE[i].yOff == 0) SolidCircle(NPC_TABLE[i].x, NPC_TABLE[i].z, 1.6);
    }
    memset(&G, 0, sizeof(G));
    memcpy(G.npcs, NPC_TABLE, sizeof(NPC_TABLE));

    /* shuffle items over the hiding spots, keeping each away from its owner */
    rngState = seed ? seed : 1;
    int order[NUM_SPOTS];
    for (int tries = 0; tries < 500; tries++) {
        for (int i = 0; i < NUM_SPOTS; i++) order[i] = i;
        for (int i = NUM_SPOTS - 1; i > 0; i--) {
            int j = (int)(Rnd() % (unsigned)(i + 1));
            int tmp = order[i]; order[i] = order[j]; order[j] = tmp;
        }
        bool ok = true;
        for (int i = 0; i < NUM_QUESTS && ok; i++)
            ok = hypotf(SPOTS[order[i]][0] - G.npcs[i].x, SPOTS[order[i]][1] - G.npcs[i].z) >= ITEM_MIN_DIST;
        if (ok) break;
    }
    for (int i = 0; i < NUM_QUESTS; i++)
        G.items[i] = (Item){ SPOTS[order[i]][0], SPOTS[order[i]][1], ITEM_GROUND };

    G.player = (Player){ .x = 0, .z = 20, .facing = PI, .held = -1 };   /* on the road south of Banbury Cross, looking at it */
}

void GameMovePlayer(float dx, float dz) {
    float x = G.player.x + dx, z = G.player.z + dz, nx, nz;
    for (int pass = 0; pass < 3; pass++)
        for (int i = 0; i < NUM_SOLIDS; i++) {
            float d = SolidDist(&SOLIDS[i], x, z, &nx, &nz);
            if (d < PLAYER_R) { x += nx * (PLAYER_R - d); z += nz * (PLAYER_R - d); }
        }
    /* the map's edge, and the river along the south */
    float lim = WORLD_W / 2 - 3;
    if (x < -lim) x = -lim;
    if (x > lim) x = lim;
    if (z < -WORLD_D / 2 + 3) z = -WORLD_D / 2 + 3;
    float south = (float)WorldRiverZ(x) - 11;
    if (z > south) z = south;
    G.player.x = x;
    G.player.z = z;
}

Target GameFindTarget(void) {
    Target best = { TARGET_NONE, -1 };
    float bestScore = 1.0f;       /* distance as a fraction of reach; must be < 1 */
    /* carrying exactly what a character in reach wants always beats nearby clutter */
    int h = G.player.held;
    if (h >= 0 && !G.npcs[h].done &&
        hypotf(G.npcs[h].x - G.player.x, G.npcs[h].z - G.player.z) < NPC_REACH)
        return (Target){ TARGET_NPC, h };
    for (int i = 0; i < NUM_QUESTS; i++) {
        if (G.items[i].state == ITEM_GROUND) {
            float s = hypotf(G.items[i].x - G.player.x, G.items[i].z - G.player.z) / ITEM_REACH;
            if (s < bestScore) { bestScore = s; best = (Target){ TARGET_ITEM, i }; }
        }
        float s = hypotf(G.npcs[i].x - G.player.x, G.npcs[i].z - G.player.z) / NPC_REACH;
        if (s < bestScore) { bestScore = s; best = (Target){ TARGET_NPC, i }; }
    }
    return best;
}

void GameAction(void) {
    if (G.won) return;
    Target t = GameFindTarget();
    Player *p = &G.player;
    if (t.type == TARGET_ITEM) {
        int old = p->held;
        if (old >= 0) {                       /* one thing at a time: swap */
            G.items[old].state = ITEM_GROUND;
            G.items[old].x = G.items[t.index].x;
            G.items[old].z = G.items[t.index].z;
        }
        G.items[t.index].state = ITEM_HELD;
        p->held = t.index;
    } else if (t.type == TARGET_NPC) {
        Npc *n = &G.npcs[t.index];
        n->bubbleTimer = 4.0f;
        if (n->done) {
            n->bubble = BUBBLE_THANKS;
        } else if (p->held == t.index) {
            G.items[p->held].state = ITEM_DELIVERED;
            p->held = -1;
            n->done = true;
            n->bubble = BUBBLE_THANKS;
            G.score++;
            if (G.score == NUM_QUESTS) G.won = true;
        } else {
            n->bubble = (p->held >= 0) ? BUBBLE_NO : BUBBLE_WANT;
        }
    }
}

void GameDrop(void) {
    Player *p = &G.player;
    if (p->held < 0 || G.won) return;
    G.items[p->held] = (Item){ p->x, p->z, ITEM_GROUND };
    p->held = -1;
}

void GameUpdate(float dt) {
    if (!G.won) G.time += dt;
    for (int i = 0; i < NUM_QUESTS; i++) {
        if (G.npcs[i].bubbleTimer > 0) {
            G.npcs[i].bubbleTimer -= dt;
            if (G.npcs[i].bubbleTimer <= 0) G.npcs[i].bubble = BUBBLE_NONE;
        }
    }
}
