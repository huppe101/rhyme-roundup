#include "game.h"
#include "rlgl.h"
#include <math.h>

#define RGB(r, g, b) ((Color){ r, g, b, 255 })

static const Color SKIN   = { 250, 205, 170, 255 };
static const Color STONE  = { 170, 170, 175, 255 };
static const Color STONE2 = { 140, 140, 150, 255 };
static const Color WOOD   = { 130, 90, 55, 255 };
static const Color WOOD2  = { 95, 65, 40, 255 };
static const Color METAL  = { 190, 195, 205, 255 };
static const Color GOLDC  = { 240, 195, 60, 255 };
static const Color CRUST  = { 215, 165, 95, 255 };
static const Color DARKC  = { 45, 42, 48, 255 };
static const Color LEAF   = { 60, 135, 65, 255 };
static const Color LEAF2  = { 45, 110, 60, 255 };

/* ---------- primitive helpers ---------- */

static void Box(float x, float y, float z, float w, float h, float d, Color c) {
    DrawCube((Vector3){ x, y, z }, w, h, d, c);
}
static void Cyl(float x, float y, float z, float rTop, float rBot, float h, Color c) {
    DrawCylinder((Vector3){ x, y, z }, rTop, rBot, h, 14, c);
}
static void Ball(float x, float y, float z, float r, Color c) {
    DrawSphereEx((Vector3){ x, y, z }, r, 8, 12, c);
}
static void Ell(float x, float y, float z, float rx, float ry, float rz, Color c) {
    rlPushMatrix();
    rlTranslatef(x, y, z);
    rlScalef(rx, ry, rz);
    DrawSphereEx((Vector3){ 0, 0, 0 }, 1.0f, 8, 14, c);
    rlPopMatrix();
}
static void Rod(float x1, float y1, float z1, float x2, float y2, float z2, float r1, float r2, Color c) {
    DrawCylinderEx((Vector3){ x1, y1, z1 }, (Vector3){ x2, y2, z2 }, r1, r2, 10, c);
}
static void Quad(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Color col) {
    DrawTriangle3D(a, b, c, col);
    DrawTriangle3D(a, c, d, col);
}
/* gabled roof with its ridge along x */
static void Roof(float w, float d, float y, float h, Color c) {
    Vector3 a = { -w / 2, y, -d / 2 }, b = { w / 2, y, -d / 2 };
    Vector3 cc = { w / 2, y, d / 2 }, dd = { -w / 2, y, d / 2 };
    Vector3 r1 = { -w / 2, y + h, 0 }, r2 = { w / 2, y + h, 0 };
    Quad(a, b, r2, r1, c);
    Quad(dd, cc, r2, r1, c);
    DrawTriangle3D(a, dd, r1, c);
    DrawTriangle3D(b, cc, r2, c);
}

/* ---------- lost items: about one unit big, standing on the origin ---------- */

