/* The lie of the land: heights, the river, footpaths, and what blocks the way.
   Heights are in double precision because the scenery generator's random sequence depends on
   exact comparisons against them. */
#include "game.h"
#include <math.h>
#include <stdlib.h>

#define W ((double)WORLD_W)
#define D ((double)WORLD_D)

WPath   WPATHS[16];
int     NUM_WPATHS = 0;
Excl   *EXCL = NULL;
int     NUM_EXCL = 0;
Solid   SOLIDS[MAX_SOLIDS];
int     NUM_SOLIDS = 0;
TreeDot TREES[MAX_TREES];
int     NUM_TREES = 0;

static int exclCap = 0;
static bool ready = false;
static struct { double x, z, r, h; } flats[40];
static int nflats = 0;

/* hills: x, z, height, spread */
static const double BUMPS[9][4] = {
    { -186, -128, 15, 15 }, { -194, -56, 8, 16 }, { -114, -134, 6, 18 },
    { 182, -126, 11, 17 }, { 112, -136, 6, 16 }, { 190, -60, 5, 18 },
    { -196, 60, 4, 16 }, { -110, 56, 3, 20 }, { 210, 126, 16, 11 },
};

static double SStep(double a, double b, double x) {
    double t = (x - a) / (b - a);
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    return t * t * (3 - 2 * t);
}

P2 WorldCell(int col, int row, double dx, double dz) {
    return (P2){ -W / 2 + (col + .5) * CELL + dx, -D / 2 + (row - .5) * CELL + dz };
}

double WorldRiverZ(double x) { return D / 2 - 9 + 17 * exp(-(x * x) / (2 * 75.0 * 75.0)) + 2.5 * sin(x * .05); }

/* The east river runs down the map's east edge from a gorge in the northern mountains and joins
   the main river at the south-east corner. */
double WorldEastX(double z) { return W / 2 + 11 + 2 * sin(z * .045); }

/* distance to the middle of the nearest river */
double WorldWater(double x, double z) {
    double rz = WorldRiverZ(x), d = fabs(z - rz);
    if (z < rz) {
        double e = fabs(x - WorldEastX(z));
        if (z < -230) e += (-230 - z) * .4;                    /* it narrows to nothing up in the gorge */
        if (e < d) d = e;
    }
    return d;
}

/* The valley is closed to the west and north by a bank: a step in the ground just too high to
   climb, with the slopes carrying on behind it. */
#define STEP_N (-D / 2 + 2)
#define STEP_H 3.4
#define WEST_RUN 8.0
/* The northern bank is a straight step, one grid row deep. To the west the ground simply climbs:
   a grassy slope whose foot wanders in and out, too steep to walk up. */
double WorldWestX(double z) { return -W / 2 - 1 + 2.2 * sin(z * .07) + 1.2 * sin(z * .19 + 1); }
double WorldBankN(double x, double z) { (void)x; return STEP_N - z; }      /* distance past the foot of each bank */
double WorldBankW(double x, double z) { return WorldWestX(z) - x; }

/* rolling ground, the hills, and the mountains that ring the valley */
double WorldBaseH(double x, double z) {
    double h = 1.6 * sin(x * .045 + 1.3) * cos(z * .05) + 1.1 * sin((x + z) * .08) + 2.2 * sin(x * .017) * sin(z * .023 + .6);
    for (int i = 0; i < 9; i++) {
        double bx = x - BUMPS[i][0], bz = z - BUMPS[i][1], s = BUMPS[i][3];
        h += BUMPS[i][2] * exp(-(bx * bx + bz * bz) / (2 * s * s));
    }
    double north = -D / 2 - z;
    if (north > 0) h += SStep(0, 170, north) * (34 + 30 * fabs(sin(x * .021 + .4)) + 16 * sin(x * .053 + 2) + 9 * sin(x * .11 + z * .03));
    double side = fabs(x) - W / 2;
    if (side > -10) h += SStep(-10, 130, side) * (24 + 10 * sin(z * .04) + 6 * sin(z * .11));
    double south = z - WorldRiverZ(x) - 16;
    if (south > 0) h += SStep(0, 150, south) * (16 + 6 * sin(x * .03));
    return h;
}

