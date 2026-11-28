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
    /* name                      x      z     yOff body            accent          hat           dress  scale kind */
    { "Old King Cole",          -4.0f, -45.0f, 0, C(120,40,140),  C(240,240,240), HAT_CROWN,    true,  1.15f, KIND_PERSON },
    { "Queen of Hearts",         4.0f, -45.0f, 0, C(205,35,60),   C(60,30,30),    HAT_CROWN,    true,  1.10f, KIND_PERSON },
    { "Humpty Dumpty",          32.0f, -40.0f, 3, C(245,236,215), C(200,40,40),   HAT_NONE,     false, 1.20f, KIND_EGG },
    { "Jack and Jill",          44.0f,  -3.0f, 0, C(60,110,200),  C(235,120,160), HAT_NONE,     false, 0.85f, KIND_PAIR },
    { "Old Woman of the Shoe",  42.0f,  30.0f, 0, C(130,110,150), C(245,245,245), HAT_BONNET,   true,  1.00f, KIND_PERSON },
    { "Peter",                  14.0f,  42.5f, 0, C(70,140,70),   C(90,60,40),    HAT_STRAW,    false, 1.05f, KIND_PERSON },
    { "Mary",                  -16.0f,  42.0f, 0, C(240,140,170), C(250,240,200), HAT_BONNET,   true,  0.95f, KIND_PERSON },
    { "Bo Peep",               -43.0f,  32.0f, 0, C(120,180,235), C(255,255,255), HAT_BONNET,   true,  0.95f, KIND_PERSON },
    { "Little Boy Blue",       -49.0f,   7.0f, 0, C(40,80,200),   C(30,50,140),   HAT_CAP,      false, 0.85f, KIND_PERSON },
    { "Mother Hubbard",        -40.0f, -21.0f, 0, C(140,90,60),   C(240,235,220), HAT_BONNET,   true,  1.00f, KIND_PERSON },
    { "Miss Muffet",           -20.3f, -20.0f, 0, C(245,210,80),  C(110,70,40),   HAT_NONE,     true,  0.85f, KIND_PERSON },
    { "Jack Horner",           -23.0f, -43.0f, 0, C(235,130,50),  C(70,45,30),    HAT_NONE,     false, 0.80f, KIND_PERSON },
    { "The Crooked Man",        17.0f,  15.0f, 0, C(40,90,70),    C(35,35,40),    HAT_TOP,      false, 1.10f, KIND_PERSON },
    { "Jack Be Nimble",         -9.0f,  19.0f, 0, C(200,50,50),   C(220,180,90),  HAT_NONE,     false, 0.90f, KIND_PERSON },
    { "The Fiddling Cat",      -27.0f,   8.0f, 0, C(235,150,60),  C(250,240,225), HAT_NONE,     false, 1.00f, KIND_CAT },
    { "Tommy Tucker",            5.0f,  21.0f, 0, C(40,150,150),  C(120,70,40),   HAT_CAP,      false, 0.85f, KIND_PERSON },
    { "Wee Willie Winkie",       3.0f, -20.0f, 0, C(240,240,250), C(90,120,220),  HAT_NIGHTCAP, true,  0.90f, KIND_PERSON },
    { "Simple Simon",           46.0f, -45.0f, 0, C(200,170,110), C(110,80,50),   HAT_STRAW,    false, 1.00f, KIND_PERSON },
};

/* hiding places for lost items */
const float SPOTS[NUM_SPOTS][2] = {
    {-60,-58}, {-10,-34}, { 14,-30}, { 60,-30}, { 60, 10}, { 30,-22}, { 58, 52},
    { 30, 44}, {  0, 58}, {-34, 56}, {-60, 56}, {-60, 22}, {-62,-12}, {-56,-44},
    {-16,-60}, { 18,-58}, { 44,-60}, { 12, 10}, {-10,-10}, { 30, 10}, {-38, -8},
    {-30, 28}, { -4, 32}, { 26, 32}, { 62, -8}, { 10,-44}, {-36,-36},
};