void DrawItemModel(int id) {
    switch (id) {
    case ITEM_BOWL:
        Cyl(0, 0, 0, 0.18f, 0.24f, 0.08f, GOLDC);
        Cyl(0, 0.08f, 0, 0.5f, 0.2f, 0.34f, GOLDC);
        Cyl(0, 0.40f, 0, 0.44f, 0.44f, 0.03f, RGB(150, 70, 40));
        Cyl(0, 0.28f, 0, 0.47f, 0.42f, 0.05f, RGB(200, 50, 60));
        break;
    case ITEM_TART:
        Cyl(0, 0, 0, 0.46f, 0.34f, 0.2f, CRUST);
        Cyl(0, 0.2f, 0, 0.38f, 0.38f, 0.04f, RGB(210, 30, 50));
        Ball(-0.1f, 0.25f, 0.02f, 0.12f, RGB(235, 60, 80));
        Ball(0.1f, 0.25f, 0.02f, 0.12f, RGB(235, 60, 80));
        Cyl(0, 0.08f, -0.02f, 0.2f, 0.0f, 0.18f, RGB(235, 60, 80));
        break;
    case ITEM_LADDER:
        Box(-0.24f, 0.55f, 0, 0.08f, 1.1f, 0.08f, WOOD);
        Box(0.24f, 0.55f, 0, 0.08f, 1.1f, 0.08f, WOOD);
        for (int i = 0; i < 4; i++) Box(0, 0.18f + 0.25f * i, 0, 0.5f, 0.06f, 0.06f, RGB(170, 125, 80));
        break;
    case ITEM_PAIL:
        Cyl(0, 0, 0, 0.38f, 0.27f, 0.55f, METAL);
        Cyl(0, 0.5f, 0, 0.34f, 0.34f, 0.06f, RGB(90, 150, 220));
        Box(-0.38f, 0.7f, 0, 0.04f, 0.35f, 0.04f, DARKC);
        Box(0.38f, 0.7f, 0, 0.04f, 0.35f, 0.04f, DARKC);
        Box(0, 0.88f, 0, 0.8f, 0.04f, 0.04f, DARKC);
        break;
    case ITEM_POT:
        Ell(0, 0.36f, 0, 0.46f, 0.36f, 0.46f, DARKC);
        Cyl(0, 0.6f, 0, 0.42f, 0.42f, 0.08f, RGB(70, 66, 74));
        Cyl(0, 0.66f, 0, 0.36f, 0.36f, 0.04f, RGB(225, 150, 60));
        Box(-0.52f, 0.55f, 0, 0.16f, 0.06f, 0.2f, RGB(70, 66, 74));
        Box(0.52f, 0.55f, 0, 0.16f, 0.06f, 0.2f, RGB(70, 66, 74));
        break;
    case ITEM_PUMPKIN:
        Ell(-0.14f, 0.36f, 0, 0.36f, 0.36f, 0.42f, RGB(240, 130, 30));
        Ell(0.14f, 0.36f, 0, 0.36f, 0.36f, 0.42f, RGB(240, 130, 30));
        Ell(0, 0.36f, 0, 0.3f, 0.38f, 0.46f, RGB(225, 115, 25));
        Rod(0, 0.68f, 0, 0.06f, 0.9f, 0, 0.06f, 0.04f, LEAF2);
        break;
    case ITEM_WATERCAN:
        Cyl(0, 0, 0, 0.3f, 0.3f, 0.55f, RGB(70, 170, 150));
        Rod(0.25f, 0.2f, 0, 0.7f, 0.65f, 0, 0.07f, 0.05f, RGB(70, 170, 150));
        Rod(0.68f, 0.63f, 0, 0.78f, 0.73f, 0, 0.06f, 0.14f, RGB(60, 140, 125));
        Box(-0.42f, 0.5f, 0, 0.28f, 0.05f, 0.08f, RGB(60, 140, 125));
        Box(-0.54f, 0.32f, 0, 0.05f, 0.4f, 0.08f, RGB(60, 140, 125));
        Box(-0.42f, 0.14f, 0, 0.28f, 0.05f, 0.08f, RGB(60, 140, 125));
        break;
    case ITEM_SHEEP:
        Ell(0, 0.5f, 0, 0.36f, 0.32f, 0.5f, RAYWHITE);
        Ball(0, 0.62f, -0.4f, 0.14f, RAYWHITE);
        Ell(0, 0.62f, 0.52f, 0.17f, 0.19f, 0.2f, DARKC);
        Ball(0, 0.78f, 0.4f, 0.17f, RAYWHITE);
        Box(-0.2f, 0.6f, 0.52f, 0.14f, 0.05f, 0.06f, DARKC);
        Box(0.2f, 0.6f, 0.52f, 0.14f, 0.05f, 0.06f, DARKC);
        for (int i = 0; i < 4; i++)
            Box((i & 1) ? 0.18f : -0.18f, 0.13f, (i & 2) ? 0.28f : -0.28f, 0.09f, 0.26f, 0.09f, DARKC);
        break;
    case ITEM_HORN:
        Rod(-0.45f, 0.25f, 0, 0.3f, 0.45f, 0, 0.04f, 0.14f, GOLDC);
        Rod(0.3f, 0.45f, 0, 0.5f, 0.52f, 0, 0.14f, 0.3f, GOLDC);
        Ball(-0.47f, 0.25f, 0, 0.07f, RGB(200, 150, 40));
        Box(-0.05f, 0.33f, 0, 0.1f, 0.2f, 0.2f, RGB(200, 60, 60));
        break;
    case ITEM_BONE:
        Rod(-0.35f, 0.2f, 0, 0.35f, 0.2f, 0, 0.08f, 0.08f, RAYWHITE);
        Ball(-0.4f, 0.28f, 0.0f, 0.13f, RAYWHITE); Ball(-0.4f, 0.12f, 0.0f, 0.13f, RAYWHITE);
        Ball(0.4f, 0.28f, 0.0f, 0.13f, RAYWHITE);  Ball(0.4f, 0.12f, 0.0f, 0.13f, RAYWHITE);
        break;
    case ITEM_SPOON:
        Rod(-0.5f, 0.12f, 0, 0.15f, 0.3f, 0, 0.04f, 0.05f, METAL);
        Ell(0.35f, 0.34f, 0, 0.24f, 0.08f, 0.17f, METAL);
        Ell(0.35f, 0.38f, 0, 0.18f, 0.04f, 0.12f, RGB(150, 155, 170));
        break;
    case ITEM_PIE:
        Cyl(0, 0, 0, 0.5f, 0.36f, 0.2f, METAL);
        Ell(0, 0.2f, 0, 0.46f, 0.26f, 0.46f, CRUST);
        Cyl(0, 0.18f, 0, 0.5f, 0.5f, 0.05f, RGB(190, 140, 75));
        Box(0, 0.45f, 0, 0.22f, 0.03f, 0.05f, RGB(120, 60, 100));
        Box(0, 0.45f, 0, 0.05f, 0.03f, 0.22f, RGB(120, 60, 100));
        break;
    case ITEM_COIN:
        rlPushMatrix();
        rlTranslatef(0, 0.45f, 0);
        rlRotatef(90, 1, 0, 0);
        Cyl(0, -0.04f, 0, 0.4f, 0.4f, 0.08f, RGB(225, 228, 235));
        Cyl(0, -0.05f, 0, 0.3f, 0.3f, 0.1f, RGB(170, 175, 190));
        rlPopMatrix();
        break;
    case ITEM_CANDLE:
        Cyl(0, 0, 0, 0.2f, 0.34f, 0.08f, GOLDC);
        Cyl(0, 0.08f, 0, 0.07f, 0.07f, 0.2f, GOLDC);
        Cyl(0, 0.28f, 0, 0.26f, 0.12f, 0.06f, GOLDC);
        Cyl(0, 0.34f, 0, 0.08f, 0.08f, 0.5f, RAYWHITE);
        Ell(0, 0.95f, 0, 0.07f, 0.13f, 0.07f, RGB(255, 150, 30));
        break;
    case ITEM_FIDDLE:
        rlPushMatrix();
        rlTranslatef(0, 0.5f, 0);
        rlRotatef(-25, 0, 0, 1);
        Ell(0, -0.2f, 0, 0.27f, 0.27f, 0.09f, RGB(165, 85, 40));
        Ell(0, 0.12f, 0, 0.21f, 0.21f, 0.09f, RGB(165, 85, 40));
        Box(0, 0.5f, 0.06f, 0.08f, 0.6f, 0.05f, DARKC);
        Box(0, 0.83f, 0.04f, 0.14f, 0.1f, 0.08f, RGB(120, 60, 30));
        Box(0, -0.18f, 0.1f, 0.14f, 0.04f, 0.04f, CRUST);
        rlPopMatrix();
        break;
    case ITEM_BREAD:
        Ell(0, 0.24f, 0, 0.5f, 0.24f, 0.26f, RGB(205, 150, 80));
        for (int i = -1; i <= 1; i++) Box(i * 0.24f, 0.44f, 0, 0.05f, 0.05f, 0.3f, RGB(240, 215, 160));
        break;
    case ITEM_LANTERN:
        Cyl(0, 0, 0, 0.26f, 0.3f, 0.08f, DARKC);
        Box(0, 0.36f, 0, 0.36f, 0.56f, 0.36f, RGB(255, 225, 110));
        for (int i = 0; i < 4; i++)
            Box((i & 1) ? 0.2f : -0.2f, 0.36f, (i & 2) ? 0.2f : -0.2f, 0.06f, 0.6f, 0.06f, DARKC);
        DrawCylinder((Vector3){ 0, 0.64f, 0 }, 0.05f, 0.36f, 0.2f, 4, DARKC);
        Box(0, 0.94f, 0, 0.24f, 0.04f, 0.04f, DARKC);
        Box(-0.12f, 0.88f, 0, 0.04f, 0.12f, 0.04f, DARKC);
        Box(0.12f, 0.88f, 0, 0.04f, 0.12f, 0.04f, DARKC);
        break;
    case ITEM_ROD:
        Rod(-0.45f, 0.08f, 0, 0.45f, 1.05f, 0, 0.045f, 0.02f, WOOD);
        Rod(-0.45f, 0.08f, 0, -0.25f, 0.3f, 0, 0.06f, 0.06f, WOOD2);
        Box(0.45f, 0.72f, 0, 0.015f, 0.66f, 0.015f, RAYWHITE);
        Ball(0.45f, 0.36f, 0, 0.09f, RGB(225, 45, 45));
        Ball(0.45f, 0.42f, 0, 0.07f, RAYWHITE);
        break;
    }
}