/* the ground as built: levelled under buildings, cut by the river */
double WorldH(double x, double z) {
    double h = WorldBaseH(x, z);
    for (int i = 0; i < nflats; i++) {
        double d = hypot(x - flats[i].x, z - flats[i].z);
        if (d < flats[i].r + 12) h += (flats[i].h - h) * SStep(flats[i].r + 12, flats[i].r, d);
    }
    double en = WorldBankN(x, z), ew = WorldBankW(x, z), up = 0;
    if (en > 0) up = STEP_H * SStep(0, 1, en) * SStep(140, 40, en);
    if (ew > 0) up = fmax(up, (7.5 + 1.5 * sin(z * .11 + 2)) * SStep(0, WEST_RUN, ew) * SStep(140, 40, ew));
    h += up;
    double dz = WorldWater(x, z);
    if (dz < 24) {
        h += (0.6 - h) * SStep(24, 12, dz);
        h += (-3.4 - h) * SStep(9, 4, dz);
    }
    return h;
}

/* a room's floor is flat, except for the two staircases in the castle hall */
float WorldRoomFloor(int b, float x, float z) {
    if (b != B_CASTLE || fabsf(x) < STAIR_X || z >= STAIR_FOOT_Z) return 0;
    if (z <= STAIR_TOP_Z) return STAIR_H;
    return STAIR_H * (STAIR_FOOT_Z - z) / (STAIR_FOOT_Z - STAIR_TOP_Z);
}
float WorldRoofY(void) { return (float)WorldH(CASTLE_X, CASTLE_Z) + ROOF_H; }
bool WorldOverRoof(float x, float z) {
    return fabsf(x - (float)CASTLE_X) <= ROOF_HW && z - (float)CASTLE_Z >= ROOF_Z0 && z - (float)CASTLE_Z <= ROOF_Z1;
}

/* what actors stand on: a room's floor indoors, the valley outdoors, or the castle roof when up there */
float GroundHeight(float x, float z) {
    if (G.inside >= 0) return WorldRoomFloor(G.inside, x, z);
    if (G.roof && WorldOverRoof(x, z)) return WorldRoofY();
    return (float)WorldH(x, z);
}

static double SegDist(double px, double pz, P2 a, P2 b) {
    double dx = b.x - a.x, dz = b.z - a.z, l = dx * dx + dz * dz;
    double t = l ? ((px - a.x) * dx + (pz - a.z) * dz) / l : 0;
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    return hypot(px - a.x - t * dx, pz - a.z - t * dz);
}

double WorldPathDist(double x, double z) {
    double m = 1e9;
    for (int i = 0; i < NUM_WPATHS; i++)
        for (int k = 0; k < WPATHS[i].n - 1; k++) {
            double d = SegDist(x, z, WPATHS[i].p[k], WPATHS[i].p[k + 1]) - WPATHS[i].w;
            if (d < m) m = d;
        }
    return m;
}

/* The paths as they are laid out are straight runs between corners. As they are seen they wander:
   the ground is looked up a little to one side, by an amount that swings slowly from place to
   place and dies away near every corner, so paths still meet doors, gates and each other. */