/* footpaths: x1, z1, x2, z2 */
const float PATHS[][4] = {
    {  0,  0,   0,-46}, {  0,  0,   0, 38}, {  0, 38,  13, 42}, {  0, 38, -15, 41},
    {  0,  0,  36,  0}, { 36,  0,  43, -2}, { 30,  0,  41, 29},
    {  0,-34,  31,-37}, { 31,-37,  45,-44},
    {  0,  0, -48,  6}, {-30,  4, -43, 31}, {-20,  2, -21,-18},
    {-21,-18, -40,-22}, {-21,-18, -24,-42},
    {  0, 19,  -8, 19}, {  0, 20,   5, 21}, {  5, 21,  16, 16}, {  0,-20,   3,-20},
};
const int NUM_PATHS = sizeof(PATHS) / sizeof(PATHS[0]);

/* ---- small deterministic RNG ---- */
static unsigned rngState = 1;
static unsigned Rnd(void) {
    rngState = rngState * 1664525u + 1013904223u;
    return rngState >> 8;
}
static float RndF(float lo, float hi) { return lo + (hi - lo) * (float)(Rnd() % 100000) / 100000.0f; }

float GroundHeight(float x, float z) {
    float dx = x - HILL_X, dz = z - HILL_Z;
    float d = sqrtf(dx * dx + dz * dz);
    if (d >= HILL_R) return 0.0f;
    return HILL_H * 0.5f * (1.0f + cosf(PI * d / HILL_R));
}

static void AddCol(float x, float z, float r) {
    if (G.ncol < MAX_COLLIDERS) G.col[G.ncol++] = (Circle){ x, z, r };
}

bool GameBlocked(float x, float z, float radius) {
    if (fabsf(x) > WORLD_HALF || fabsf(z) > WORLD_HALF) return true;
    for (int i = 0; i < G.ncol; i++) {
        float dx = x - G.col[i].x, dz = z - G.col[i].z, rr = G.col[i].r + radius;
        if (dx * dx + dz * dz < rr * rr) return true;
    }
    return false;
}

static float DistToSegment(float px, float pz, const float *s) {
    float vx = s[2] - s[0], vz = s[3] - s[1];
    float t = ((px - s[0]) * vx + (pz - s[1]) * vz) / (vx * vx + vz * vz);
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    float dx = px - (s[0] + t * vx), dz = pz - (s[1] + t * vz);
    return sqrtf(dx * dx + dz * dz);
}

static void BuildColliders(void) {
    G.ncol = 0;
    AddCol(0, 0, 2.6f);                                   /* fountain */
    /* castle */
    AddCol(-4, -56, 5.5f); AddCol(4, -56, 5.5f); AddCol(0, -55, 4.5f);
    AddCol(-8, -51, 2.6f); AddCol(8, -51, 2.6f); AddCol(-8, -61, 2.6f); AddCol(8, -61, 2.6f);
    for (float x = 24; x <= 40.01f; x += 1.6f) AddCol(x, -40, 1.2f);   /* Humpty's wall */
    AddCol(54, -50, 7.0f);                                /* pond */
    AddCol(HILL_X, HILL_Z, 1.7f);                         /* well */
    AddCol(44.5f, 36, 2.9f); AddCol(48.5f, 36, 2.6f); AddCol(51.2f, 36, 2.0f);  /* shoe */
    AddCol(14, 50, 5.0f);                                 /* pumpkin house */
    AddCol(-54, 4, 3.3f);                                 /* haystack */
    AddCol(-46, -26, 4.6f);                               /* Hubbard cottage */
    AddCol(-22, -20, 0.9f);                               /* tuffet */
    AddCol(-24.5f, -22, 0.7f);                            /* spider tree */
    AddCol(-28, -48, 4.6f);                               /* Horner cottage */
    AddCol(22, 20, 4.4f);                                 /* crooked house */
    AddCol(-14, 24, 4.4f);                                /* Nimble cottage */
    AddCol(-34, 12, 5.2f);                                /* barn */
    AddCol(10, 26, 4.4f);                                 /* inn */
    AddCol(6, -24, 3.0f);                                 /* clock tower */
    /* sheep pen fence, centre (-50,38), 10 x 8, gap in the east side */
    for (float x = -55; x <= -45.01f; x += 1.0f) { AddCol(x, 34, 0.45f); AddCol(x, 42, 0.45f); }
    for (float z = 34; z <= 42.01f; z += 1.0f) {
        AddCol(-55, z, 0.45f);
        if (z < 36.5f || z > 39.5f) AddCol(-45, z, 0.45f);
    }
    for (int i = 0; i < NUM_QUESTS; i++)
        if (G.npcs[i].yOff == 0) AddCol(G.npcs[i].x, G.npcs[i].z, 0.8f);
}