/* ---------- characters (standing on the origin, facing +z) ---------- */

static void DrawHat(Hat hat, Color accent) {
    switch (hat) {
    case HAT_NONE:
        Ell(0, 1.6f, -0.05f, 0.32f, 0.25f, 0.32f, accent);
        break;
    case HAT_CROWN:
        Ell(0, 1.58f, -0.06f, 0.31f, 0.24f, 0.31f, accent);
        Cyl(0, 1.74f, 0, 0.28f, 0.23f, 0.2f, GOLDC);
        for (int i = 0; i < 5; i++) {
            float a = i * 2 * PI / 5;
            Ball(sinf(a) * 0.26f, 1.97f, cosf(a) * 0.26f, 0.06f, RGB(220, 50, 60));
        }
        break;
    case HAT_BONNET:
        Ell(0, 1.58f, -0.1f, 0.37f, 0.35f, 0.34f, accent);
        Cyl(0, 1.36f, 0, 0.22f, 0.22f, 0.04f, accent);
        break;
    case HAT_CAP:
        Ell(0, 1.68f, 0, 0.32f, 0.17f, 0.32f, accent);
        Box(0, 1.66f, 0.32f, 0.4f, 0.05f, 0.24f, accent);
        break;
    case HAT_NIGHTCAP:
        Cyl(0, 1.66f, 0, 0.0f, 0.3f, 0.65f, accent);
        Ball(0, 2.3f, 0, 0.09f, RAYWHITE);
        break;
    case HAT_STRAW:
        Cyl(0, 1.72f, 0, 0.56f, 0.56f, 0.04f, RGB(230, 200, 110));
        Cyl(0, 1.74f, 0, 0.24f, 0.28f, 0.2f, RGB(230, 200, 110));
        Cyl(0, 1.76f, 0, 0.285f, 0.285f, 0.05f, accent);
        break;
    case HAT_TOP:
        Cyl(0, 1.72f, 0, 0.44f, 0.44f, 0.04f, accent);
        Cyl(0, 1.74f, 0, 0.27f, 0.25f, 0.5f, accent);
        break;
    }
}

static void DrawPerson(Color body, Color accent, Hat hat, bool dress, float scale, float walk, bool holding) {
    rlPushMatrix();
    rlScalef(scale, scale, scale);
    float swing = sinf(walk) * 0.22f;
    if (dress) {
        Cyl(0, 0.05f, 0, 0.2f, 0.56f, 1.2f, body);
        Box(-0.15f, 0.05f, 0.08f + swing * 0.5f, 0.16f, 0.1f, 0.28f, DARKC);
        Box(0.15f, 0.05f, 0.08f - swing * 0.5f, 0.16f, 0.1f, 0.28f, DARKC);
    } else {
        Color legs = { (unsigned char)(accent.r * 0.7f), (unsigned char)(accent.g * 0.7f), (unsigned char)(accent.b * 0.7f), 255 };
        Rod(-0.15f, 0.65f, 0, -0.15f, 0.05f, swing, 0.11f, 0.1f, legs);
        Rod(0.15f, 0.65f, 0, 0.15f, 0.05f, -swing, 0.11f, 0.1f, legs);
        Box(-0.15f, 0.05f, 0.06f + swing, 0.18f, 0.1f, 0.3f, DARKC);
        Box(0.15f, 0.05f, 0.06f - swing, 0.18f, 0.1f, 0.3f, DARKC);
        Box(0, 0.93f, 0, 0.58f, 0.62f, 0.34f, body);
    }
    /* arms */
    if (holding) {
        Rod(-0.34f, 1.18f, 0, -0.26f, 0.95f, 0.42f, 0.085f, 0.075f, body);
        Rod(0.34f, 1.18f, 0, 0.26f, 0.95f, 0.42f, 0.085f, 0.075f, body);
        Ball(-0.26f, 0.95f, 0.45f, 0.09f, SKIN);
        Ball(0.26f, 0.95f, 0.45f, 0.09f, SKIN);
    } else {
        Rod(-0.34f, 1.18f, 0, -0.46f, 0.72f, -swing, 0.085f, 0.075f, body);
        Rod(0.34f, 1.18f, 0, 0.46f, 0.72f, swing, 0.085f, 0.075f, body);
        Ball(-0.46f, 0.7f, -swing, 0.09f, SKIN);
        Ball(0.46f, 0.7f, swing, 0.09f, SKIN);
    }
    /* head */
    Ball(0, 1.5f, 0, 0.3f, SKIN);
    Ball(-0.11f, 1.54f, 0.27f, 0.04f, DARKC);
    Ball(0.11f, 1.54f, 0.27f, 0.04f, DARKC);
    Box(0, 1.41f, 0.285f, 0.12f, 0.025f, 0.03f, RGB(180, 80, 80));
    DrawHat(hat, accent);
    rlPopMatrix();
}