static void PathSway(double x, double z, double *ux, double *uz) {
    double near = 1e9;
    for (int i = 0; i < NUM_WPATHS; i++)
        for (int k = 0; k < WPATHS[i].n; k++) {
            double d = hypot(x - WPATHS[i].p[k].x, z - WPATHS[i].p[k].z);
            if (d < near) near = d;
        }
    double damp = SStep(1.5, 10, near);
    *ux = damp * (.75 * sin(z * .105 + 1.3 * sin(x * .05)) + .3 * sin(z * .29 + 1.7));
    *uz = damp * (.75 * sin(x * .115 + 1.1 * sin(z * .06) + 2) + .3 * sin(x * .31 + .4));
}
/* distance to the edge of the nearest path as drawn: wandering, swelling and narrowing, ragged */
double WorldPathLook(double x, double z) {
    double ux, uz, m = 1e9;
    PathSway(x, z, &ux, &uz);
    double swell = 1 + .16 * sin(x * .21 + z * .17) + .08 * sin(x * .53 - z * .47 + 1);
    for (int i = 0; i < NUM_WPATHS; i++) {
        double a = .55 * WPATHS[i].w, px = x + ux * a, pz = z + uz * a;
        for (int k = 0; k < WPATHS[i].n - 1; k++) {
            double d = SegDist(px, pz, WPATHS[i].p[k], WPATHS[i].p[k + 1]) - WPATHS[i].w * swell;
            if (d < m) m = d;
        }
    }
    return m + .3 * sin(x * 1.9 + 2 * sin(z * .7)) * sin(z * 2.1 + x * .6);
}
/* moves a point laid out against a straight path of half width w to where that path is drawn */
void WorldPathShift(double w, double *x, double *z) {
    double ux, uz;
    PathSway(*x, *z, &ux, &uz);
    *x -= ux * .55 * w; *z -= uz * .55 * w;
}

bool WorldNight(float x, float z) {
    int c = (int)floorf((x + WORLD_W / 2) / CELL), r = (int)floorf((z + WORLD_D / 2) / CELL);
    return (r == 0 && (c == 5 || c == 6)) || (r == 1 && c == 6);          /* F1, G1, G2 */
}

bool WorldInside(float x, float z) {
    return x >= (float)WorldWestX(z) + 1 && x <= (float)WorldEastX(z) - 11 && z >= -WORLD_D / 2 + 3 && z <= (float)WorldRiverZ(x) - 11;
}

void ExclAdd(double x, double z, double r) {
    if (NUM_EXCL == exclCap) {
        exclCap = exclCap ? exclCap * 2 : 4096;
        EXCL = realloc(EXCL, (size_t)exclCap * sizeof(Excl));
    }
    EXCL[NUM_EXCL++] = (Excl){ x, z, r };
}

void SolidBox(double x, double z, double hw, double hd, double rot, double r) {
    if (NUM_SOLIDS < MAX_SOLIDS)
        SOLIDS[NUM_SOLIDS++] = (Solid){ (float)x, (float)z, (float)hw, (float)hd, (float)cos(rot), (float)sin(rot), (float)r };
}
void SolidCircle(double x, double z, double r) { SolidBox(x, z, 0, 0, 0, r); }
void SolidLine(double x1, double z1, double x2, double z2, double r) {
    /* a box's local z axis points along (sin rot, cos rot) */
    SolidBox((x1 + x2) / 2, (z1 + z2) / 2, 0, hypot(x2 - x1, z2 - z1) / 2, atan2(x2 - x1, z2 - z1), r);
}
void TreeAdd(double x, double z, double size) {
    if (NUM_TREES < MAX_TREES) TREES[NUM_TREES++] = (TreeDot){ (float)x, (float)z, (float)size };
}

static void Flat(double x, double z, double r) {
    flats[nflats].x = x; flats[nflats].z = z; flats[nflats].r = r; flats[nflats].h = WorldBaseH(x, z);
    nflats++;
    ExclAdd(x, z, r + 1);
}
/* the long level strip a walled home stands on */
static void HomeFlat(double x, double z1, double z2) {
    double h = WorldBaseH(x, (z1 + z2) / 2);
    for (double z = z1; z <= z2; z += 20) {
        flats[nflats].x = x; flats[nflats].z = z; flats[nflats].r = 20; flats[nflats].h = h;
        nflats++;
        ExclAdd(x, z, 4);
    }
}
static WPath *NewPath(double w) {
    WPath *p = &WPATHS[NUM_WPATHS++];
    p->w = w; p->n = 0;
    return p;
}
static void Pt(WPath *p, double x, double z) { p->p[p->n++] = (P2){ x, z }; }
static void Path(double w, int n, const double *xz) {
    WPath *p = NewPath(w);
    for (int i = 0; i < n; i++) Pt(p, xz[i * 2], xz[i * 2 + 1]);
}
#define PATH(w, ...) do { static const double q[] = { __VA_ARGS__ }; Path(w, (int)(sizeof(q) / sizeof(q[0]) / 2), q); } while (0)