static void BuildTrees(void) {
    unsigned saved = rngState;
    rngState = 20261128u;                 /* the forest is the same every game */
    G.ntrees = 0;
    for (int attempt = 0; attempt < 3000 && G.ntrees < MAX_TREES; attempt++) {
        float x = RndF(-64, 64), z = RndF(-64, 64);
        if (GameBlocked(x, z, 3.5f)) continue;
        if (GroundHeight(x, z) > 2.5f) continue;
        bool bad = false;
        for (int i = 0; i < NUM_PATHS && !bad; i++) bad = DistToSegment(x, z, PATHS[i]) < 3.0f;
        for (int i = 0; i < NUM_SPOTS && !bad; i++)
            bad = hypotf(x - SPOTS[i][0], z - SPOTS[i][1]) < 3.5f;
        for (int i = 0; i < NUM_QUESTS && !bad; i++)
            bad = hypotf(x - G.npcs[i].x, z - G.npcs[i].z) < 6.0f;
        if (hypotf(x, z - 6) < 8) bad = true;                               /* start area */
        if (x > -57 && x < -43 && z > 32 && z < 44) bad = true;             /* sheep pen */
        if (x > -23 && x < -9 && z > 43 && z < 53) bad = true;              /* garden */
        if (bad) continue;
        G.trees[G.ntrees++] = (Tree){ x, z, RndF(0.8f, 1.5f), (int)(Rnd() % 3) };
        AddCol(x, z, 0.7f);
    }
    rngState = saved;
}

void GameInit(unsigned seed) {
    memset(&G, 0, sizeof(G));
    memcpy(G.npcs, NPC_TABLE, sizeof(NPC_TABLE));
    BuildColliders();
    BuildTrees();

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
            ok = hypotf(SPOTS[order[i]][0] - G.npcs[i].x, SPOTS[order[i]][1] - G.npcs[i].z) >= 20.0f;
        if (ok) break;
    }
    for (int i = 0; i < NUM_QUESTS; i++)
        G.items[i] = (Item){ SPOTS[order[i]][0], SPOTS[order[i]][1], ITEM_GROUND };

    G.player = (Player){ .x = 0, .z = 6, .facing = PI, .held = -1 };
}

void GameMovePlayer(float dx, float dz) {
    const float pr = 0.6f;
    float x = G.player.x + dx, z = G.player.z + dz;
    for (int pass = 0; pass < 3; pass++) {
        for (int i = 0; i < G.ncol; i++) {
            float ox = x - G.col[i].x, oz = z - G.col[i].z, rr = G.col[i].r + pr;
            float d2 = ox * ox + oz * oz;
            if (d2 < rr * rr) {
                float d = sqrtf(d2);
                if (d < 0.0001f) { ox = 1; oz = 0; d = 1; }
                x = G.col[i].x + ox / d * rr;
                z = G.col[i].z + oz / d * rr;
            }
        }
    }
    if (x < -WORLD_HALF) x = -WORLD_HALF;
    if (x > WORLD_HALF) x = WORLD_HALF;
    if (z < -WORLD_HALF) z = -WORLD_HALF;
    if (z > WORLD_HALF) z = WORLD_HALF;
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