static void DrawEgg(const Npc *n, float t) {
    float wob = sinf(t * 1.5f) * 3.0f;
    rlPushMatrix();
    rlScalef(n->scale, n->scale, n->scale);
    rlRotatef(wob, 0, 0, 1);
    Ell(0, 0.78f, 0, 0.6f, 0.8f, 0.6f, n->body);
    Ball(-0.18f, 1.05f, 0.5f, 0.06f, DARKC);
    Ball(0.18f, 1.05f, 0.5f, 0.06f, DARKC);
    Box(0, 0.82f, 0.59f, 0.24f, 0.04f, 0.04f, RGB(170, 70, 70));
    Cyl(0, 0.38f, 0, 0.53f, 0.44f, 0.2f, RGB(60, 90, 170));          /* trousers band */
    Box(-0.1f, 0.66f, 0.6f, 0.14f, 0.1f, 0.06f, n->accent);             /* bow tie */
    Box(0.1f, 0.66f, 0.6f, 0.14f, 0.1f, 0.06f, n->accent);
    Rod(-0.22f, 0.2f, 0.3f, -0.22f, -0.35f, 0.6f, 0.08f, 0.07f, RGB(60, 90, 170));
    Rod(0.22f, 0.2f, 0.3f, 0.22f, -0.35f, 0.6f, 0.08f, 0.07f, RGB(60, 90, 170));
    Box(-0.22f, -0.38f, 0.68f, 0.16f, 0.1f, 0.26f, DARKC);
    Box(0.22f, -0.38f, 0.68f, 0.16f, 0.1f, 0.26f, DARKC);
    Rod(-0.55f, 0.85f, 0, -0.75f, 0.45f, 0.15f, 0.07f, 0.06f, n->body);
    Rod(0.55f, 0.85f, 0, 0.75f, 0.45f, 0.15f, 0.07f, 0.06f, n->body);
    rlPopMatrix();
}

static void DrawCat(const Npc *n, float t) {
    Color c = n->body, belly = n->accent;
    Ell(0, 0.48f, 0, 0.34f, 0.46f, 0.38f, c);
    Ell(0, 0.42f, 0.2f, 0.22f, 0.32f, 0.22f, belly);
    Ball(0, 1.08f, 0.1f, 0.3f, c);
    Cyl(-0.17f, 1.28f, 0.1f, 0.0f, 0.11f, 0.24f, c);
    Cyl(0.17f, 1.28f, 0.1f, 0.0f, 0.11f, 0.24f, c);
    Ball(-0.11f, 1.13f, 0.36f, 0.05f, RGB(60, 150, 70));
    Ball(0.11f, 1.13f, 0.36f, 0.05f, RGB(60, 150, 70));
    Ball(0, 1.03f, 0.39f, 0.04f, RGB(235, 130, 150));
    Rod(-0.16f, 0.3f, 0.3f, -0.16f, 0.0f, 0.36f, 0.08f, 0.09f, belly);
    Rod(0.16f, 0.3f, 0.3f, 0.16f, 0.0f, 0.36f, 0.08f, 0.09f, belly);
    float sway = sinf(t * 2.0f) * 0.25f;
    Rod(0, 0.15f, -0.32f, sway * 0.5f, 0.55f, -0.62f, 0.07f, 0.06f, c);
    Rod(sway * 0.5f, 0.55f, -0.62f, sway, 0.95f, -0.52f, 0.06f, 0.05f, c);
}

static float FaceAngle(float x, float z) {
    return atan2f(G.player.x - x, G.player.z - z) * RAD2DEG;
}