void WorldInit(void) {
    if (ready) return;
    ready = true;

    /* level ground, in the order that decides how overlapping patches blend */
    for (int sx = -1; sx <= 1; sx += 2) { HomeFlat(sx * 57, -98, -48); HomeFlat(sx * 57, -2, 58); }
    Flat(CASTLE_X, CASTLE_Z, 26);
    Flat(-60, -139, 15); Flat(0, -139, 15); Flat(60, -139, 15);
    Flat(SCHOOL_X, SCHOOL_Z, 15);
    Flat(CROOKED_X, CROOKED_Z, 11);
    Flat(CROSS_X, CROSS_Z, 15);
    Flat(SHOE_X, SHOE_Z, 15);
    Flat(0, 62, 18);
    Flat(C5_X, C5_Z, 15);
    Flat(D5_X, D5_Z, 11);
    ExclAdd(YELLOW_X, YELLOW_Z, 15); ExclAdd(PUMPKIN_X, PUMPKIN_Z, 11); ExclAdd(C4_X, C4_Z, 15); ExclAdd(E4_X, E4_Z, 15);
    flats[nflats].x = WELL_X; flats[nflats].z = WELL_Z; flats[nflats].r = 3; flats[nflats].h = WorldBaseH(WELL_X, WELL_Z);
    nflats++;
    ExclAdd(WELL_X, WELL_Z, 6); ExclAdd(COW_X, COW_Z, 5); ExclAdd(BIGTREE_X, BIGTREE_Z, 11);

    /* footpaths */
    PATH(3.2, 0, -104, 0, -36.5);
    PATH(3.2, 0, -13.5, 0, 76, 0, 96, 5, 110, 3, 123, -6, 121);
    {   /* roundabout around Banbury Cross */
        WPath *p = NewPath(2.6);
        for (int i = 0; i <= 40; i++) {
            double a = i / 40.0 * PI * 2;
            Pt(p, CROSS_X + cos(a) * 10.5, CROSS_Z + sin(a) * 10.5);
        }
    }
    PATH(1.8, -100, -138, -40, -140, 40, -140, 100, -138);
    PATH(2.4, -88, -25, -11.5, -25);
    PATH(2.4, 11.5, -25, 88, -25, 100, -28, 116, -30);
    for (int sx = -1; sx <= 1; sx += 2) {
        WPath *p = NewPath(2);
        Pt(p, sx * 57, -62); Pt(p, sx * 57, -25);
        p = NewPath(2);                                        /* south houses: the door faces the middle */
        Pt(p, sx * 47.6, 30); Pt(p, sx * 40, 30); Pt(p, sx * 37, 50); Pt(p, 0, 50);
    }
    PATH(2, 120, -56, 116, -30, 124, 10, 112, 50, 118, 90, 120, 128);
    PATH(2, 189.4, 5.6, 189.4, 22, 178, 40, 168, 70, 160, 100);
    PATH(2, -186, -125, -172, -104, -166, -80, -176, -56, -170, -24, -160, -14, -162, -.5);
    PATH(1.5, CROOKED_X + 4.4, CROOKED_Z + 1.5, CROOKED_X + 13, CROOKED_Z + 1.5);
    {
        WPath *p = NewPath(2.2);
        Pt(p, -164, 1);
        for (int x = -162; x <= -112; x += 4) Pt(p, x, 4 + 8 * sin((x + 160) * .085));
        Pt(p, -100, -20); Pt(p, -88, -25);
    }

    /* keep plants off the spots each screen is best seen from */
    ExclAdd(-60, -141, 8); ExclAdd(60, -141, 8); ExclAdd(-60, -27, 8); ExclAdd(60, -27, 8);
    static const double KS[3] = { .3, .5, .72 };
    for (int c = 0; c < 7; c++)
        for (int r = 1; r <= 5; r++) {
            P2 p = WorldCell(c, r, 0, 0);
            for (int k = 0; k < 3; k++) ExclAdd(p.x, p.z + CELL * KS[k], KS[k] < .4 ? 6 : 10);
        }
}