void DrawActors(float t) {
    /* characters */
    for (int i = 0; i < NUM_QUESTS; i++) {
        const Npc *n = &G.npcs[i];
        float y = GroundHeight(n->x, n->z) + n->yOff;
        float bob = n->done ? fabsf(sinf(t * 4.0f + i)) * 0.12f : 0.0f;
        rlPushMatrix();
        rlTranslatef(n->x, y + bob, n->z);
        if (n->kind == KIND_EGG) {
            DrawEgg(n, t);                                   /* sits facing south */
        } else {
            rlRotatef(FaceAngle(n->x, n->z), 0, 1, 0);
            if (n->kind == KIND_CAT) DrawCat(n, t);
            else if (n->kind == KIND_PAIR) {
                rlPushMatrix(); rlTranslatef(-0.6f, 0, 0);
                DrawPerson(n->body, RGB(90, 60, 40), HAT_CAP, false, n->scale, 0, false);
                rlPopMatrix();
                rlPushMatrix(); rlTranslatef(0.6f, 0, 0);
                DrawPerson(n->accent, RGB(230, 190, 90), HAT_NONE, true, n->scale, 0, false);
                rlPopMatrix();
            } else {
                DrawPerson(n->body, n->accent, n->hat, n->dress, n->scale, 0, false);
            }
        }
        if (n->done) {                                       /* returned item rests beside them */
            rlPushMatrix();
            rlTranslatef(n->kind == KIND_EGG ? 1.4f : 1.2f, n->kind == KIND_EGG ? 0.0f : -bob, 0.3f);
            DrawItemModel(i);
            rlPopMatrix();
        }
        rlPopMatrix();
    }

    /* lost items on the ground: slow spin and bob over a marker ring */
    for (int i = 0; i < NUM_QUESTS; i++) {
        if (G.items[i].state != ITEM_GROUND) continue;
        float gy = GroundHeight(G.items[i].x, G.items[i].z);
        Cyl(G.items[i].x, gy + 0.02f, G.items[i].z, 0.75f, 0.75f, 0.03f, RGB(255, 235, 130));
        rlPushMatrix();
        rlTranslatef(G.items[i].x, gy + 0.35f + sinf(t * 2.2f + i) * 0.12f, G.items[i].z);
        rlRotatef(t * 50.0f + i * 40.0f, 0, 1, 0);
        rlScalef(1.25f, 1.25f, 1.25f);
        DrawItemModel(i);
        rlPopMatrix();
    }

    /* the player: an original kid in a red cap */
    const Player *p = &G.player;
    rlPushMatrix();
    rlTranslatef(p->x, GroundHeight(p->x, p->z), p->z);
    rlRotatef(p->facing * RAD2DEG, 0, 1, 0);
    DrawPerson(RGB(250, 250, 250), RGB(200, 45, 45), HAT_CAP, false, 0.95f, p->moving ? p->walkPhase : 0, p->held >= 0);
    Box(0, 0.86f, -0.2f, 0.4f, 0.45f, 0.16f, RGB(60, 120, 90));       /* backpack */
    if (p->held >= 0) {
        rlPushMatrix();
        rlTranslatef(0, 0.9f, 0.62f);
        rlScalef(0.8f, 0.8f, 0.8f);
        DrawItemModel(p->held);
        rlPopMatrix();
    }
    rlPopMatrix();
}

/* ---------- scenery ---------- */

static void Cottage(float x, float z, float rot, float w, float d, float h, Color wall, Color roof, float tilt) {
    rlPushMatrix();
    rlTranslatef(x, 0, z);
    rlRotatef(rot, 0, 1, 0);
    rlRotatef(tilt, 0, 0, 1);
    Box(0, h / 2, 0, w, h, d, wall);
    Roof(w + 0.8f, d + 0.8f, h, h * 0.75f, roof);
    Box(0, 1.1f, d / 2 + 0.05f, 1.3f, 2.2f, 0.12f, WOOD2);
    Ball(0.4f, 1.1f, d / 2 + 0.14f, 0.08f, GOLDC);
    Box(-w * 0.3f, h * 0.58f, d / 2 + 0.05f, 1.1f, 1.1f, 0.1f, RGB(255, 235, 150));
    Box(w * 0.3f, h * 0.58f, d / 2 + 0.05f, 1.1f, 1.1f, 0.1f, RGB(255, 235, 150));
    Box(w / 2 + 0.05f, h * 0.58f, 0, 0.1f, 1.1f, 1.1f, RGB(255, 235, 150));
    Box(w * 0.28f, h + h * 0.6f, -d * 0.2f, 0.8f, h * 0.7f, 0.8f, STONE2);
    rlPopMatrix();
}

static void DrawTree(const Tree *tr) {
    float s = tr->size;
    rlPushMatrix();
    rlTranslatef(tr->x, GroundHeight(tr->x, tr->z), tr->z);
    rlScalef(s, s, s);
    Cyl(0, 0, 0, 0.28f, 0.4f, 2.2f, WOOD);
    if (tr->type == 0) {
        Ell(0, 3.4f, 0, 1.9f, 1.7f, 1.9f, LEAF);
        Ell(0.8f, 2.8f, 0.5f, 1.2f, 1.0f, 1.2f, LEAF2);
    } else if (tr->type == 1) {
        Cyl(0, 1.6f, 0, 0.0f, 1.8f, 2.4f, LEAF2);
        Cyl(0, 2.9f, 0, 0.0f, 1.4f, 2.0f, RGB(55, 125, 70));
        Cyl(0, 4.0f, 0, 0.0f, 1.0f, 1.7f, LEAF2);
    } else {
        Ell(-0.6f, 3.0f, 0, 1.3f, 1.2f, 1.3f, RGB(85, 155, 70));
        Ell(0.7f, 3.3f, 0.2f, 1.4f, 1.3f, 1.4f, LEAF);
        Ell(0, 4.1f, -0.3f, 1.1f, 1.0f, 1.1f, RGB(85, 155, 70));
    }
    rlPopMatrix();
}

static void DrawHill(void) {
    const int NR = 12, NS = 32;
    for (int i = 0; i < NR; i++) {
        float d0 = HILL_R * i / NR, d1 = HILL_R * (i + 1) / NR;
        float h0 = HILL_H * 0.5f * (1 + cosf(PI * d0 / HILL_R)) + 0.01f;
        float h1 = HILL_H * 0.5f * (1 + cosf(PI * d1 / HILL_R)) + 0.01f;
        for (int s = 0; s < NS; s++) {
            float a0 = 2 * PI * s / NS, a1 = 2 * PI * (s + 1) / NS;
            Vector3 p00 = { HILL_X + cosf(a0) * d0, h0, HILL_Z + sinf(a0) * d0 };
            Vector3 p01 = { HILL_X + cosf(a1) * d0, h0, HILL_Z + sinf(a1) * d0 };
            Vector3 p10 = { HILL_X + cosf(a0) * d1, h1, HILL_Z + sinf(a0) * d1 };
            Vector3 p11 = { HILL_X + cosf(a1) * d1, h1, HILL_Z + sinf(a1) * d1 };
            Quad(p00, p01, p11, p10, RGB(112, 178, 88));
        }
    }
}

static void DrawPath(const float *s) {
    float dx = s[2] - s[0], dz = s[3] - s[1];
    float len = sqrtf(dx * dx + dz * dz);
    rlPushMatrix();
    rlTranslatef((s[0] + s[2]) / 2, 0.03f, (s[1] + s[3]) / 2);
    rlRotatef(-atan2f(dz, dx) * RAD2DEG, 0, 1, 0);
    DrawCube((Vector3){ 0, 0, 0 }, len + 2.2f, 0.04f, 2.4f, RGB(216, 192, 142));
    rlPopMatrix();
}

static void DrawCastle(void) {
    rlPushMatrix();
    rlTranslatef(0, 0, -56);
    Box(0, 4, 0, 16, 8, 10, STONE);
    for (int i = -4; i <= 4; i++) {
        if (i % 2) continue;
        Box(i * 1.8f, 8.5f, 4.6f, 1.2f, 1.0f, 0.8f, STONE2);
        Box(i * 1.8f, 8.5f, -4.6f, 1.2f, 1.0f, 0.8f, STONE2);
    }
    for (int i = 0; i < 4; i++) {
        float tx = (i & 1) ? 8 : -8, tz = (i & 2) ? 5 : -5;
        Cyl(tx, 0, tz, 2.2f, 2.4f, 11, STONE2);
        Cyl(tx, 11, tz, 0.0f, 2.9f, 3.5f, RGB(190, 50, 60));
        Box(tx, 15.2f, tz, 0.08f, 1.6f, 0.08f, DARKC);
        Box(tx + 0.45f, 15.6f, tz, 0.9f, 0.5f, 0.05f, GOLDC);
    }
    Box(0, 1.9f, 5.05f, 3.2f, 3.8f, 0.2f, WOOD2);
    Cyl(0, 3.2f, 5.0f, 1.6f, 1.6f, 0.01f, WOOD2);
    Box(-4.5f, 5.2f, 5.05f, 1.0f, 1.6f, 0.1f, RGB(255, 235, 150));
    Box(4.5f, 5.2f, 5.05f, 1.0f, 1.6f, 0.1f, RGB(255, 235, 150));
    Box(-2.6f, 3.6f, 5.1f, 1.2f, 3.2f, 0.08f, RGB(120, 40, 140));       /* banners */
    Box(2.6f, 3.6f, 5.1f, 1.2f, 3.2f, 0.08f, RGB(205, 35, 60));
    rlPopMatrix();
}

static void DrawShoeHouse(void) {
    Color leather = RGB(150, 95, 55), dark = RGB(105, 65, 40);
    rlPushMatrix();
    rlTranslatef(46, 0, 36);
    Box(1.6f, 0.2f, 0, 10.4f, 0.4f, 4.6f, DARKC);
    Ell(2.8f, 1.7f, 0, 4.2f, 1.6f, 2.2f, leather);
    Cyl(-1.5f, 0.3f, 0, 2.3f, 2.5f, 6.4f, leather);
    Cyl(-1.5f, 6.7f, 0, 2.7f, 2.5f, 0.6f, dark);
    Cyl(-1.5f, 7.3f, 0, 0.0f, 3.2f, 2.4f, RGB(200, 60, 55));
    Box(-0.2f, 9.0f, 0.4f, 0.6f, 1.4f, 0.6f, STONE2);
    /* door and windows face the old woman (south-west) */
    rlPushMatrix();
    rlTranslatef(-1.5f, 0, 0);
    rlRotatef(-35, 0, 1, 0);
    Box(0, 1.4f, 2.42f, 1.3f, 2.2f, 0.2f, WOOD2);
    Ball(0.38f, 1.4f, 2.56f, 0.08f, GOLDC);
    Box(0, 4.7f, 2.3f, 1.1f, 1.1f, 0.2f, RGB(255, 235, 150));
    rlPopMatrix();
    Box(3.2f, 2.0f, 2.02f, 0.9f, 0.9f, 0.2f, RGB(255, 235, 150));
    Box(3.2f, 2.0f, -2.02f, 0.9f, 0.9f, 0.2f, RGB(255, 235, 150));
    for (int i = 0; i < 3; i++) Box(1.5f + i * 0.9f, 3.25f - i * 0.2f, 0, 0.14f, 0.14f, 1.8f, RAYWHITE);
    rlPopMatrix();
}

static void DrawFence(float cx, float cz, float w, float d, bool gapEast) {
    for (float x = -w / 2; x <= w / 2 + 0.01f; x += 2.0f) {
        Box(cx + x, 0.6f, cz - d / 2, 0.18f, 1.2f, 0.18f, WOOD);
        Box(cx + x, 0.6f, cz + d / 2, 0.18f, 1.2f, 0.18f, WOOD);
    }
    for (int k = 0; k < 2; k++) {
        float y = 0.45f + k * 0.45f;
        Box(cx, y, cz - d / 2, w, 0.1f, 0.08f, RGB(160, 120, 80));
        Box(cx, y, cz + d / 2, w, 0.1f, 0.08f, RGB(160, 120, 80));
        Box(cx - w / 2, y, cz, 0.08f, 0.1f, d, RGB(160, 120, 80));
        if (gapEast) {
            Box(cx + w / 2, y, cz - d / 2 + 1.25f, 0.08f, 0.1f, 2.5f, RGB(160, 120, 80));
            Box(cx + w / 2, y, cz + d / 2 - 1.25f, 0.08f, 0.1f, 2.5f, RGB(160, 120, 80));
        } else {
            Box(cx + w / 2, y, cz, 0.08f, 0.1f, d, RGB(160, 120, 80));
        }
    }
    Box(cx + w / 2, 0.6f, cz - d / 2 + 2.5f, 0.18f, 1.2f, 0.18f, WOOD);
    Box(cx + w / 2, 0.6f, cz + d / 2 - 2.5f, 0.18f, 1.2f, 0.18f, WOOD);
    Box(cx - w / 2, 0.6f, cz, 0.18f, 1.2f, 0.18f, WOOD);
}

void DrawWorld(float t) {
    /* ground, paths, border hedge */
    DrawPlane((Vector3){ 0, 0, 0 }, (Vector2){ 500, 500 }, RGB(108, 172, 86));
    for (int i = 0; i < NUM_PATHS; i++) DrawPath(PATHS[i]);
    Cyl(0, 0.0f, 0, 6.0f, 6.0f, 0.06f, RGB(205, 198, 185));           /* square */
    float e = WORLD_HALF + 1.5f;
    Box(0, 1.3f, -e, 2 * e + 2, 2.6f, 2, LEAF2);
    Box(0, 1.3f, e, 2 * e + 2, 2.6f, 2, LEAF2);
    Box(-e, 1.3f, 0, 2, 2.6f, 2 * e + 2, LEAF2);
    Box(e, 1.3f, 0, 2, 2.6f, 2 * e + 2, LEAF2);

    /* scattered wild flowers (deterministic) */
    unsigned h = 12345u;
    for (int i = 0; i < 260; i++) {
        h = h * 1664525u + 1013904223u; float fx = (float)((h >> 8) % 13000) / 100.0f - 65.0f;
        h = h * 1664525u + 1013904223u; float fz = (float)((h >> 8) % 13000) / 100.0f - 65.0f;
        Color fc = (i % 3 == 0) ? RGB(250, 240, 120) : (i % 3 == 1) ? RGB(245, 245, 250) : RGB(240, 140, 180);
        float gy = GroundHeight(fx, fz);
        Box(fx, gy + 0.12f, fz, 0.04f, 0.24f, 0.04f, LEAF2);
        Box(fx, gy + 0.27f, fz, 0.16f, 0.1f, 0.16f, fc);
    }

    /* fountain in the square */
    Cyl(0, 0, 0, 2.4f, 2.5f, 0.7f, STONE);
    Cyl(0, 0.62f, 0, 2.1f, 2.1f, 0.1f, RGB(90, 160, 225));
    Cyl(0, 0, 0, 0.3f, 0.4f, 2.0f, STONE2);
    Cyl(0, 2.0f, 0, 0.9f, 0.3f, 0.3f, STONE);
    Ball(0, 2.45f + sinf(t * 3) * 0.08f, 0, 0.25f, RGB(140, 200, 245));

    DrawCastle();

    /* Humpty's wall */
    Box(32, 1.5f, -40, 16.8f, 3.0f, 1.6f, STONE);
    for (int i = 0; i < 9; i++)
        if (i != 4) Box(24.4f + i * 1.9f, 3.25f, -40.55f, 1.0f, 0.5f, 0.5f, STONE2);
    for (int r = 0; r < 3; r++)
        for (int i = 0; i < 6; i++)
            Box(25.2f + i * 2.8f + (r & 1) * 1.4f - 0.7f, 0.5f + r, -39.19f, 1.2f, 0.06f, 0.04f, STONE2);

    /* pond */
    Cyl(54, 0.0f, -50, 7.4f, 7.4f, 0.04f, RGB(190, 175, 130));
    Cyl(54, 0.0f, -50, 7.0f, 7.0f, 0.07f, RGB(80, 150, 215));
    Ell(51, 0.08f, -52, 0.9f, 0.03f, 0.7f, LEAF);
    Ell(57, 0.08f, -48, 0.7f, 0.03f, 0.8f, LEAF);
    for (int i = 0; i < 7; i++) {
        float a = 2.2f + i * 0.35f;
        float rx = 54 + cosf(a) * 7.2f, rz = -50 + sinf(a) * 7.2f;
        Box(rx, 0.7f, rz, 0.06f, 1.4f, 0.06f, LEAF2);
        Cyl(rx, 1.2f, rz, 0.09f, 0.09f, 0.4f, WOOD2);
    }

    /* hill and well */
    DrawHill();
    rlPushMatrix();
    rlTranslatef(HILL_X, HILL_H, HILL_Z);
    Cyl(0, -0.2f, 0, 1.3f, 1.4f, 1.2f, STONE);
    Cyl(0, 0.95f, 0, 1.05f, 1.05f, 0.08f, RGB(40, 60, 90));
    Box(-1.2f, 1.6f, 0, 0.2f, 3.0f, 0.2f, WOOD);
    Box(1.2f, 1.6f, 0, 0.2f, 3.0f, 0.2f, WOOD);
    Rod(-1.2f, 2.4f, 0, 1.2f, 2.4f, 0, 0.1f, 0.1f, WOOD2);
    Roof(3.4f, 2.4f, 3.0f, 1.0f, RGB(170, 70, 55));
    rlPopMatrix();

    DrawShoeHouse();

    /* pumpkin house */
    for (int i = 0; i < 6; i++) {
        float a = i * PI / 6;
        rlPushMatrix();
        rlTranslatef(14, 0, 50);
        rlRotatef(a * RAD2DEG, 0, 1, 0);
        Ell(0, 3.2f, 0, 5.0f, 3.9f, 2.2f, (i & 1) ? RGB(240, 135, 35) : RGB(228, 118, 28));
        rlPopMatrix();
    }
    Rod(14, 6.9f, 50, 14.5f, 8.3f, 50, 0.45f, 0.3f, LEAF2);
    Box(14, 1.2f, 45.05f, 1.5f, 2.4f, 0.3f, WOOD2);
    Box(11.3f, 3.4f, 45.75f, 1.1f, 1.1f, 0.3f, RGB(255, 235, 150));
    Box(16.7f, 3.4f, 45.75f, 1.1f, 1.1f, 0.3f, RGB(255, 235, 150));
    for (int i = 0; i < 4; i++) Ell(20.5f + (i & 1) * 1.6f, 0.3f, 46 + (i >> 1) * 1.8f, 0.5f, 0.4f, 0.5f, RGB(240, 135, 35));

    /* Mary's garden */
    Box(-16, 0.06f, 48, 10, 0.12f, 6, RGB(120, 85, 55));
    for (int r = 0; r < 4; r++)
        for (int i = 0; i < 9; i++) {
            float fx = -20 + i * 1.0f, fz = 46 + r * 1.35f;
            Color fc = (r == 0) ? RGB(240, 80, 90) : (r == 1) ? RGB(250, 220, 80) : (r == 2) ? RGB(170, 120, 230) : RGB(250, 250, 250);
            Box(fx, 0.4f, fz, 0.06f, 0.6f, 0.06f, LEAF2);
            Ball(fx, 0.78f + sinf(t * 1.5f + i + r) * 0.03f, fz, 0.2f, fc);
        }
    for (float x = -21; x <= -11; x += 1.0f) {
        Box(x, 0.3f, 44.8f, 0.3f, 0.6f, 0.1f, RAYWHITE);
        Box(x, 0.3f, 51.2f, 0.3f, 0.6f, 0.1f, RAYWHITE);
    }

    /* Bo Peep's empty pen */
    DrawFence(-50, 38, 10, 8, true);
    Box(-52, 0.25f, 40, 1.6f, 0.5f, 0.8f, WOOD);                       /* trough */
    Ell(-48, 0.25f, 36, 0.9f, 0.3f, 0.7f, RGB(228, 196, 90));

    /* haystack */
    Ell(-54, 0, 4, 3.3f, 3.8f, 3.3f, RGB(228, 196, 90));
    Cyl(-54, 3.2f, 4, 0.0f, 1.6f, 1.2f, RGB(210, 175, 70));
    Rod(-51.2f, 0, 6.2f, -51.8f, 2.6f, 5.2f, 0.06f, 0.06f, WOOD);      /* pitchfork */

    /* cottages */
    Cottage(-46, -26, 45, 8, 6, 3.4f, RGB(235, 225, 200), RGB(150, 80, 60), 0);       /* Hubbard */
    Cottage(-28, -48, 45, 7, 6, 3.2f, RGB(225, 205, 170), RGB(90, 110, 150), 0);      /* Horner */
    Cottage(22, 20, 225, 6.5f, 5.5f, 4.2f, RGB(190, 200, 160), RGB(110, 80, 130), 11); /* crooked */
    Cottage(-14, 24, 135, 7, 6, 3.2f, RGB(240, 220, 190), RGB(180, 70, 60), 0);       /* Nimble */
    Cottage(-34, 12, 120, 8.5f, 7, 4.6f, RGB(185, 60, 50), RGB(90, 80, 80), 0);       /* barn */
    Cottage(10, 26, 225, 7.5f, 6, 3.8f, RGB(235, 215, 160), RGB(120, 90, 60), 0);     /* inn */
    Box(4.2f, 1.5f, 24.0f, 0.15f, 3.0f, 0.15f, WOOD2);                 /* inn sign */
    Box(4.2f, 2.6f, 23.3f, 0.1f, 0.9f, 1.3f, CRUST);

    /* Miss Muffet's tuffet and the spider tree */
    Ell(-22, 0.3f, -20, 0.85f, 0.5f, 0.85f, RGB(150, 100, 190));
    Tree spiderTree = { -24.5f, -22, 1.3f, 0 };
    DrawTree(&spiderTree);
    float sy = 2.0f + sinf(t * 1.3f) * 0.5f;
    Box(-22.9f, (sy + 3.4f) / 2, -20.9f, 0.02f, 3.4f - sy, 0.02f, RAYWHITE);
    Ball(-22.9f, sy, -20.9f, 0.2f, DARKC);
    for (int i = 0; i < 4; i++) {
        float a = i * 0.7f - 1.0f;
        Rod(-22.9f, sy, -20.9f, -22.9f + cosf(a) * 0.4f, sy - 0.15f, -20.9f + sinf(a) * 0.4f, 0.02f, 0.02f, DARKC);
        Rod(-22.9f, sy, -20.9f, -22.9f - cosf(a) * 0.4f, sy - 0.15f, -20.9f - sinf(a) * 0.4f, 0.02f, 0.02f, DARKC);
    }

    /* clock tower */
    Box(6, 5, -24, 4, 10, 4, RGB(235, 225, 200));
    Box(6, 10.2f, -24, 4.6f, 0.4f, 4.6f, STONE2);
    DrawCylinder((Vector3){ 6, 10.4f, -24 }, 0.0f, 3.4f, 3.6f, 4, RGB(70, 90, 140));
    Box(6, 1.2f, -21.95f, 1.3f, 2.4f, 0.12f, WOOD2);
    for (int s = 0; s < 2; s++) {
        rlPushMatrix();
        rlTranslatef(6, 7.6f, -24);
        rlRotatef(s ? -90.0f : 0.0f, 0, 1, 0);
        Box(0, 0, 2.03f, 2.4f, 2.4f, 0.08f, RAYWHITE);
        rlTranslatef(0, 0, 2.1f);
        rlPushMatrix(); rlRotatef(-t * 6.0f, 0, 0, 1); Box(0, 0.45f, 0, 0.1f, 0.9f, 0.04f, DARKC); rlPopMatrix();
        rlPushMatrix(); rlRotatef(-t * 0.5f - 60, 0, 0, 1); Box(0, 0.3f, 0, 0.14f, 0.6f, 0.04f, DARKC); rlPopMatrix();
        rlPopMatrix();
    }

    for (int i = 0; i < G.ntrees; i++) DrawTree(&G.trees[i]);

    /* clouds */
    for (int i = 0; i < 9; i++) {
        float cx = fmodf(i * 37.0f + t * 1.2f + 100.0f, 200.0f) - 100.0f;
        float cz = (float)((i * 53) % 180) - 90.0f;
        Ell(cx, 38 + (i % 3) * 3, cz, 7, 2.2f, 4, RAYWHITE);
        Ell(cx + 4, 39 + (i % 3) * 3, cz + 1, 5, 2.0f, 3.5f, RAYWHITE);
    }
}
