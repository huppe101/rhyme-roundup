#include "game.h"
#include "rlgl.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static RenderTexture2D icons[NUM_QUESTS];
static float camYaw = 0.0f, camElev = 0.36f, camDist = 18.0f;
static bool showMap = false, showList = false, confirmRestart = false;

/* Two control schemes, toggled with M. Simple: arrow keys or WASD only, the camera stays behind
   the player and walking up to something uses it. Advanced: mouse look, and you click to act. */
#define SIMPLE_ELEV 0.40f
#define SIMPLE_DIST 19.0f
static bool simpleMode = true;
static Target autoLast = { TARGET_NONE, -1 };   /* what simple mode last acted on, so it acts once per approach */

/* Render every item once into a small texture: these are the "pictures" characters show. */
static void BuildIcons(void) {
    Camera3D cam = { { 1.7f, 1.5f, 2.2f }, { 0, 0.5f, 0 }, { 0, 1, 0 }, 30.0f, CAMERA_PERSPECTIVE };
    for (int i = 0; i < NUM_QUESTS; i++) {
        icons[i] = LoadRenderTexture(192, 192);
        SetTextureFilter(icons[i].texture, TEXTURE_FILTER_BILINEAR);
        BeginTextureMode(icons[i]);
        ClearBackground(BLANK);
        BeginMode3D(cam);
        RenderLit(cam.position, false);
        RenderBeginLit();
        rlDisableBackfaceCulling();
        DrawItemModel(i);
        RenderEndLit();
        EndMode3D();
        rlEnableBackfaceCulling();
        EndTextureMode();
    }
}

static void DrawIcon(int item, float x, float y, float size) {
    Texture2D tx = icons[item].texture;
    DrawTexturePro(tx, (Rectangle){ 0, 0, (float)tx.width, -(float)tx.height },
                   (Rectangle){ x, y, size, size }, (Vector2){ 0, 0 }, 0, WHITE);
}

static void DrawTick(float x, float y, float s, Color c) {
    DrawLineEx((Vector2){ x, y + s * 0.5f }, (Vector2){ x + s * 0.35f, y + s * 0.85f }, s * 0.16f, c);
    DrawLineEx((Vector2){ x + s * 0.35f, y + s * 0.85f }, (Vector2){ x + s, y + s * 0.1f }, s * 0.16f, c);
}

static void DrawBubble(const Npc *n, int index, Camera3D cam) {
    Vector3 head = { n->x, GroundHeight(n->x, n->z) + n->yOff + 2.3f * n->scale * ACTOR_SCALE, n->z };
    Vector3 toHead = { head.x - cam.position.x, head.y - cam.position.y, head.z - cam.position.z };
    Vector3 fwd = { cam.target.x - cam.position.x, cam.target.y - cam.position.y, cam.target.z - cam.position.z };
    if (toHead.x * fwd.x + toHead.y * fwd.y + toHead.z * fwd.z <= 0) return;      /* behind the camera */
    Vector2 s = GetWorldToScreen(head, cam);
    const float W = 132;
    float x = s.x - W / 2, y = s.y - W - 18;
    if (x < 8) x = 8;
    if (x > GetScreenWidth() - W - 8) x = GetScreenWidth() - W - 8;
    if (y < 8) y = 8;
    float pop = n->bubbleTimer > 3.8f ? (4.0f - n->bubbleTimer) / 0.2f : 1.0f;
    unsigned char a = (unsigned char)(255 * (n->bubbleTimer < 0.4f ? n->bubbleTimer / 0.4f : pop));
    Color border = n->bubble == BUBBLE_THANKS ? (Color){ 60, 170, 80, a }
                 : n->bubble == BUBBLE_NO     ? (Color){ 215, 60, 60, a }
                                              : (Color){ 70, 70, 90, a };
    Rectangle r = { x, y, W, W };
    DrawTriangle((Vector2){ s.x - 12, y + W - 2 }, (Vector2){ s.x, y + W + 16 }, (Vector2){ s.x + 12, y + W - 2 }, border);
    DrawRectangleRounded(r, 0.28f, 10, (Color){ 255, 255, 255, a });
    DrawRectangleRoundedLinesEx(r, 0.28f, 10, 4, border);
    DrawTexturePro(icons[index].texture, (Rectangle){ 0, 0, 192, -192 }, (Rectangle){ x + 10, y + 10, W - 20, W - 20 },
                   (Vector2){ 0, 0 }, 0, (Color){ 255, 255, 255, a });
    if (n->bubble == BUBBLE_THANKS) DrawTick(x + W - 44, y + W - 44, 34, (Color){ 40, 170, 70, a });
    if (n->bubble == BUBBLE_WANT || n->bubble == BUBBLE_NO)
        DrawText("?", (int)(x + W - 30), (int)(y + 8), 34, border);
}

/* The Tab map: the 7 x 5 screens with paths, river, estate wall, trees, characters and you. */
static void DrawMap(void) {
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    float k = fminf(sw * 0.86f / WORLD_W, sh * 0.78f / WORLD_D), w = WORLD_W * k, h = WORLD_D * k;
    float ox = (sw - w) / 2, oy = (sh - h) / 2 - 8;
#define MX(wx) (ox + w / 2 + (wx) * k)
#define MY(wz) (oy + h / 2 + (wz) * k)
    DrawRectangleRounded((Rectangle){ ox - 22, oy - 22, w + 30, h + 30 }, 0.04f, 6, (Color){ 244, 232, 200, 240 });
    DrawRectangle((int)ox, (int)oy, (int)w, (int)h, (Color){ 150, 200, 130, 255 });
    BeginScissorMode((int)ox, (int)oy, (int)w, (int)h);
    for (int c = 0; c < 7; c++)
        for (int r = 0; r < 5; r++)
            if (WorldNight((c + 0.5f) * CELL - WORLD_W / 2, (r + 0.5f) * CELL - WORLD_D / 2))
                DrawRectangle((int)(ox + c * CELL * k), (int)(oy + r * CELL * k), (int)(CELL * k) + 1, (int)(CELL * k) + 1, (Color){ 70, 110, 120, 255 });
    for (float x = -WORLD_W / 2; x < WORLD_W / 2; x += 6)
        DrawLineEx((Vector2){ MX(x), MY((float)WorldRiverZ(x)) }, (Vector2){ MX(x + 6), MY((float)WorldRiverZ(x + 6)) }, 16 * k, (Color){ 90, 155, 220, 255 });
    for (int i = 0; i < NUM_WPATHS; i++)
        for (int j = 0; j < WPATHS[i].n - 1; j++)
            DrawLineEx((Vector2){ MX((float)WPATHS[i].p[j].x), MY((float)WPATHS[i].p[j].z) },
                       (Vector2){ MX((float)WPATHS[i].p[j + 1].x), MY((float)WPATHS[i].p[j + 1].z) }, 2 * (float)WPATHS[i].w * k + 1, (Color){ 222, 200, 150, 255 });
    for (int i = 0; i < NUM_TREES; i++)
        DrawCircleV((Vector2){ MX(TREES[i].x), MY(TREES[i].z) }, 2.2f * TREES[i].size * k, (Color){ 70, 140, 75, 255 });
    DrawRectangleLinesEx((Rectangle){ MX(-88), MY(-147), 176 * k, 223 * k }, 2, (Color){ 130, 130, 145, 255 });      /* estate wall */
    EndScissorMode();
    for (int c = 0; c <= 7; c++) DrawLineEx((Vector2){ ox + c * CELL * k, oy }, (Vector2){ ox + c * CELL * k, oy + h }, 1, (Color){ 255, 255, 255, 110 });
    for (int r = 0; r <= 5; r++) DrawLineEx((Vector2){ ox, oy + r * CELL * k }, (Vector2){ ox + w, oy + r * CELL * k }, 1, (Color){ 255, 255, 255, 110 });
    for (int c = 0; c < 7; c++) DrawText(TextFormat("%c", 'A' + c), (int)(ox + (c + 0.5f) * CELL * k) - 4, (int)oy - 18, 16, (Color){ 90, 80, 60, 255 });
    for (int r = 0; r < 5; r++) DrawText(TextFormat("%d", r + 1), (int)ox - 16, (int)(oy + (r + 0.5f) * CELL * k) - 8, 16, (Color){ 90, 80, 60, 255 });
    for (int i = 0; i < NUM_QUESTS; i++) {
        const Npc *n = &G.npcs[i];
        Vector2 p = { MX(n->x), MY(n->z) };
        DrawCircleV(p, 6, n->done ? (Color){ 50, 160, 70, 255 } : (Color){ 220, 80, 60, 255 });
        DrawCircleLinesV(p, 6, DARKGRAY);
        int tw = MeasureText(n->name, 10);
        DrawText(n->name, (int)(p.x - tw / 2), (int)p.y + ((i & 1) ? -18 : 8), 10, (Color){ 40, 40, 50, 255 });
    }
    /* player arrow points where the camera looks */
    Vector2 pp = { MX(G.player.x), MY(G.player.z) };
    float yaw = simpleMode ? PI - G.player.facing : camYaw;
    Vector2 f = { sinf(yaw), -cosf(yaw) };
    DrawCircleV(pp, 9, (Color){ 255, 255, 255, 200 });
    DrawCircleLinesV(pp, 9, (Color){ 30, 60, 200, 255 });
    /* vertex order matters: raylib culls clockwise 2D triangles */
    DrawTriangle((Vector2){ pp.x + f.x * 15, pp.y + f.y * 15 },
                 (Vector2){ pp.x - f.x * 6 + f.y * 5, pp.y - f.y * 6 - f.x * 5 },
                 (Vector2){ pp.x - f.x * 6 - f.y * 5, pp.y - f.y * 6 + f.x * 5 }, (Color){ 30, 60, 200, 255 });
#undef MX
#undef MY
    DrawText("MAP  -  red: still waiting   green: happy   blue: you", (int)ox, (int)(oy + h + 16), 16, RAYWHITE);
}

static void DrawChecklist(void) {
    int sw = GetScreenWidth();
    const float cell = 76;
    float w = cell * 6 + 20, x0 = (sw - w) / 2, y0 = 70;
    DrawRectangleRounded((Rectangle){ x0, y0, w, cell * 3 + 20 }, 0.08f, 6, (Color){ 255, 255, 255, 225 });
    for (int i = 0; i < NUM_QUESTS; i++) {
        float x = x0 + 10 + (i % 6) * cell, y = y0 + 10 + (i / 6) * cell;
        DrawIcon(i, x + 4, y + 4, cell - 8);
        if (G.items[i].state == ITEM_DELIVERED) DrawTick(x + cell - 30, y + cell - 30, 22, (Color){ 40, 170, 70, 255 });
    }
}

static void DrawHud(Camera3D cam) {
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    for (int i = 0; i < NUM_QUESTS; i++)
        if (G.npcs[i].bubble != BUBBLE_NONE) DrawBubble(&G.npcs[i], i, cam);

    /* score */
    DrawRectangleRounded((Rectangle){ 14, 14, 210, 44 }, 0.4f, 8, (Color){ 0, 0, 0, 110 });
    DrawText(TextFormat("Returned  %d / %d", G.score, NUM_QUESTS), 28, 25, 22, RAYWHITE);
    int secs = (int)G.time;
    DrawText(TextFormat("%d:%02d", secs / 60, secs % 60), 28, 64, 18, (Color){ 255, 255, 255, 200 });

    /* what the player carries */
    Rectangle slot = { sw - 136.0f, sh - 136.0f, 120, 120 };
    DrawRectangleRounded(slot, 0.2f, 8, (Color){ 255, 255, 255, 200 });
    DrawRectangleRoundedLinesEx(slot, 0.2f, 8, 3, (Color){ 70, 70, 90, 255 });
    if (G.player.held >= 0) {
        DrawIcon(G.player.held, slot.x + 8, slot.y + 4, 104);
        int tw = MeasureText(ITEM_NAMES[G.player.held], 16);
        DrawText(ITEM_NAMES[G.player.held], (int)(slot.x + 60 - tw / 2), (int)(slot.y + 100), 16, DARKGRAY);
    } else {
        DrawText("empty", (int)slot.x + 36, (int)slot.y + 52, 18, GRAY);
    }

    /* action prompt */
    Target t = GameFindTarget();
    const char *msg = NULL;
    if (t.type == TARGET_ITEM)
        msg = TextFormat(G.player.held >= 0 ? "Click: swap for the %s" : "Click: pick up the %s", ITEM_NAMES[t.index]);
    else if (t.type == TARGET_NPC && G.player.held >= 0 && !G.npcs[t.index].done)
        msg = TextFormat("Click: offer the %s to %s", ITEM_NAMES[G.player.held], G.npcs[t.index].name);
    else if (t.type == TARGET_NPC)
        msg = TextFormat("Click: talk to %s", G.npcs[t.index].name);
    if (msg && !G.won && !simpleMode) {       /* simple mode acts by itself, nothing to prompt */
        int tw = MeasureText(msg, 22);
        DrawRectangleRounded((Rectangle){ sw / 2.0f - tw / 2.0f - 16, sh - 70.0f, tw + 32.0f, 40 }, 0.5f, 8, (Color){ 0, 0, 0, 130 });
        DrawText(msg, sw / 2 - tw / 2, sh - 61, 22, RAYWHITE);
    }
    DrawText(simpleMode
                 ? "SIMPLE:  Arrows / WASD walk and turn   Walk up to things to use them   Shift run   Q drop   Tab map   I items   F fullscreen   R restart   M advanced"
                 : "ADVANCED:  Arrows / WASD move   Mouse look   Shift run   Left click act   Right click drop   Tab map   I items   F fullscreen   R restart   M simple",
             16, sh - 24, 14, (Color){ 255, 255, 255, 190 });

    if (showList) DrawChecklist();
    if (showMap) DrawMap();

    if (confirmRestart) {
        DrawRectangle(0, 0, sw, sh, (Color){ 20, 30, 60, 150 });
        Rectangle box = { sw / 2.0f - 290, sh / 2.0f - 90, 580, 180 };
        DrawRectangleRounded(box, 0.15f, 10, (Color){ 255, 255, 255, 240 });
        DrawRectangleRoundedLinesEx(box, 0.15f, 10, 4, (Color){ 70, 70, 90, 255 });
        const char *q = "Start a new game?";
        const char *d = TextFormat("You will lose your %d of %d returned.", G.score, NUM_QUESTS);
        const char *k = "Y / Enter: restart        N: keep playing";
        DrawText(q, sw / 2 - MeasureText(q, 34) / 2, (int)box.y + 26, 34, (Color){ 40, 40, 60, 255 });
        DrawText(d, sw / 2 - MeasureText(d, 20) / 2, (int)box.y + 78, 20, DARKGRAY);
        DrawText(k, sw / 2 - MeasureText(k, 20) / 2, (int)box.y + 126, 20, (Color){ 30, 60, 200, 255 });
    }
    if (G.won) {
        DrawRectangle(0, 0, sw, sh, (Color){ 20, 30, 60, 150 });
        const char *a = "Everything is back where it belongs!";
        const char *b = TextFormat("All %d returned in %d:%02d  -  press R to play again", NUM_QUESTS, secs / 60, secs % 60);
        DrawText(a, sw / 2 - MeasureText(a, 44) / 2, sh / 2 - 60, 44, (Color){ 255, 230, 120, 255 });
        DrawText(b, sw / 2 - MeasureText(b, 22) / 2, sh / 2 + 10, 22, RAYWHITE);
    }
}

static Camera3D MakeCamera(void) {
    Vector3 target = { G.player.x, GroundHeight(G.player.x, G.player.z) + 1.7f * ACTOR_SCALE, G.player.z };
    float yaw = simpleMode ? PI - G.player.facing : camYaw, elev = simpleMode ? SIMPLE_ELEV : camElev;
    float dist = simpleMode ? SIMPLE_DIST : camDist;
    Vector3 f = { sinf(yaw), 0, -cosf(yaw) };
    Vector3 pos = { target.x - f.x * dist * cosf(elev), target.y + dist * sinf(elev),
                    target.z - f.z * dist * cosf(elev) };
    float floorY = fmaxf(GroundHeight(pos.x, pos.z), (float)WATER_Y) + 1.2f;
    if (pos.y < floorY) pos.y = floorY;
    return (Camera3D){ pos, target, { 0, 1, 0 }, 55.0f, CAMERA_PERSPECTIVE };
}

static void Restart(void) {
    GameInit((unsigned)time(NULL) ^ (unsigned)(GetTime() * 1000));
    camYaw = 0;
    confirmRestart = false;
    autoLast = (Target){ TARGET_NONE, -1 };
}

static void HandleInput(float dt) {
    if (confirmRestart) {                  /* the game is paused while the question is up */
        G.player.moving = false;
        if (IsKeyPressed(KEY_Y) || IsKeyPressed(KEY_ENTER)) Restart();
        else if (IsKeyPressed(KEY_N) || IsKeyPressed(KEY_R) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) confirmRestart = false;
        return;
    }
    if (IsKeyPressed(KEY_M)) {
        simpleMode = !simpleMode;
        /* keep the view where it was: the simple camera sits behind the player's back */
        if (simpleMode) G.player.facing = PI - camYaw;
        else camYaw = PI - G.player.facing;
        autoLast = GameFindTarget();       /* don't act on whatever happens to be in reach at the switch */
    }
    if (!simpleMode) {
        Vector2 md = GetMouseDelta();
        camYaw += md.x * 0.0032f;
        camElev += md.y * 0.0032f;
        if (camElev < 0.05f) camElev = 0.05f;
        if (camElev > 1.35f) camElev = 1.35f;
        camDist -= GetMouseWheelMove() * 1.6f;
        if (camDist < 8) camDist = 8;
        if (camDist > 40) camDist = 40;
    }

    float mf = (float)((IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)) - (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)));
    float mr = (float)((IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) - (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)));
    float run = (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT)) ? 30.0f : 18.0f;
    if (simpleMode) {
        /* left / right turn the player (and the view with them), up / down walk forward / back */
        if (!G.won) G.player.facing -= mr * 2.4f * dt;
        G.player.moving = mf != 0 && !G.won;
        if (G.player.moving) {
            float speed = mf > 0 ? run : run * 0.6f;      /* backing up is slower */
            GameMovePlayer(sinf(G.player.facing) * mf * speed * dt, cosf(G.player.facing) * mf * speed * dt);
            G.player.walkPhase += dt * speed * 0.65f;
        }
    } else {
        float fx = sinf(camYaw), fz = -cosf(camYaw);      /* camera forward on the ground */
        float dx = fx * mf - fz * mr, dz = fz * mf + fx * mr;
        float len = sqrtf(dx * dx + dz * dz);
        G.player.moving = len > 0.01f && !G.won;
        if (G.player.moving) {
            dx /= len; dz /= len;
            GameMovePlayer(dx * run * dt, dz * run * dt);
            float want = atan2f(dx, dz), diff = want - G.player.facing;
            while (diff > PI) diff -= 2 * PI;
            while (diff < -PI) diff += 2 * PI;
            G.player.facing += diff * fminf(1.0f, dt * 12.0f);
            G.player.walkPhase += dt * run * 0.65f;
        }
    }
    if (simpleMode) {
        /* Act once when something comes into reach. Remembering the target as it is *after* the action
           stops a swapped-out item (left on the same spot) from being swapped straight back. */
        if (IsKeyPressed(KEY_Q)) { GameDrop(); autoLast = GameFindTarget(); }
        Target t = GameFindTarget();
        if (t.type != TARGET_NONE && (t.type != autoLast.type || t.index != autoLast.index)) {
            GameAction();
            t = GameFindTarget();
        }
        autoLast = t;
    } else {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_E) || IsKeyPressed(KEY_SPACE)) GameAction();
        if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) || IsKeyPressed(KEY_Q)) GameDrop();
    }
    if (IsKeyPressed(KEY_TAB)) showMap = !showMap;
    if (IsKeyPressed(KEY_I)) showList = !showList;
    if (IsKeyPressed(KEY_F) || IsKeyPressed(KEY_F11)) ToggleBorderlessWindowed();
    if (IsKeyPressed(KEY_R)) {
        if (G.won) Restart();          /* nothing to lose once the game is finished */
        else confirmRestart = true;
    }
}

static void RenderFrame(float dt) {
    Camera3D cam = MakeCamera();
    float t = (float)GetTime();
    BeginDrawing();
    ClearBackground(BLACK);
    rlSetClipPlanes(0.5, 4000.0);                    /* the mountains and clouds are far away */
    BeginMode3D(cam);
    rlDisableBackfaceCulling();
    RenderSky(cam, dt);
    RenderLit(cam.position, true);
    RenderWorld(t);
    RenderBeginLit();
    RenderProps(t);
    DrawActors(t);
    RenderEndLit();
    RenderTranslucent(t);
    EndMode3D();
    rlEnableBackfaceCulling();
    DrawHud(cam);
    EndDrawing();
}

/* ---------- app icon: ./rhyme --icon out.png renders a 1024x1024 PNG ---------- */

static void PlaceItem(int id, float x, float z, float scale, float rot) {
    rlPushMatrix();
    rlTranslatef(x, 0, z);
    rlRotatef(rot, 0, 1, 0);
    rlScalef(scale, scale, scale);
    DrawItemModel(id);
    rlPopMatrix();
}

static void ExportAppIcon(const char *path) {
    const int N = 1024;
    RenderTexture2D rt = LoadRenderTexture(N, N);
    Camera3D cam = { { 0.0f, 2.3f, 6.2f }, { 0, 0.75f, 0 }, { 0, 1, 0 }, 30.0f, CAMERA_PERSPECTIVE };
    Rectangle tile = { 100, 100, 824, 824 };               /* macOS icon grid: 824px tile on a 1024 canvas */
    BeginTextureMode(rt);
    ClearBackground(BLANK);
    DrawRectangleRounded(tile, 0.45f, 32, (Color){ 108, 172, 86, 255 });
    BeginScissorMode(0, 0, N, 600);
    DrawRectangleRounded(tile, 0.45f, 32, (Color){ 150, 200, 242, 255 });
    EndScissorMode();
    DrawCircle(760, 270, 70, (Color){ 255, 236, 150, 255 });
    BeginMode3D(cam);
    RenderLit(cam.position, false);
    RenderBeginLit();
    rlDisableBackfaceCulling();
    PlaceItem(ITEM_LANTERN, -0.95f, -0.3f, 1.0f, 20);
    PlaceItem(ITEM_FIDDLE, 0.95f, -0.4f, 0.95f, -15);
    PlaceItem(ITEM_PUMPKIN, 0.0f, 0.4f, 1.3f, 0);
    RenderEndLit();
    EndMode3D();
    rlEnableBackfaceCulling();
    EndTextureMode();
    Image img = LoadImageFromTexture(rt.texture);
    ImageFlipVertical(&img);
    ExportImage(img, path);
    UnloadImage(img);
    UnloadRenderTexture(rt);
}

/* ---------- headless rules test: ./rhyme --selftest ---------- */

#define CHECK(cond, ...) do { if (!(cond)) { printf("FAIL: " __VA_ARGS__); printf("\n"); return 1; } } while (0)

static bool StandNear(float x, float z, float reach) {
    for (float r = 2.4f; r < reach - 0.4f; r += 0.4f)
        for (int a = 0; a < 32; a++) {
            float px = x + cosf(a * PI / 16) * r, pz = z + sinf(a * PI / 16) * r;
            if (!GameBlocked(px, pz, PLAYER_R)) { G.player.x = px; G.player.z = pz; return true; }
        }
    return false;
}

/* flood the walkable ground from the start, so walls, fences and gates can be checked */
#define FW ((int)WORLD_W)
#define FD ((int)WORLD_D + 20)
static unsigned char *reach;
static bool Reached(float x, float z, float within) {
    int n = (int)ceilf(within);
    for (int dz = -n; dz <= n; dz++)
        for (int dx = -n; dx <= n; dx++) {
            int i = (int)floorf(x + WORLD_W / 2) + dx, j = (int)floorf(z + WORLD_D / 2) + dz;
            if (i < 0 || i >= FW || j < 0 || j >= FD || dx * dx + dz * dz > within * within) continue;
            if (reach[j * FW + i]) return true;
        }
    return false;
}
static void Flood(void) {
    int *stack = malloc(sizeof(int) * FW * FD), top = 0;
    reach = calloc(FW * FD, 1);
    stack[top++] = ((int)(G.player.z + WORLD_D / 2)) * FW + (int)(G.player.x + WORLD_W / 2);
    reach[stack[0]] = 1;
    while (top > 0) {
        int c = stack[--top], i = c % FW, j = c / FW;
        static const int N[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
        for (int k = 0; k < 4; k++) {
            int a = i + N[k][0], b = j + N[k][1];
            if (a < 0 || a >= FW || b < 0 || b >= FD || reach[b * FW + a]) continue;
            if (GameBlocked(a + 0.5f - WORLD_W / 2, b + 0.5f - WORLD_D / 2, PLAYER_R)) continue;
            reach[b * FW + a] = 1;
            stack[top++] = b * FW + a;
        }
    }
    free(stack);
}

static int SelfTest(void) {
    for (unsigned seed = 1; seed <= 300; seed++) {
        GameInit(seed);
        CHECK(!GameBlocked(G.player.x, G.player.z, PLAYER_R), "start position blocked");
        if (seed == 1) {
            Flood();
            for (int i = 0; i < NUM_SPOTS; i++) {
                CHECK(!GameBlocked(SPOTS[i][0], SPOTS[i][1], 1.6f), "hiding spot %d (%g, %g) is inside something", i, SPOTS[i][0], SPOTS[i][1]);
                CHECK(Reached(SPOTS[i][0], SPOTS[i][1], 2), "hiding spot %d (%g, %g) cannot be walked to", i, SPOTS[i][0], SPOTS[i][1]);
            }
            for (int i = 0; i < NUM_QUESTS; i++)
                CHECK(Reached(G.npcs[i].x, G.npcs[i].z, NPC_REACH - 2), "%s cannot be walked to", G.npcs[i].name);
        }
        for (int i = 0; i < NUM_QUESTS; i++) {
            for (int j = 0; j < i; j++)
                CHECK(G.items[i].x != G.items[j].x || G.items[i].z != G.items[j].z, "seed %u: two items share a spot", seed);
            CHECK(hypotf(G.items[i].x - G.npcs[i].x, G.items[i].z - G.npcs[i].z) >= ITEM_MIN_DIST, "seed %u: item %d too near owner", seed, i);
        }
        /* a wrong item is refused and scores nothing */
        G.player.x = G.items[1].x; G.player.z = G.items[1].z;
        GameAction();
        CHECK(G.player.held == 1, "pick up failed");
        CHECK(StandNear(G.npcs[0].x, G.npcs[0].z, NPC_REACH), "cannot stand near npc 0");
        GameAction();
        CHECK(G.score == 0 && G.player.held == 1 && G.npcs[0].bubble == BUBBLE_NO, "wrong item was accepted");
        GameDrop();
        CHECK(G.player.held == -1 && G.items[1].state == ITEM_GROUND, "drop failed");
        /* picking up while carrying swaps: never two items at once */
        G.player.x = G.items[2].x; G.player.z = G.items[2].z;
        GameAction();
        float ox = G.items[3].x, oz = G.items[3].z;
        G.player.x = ox; G.player.z = oz;
        GameAction();
        CHECK(G.player.held == 3 && G.items[2].state == ITEM_GROUND && G.items[2].x == ox && G.items[2].z == oz, "swap failed");
        GameDrop();
        /* full play-through */
        for (int i = 0; i < NUM_QUESTS; i++) {
            G.player.x = G.items[i].x; G.player.z = G.items[i].z;
            Target t = GameFindTarget();
            CHECK(t.type == TARGET_ITEM && t.index == i, "seed %u: item %d not targetable", seed, i);
            GameAction();
            CHECK(G.player.held == i, "seed %u: could not pick up %d", seed, i);
            CHECK(StandNear(G.npcs[i].x, G.npcs[i].z, NPC_REACH), "no free ground near %s", G.npcs[i].name);
            t = GameFindTarget();
            CHECK(t.type == TARGET_NPC && t.index == i, "seed %u: %s not targetable", seed, G.npcs[i].name);
            GameAction();
            CHECK(G.score == i + 1 && G.player.held == -1 && G.npcs[i].done, "seed %u: delivery %d failed", seed, i);
            CHECK(G.won == (i == NUM_QUESTS - 1), "win flag wrong after %d", i + 1);
        }
    }
    printf("selftest OK: 300 shuffles, %d solids, %d trees on the map\n", NUM_SOLIDS, NUM_TREES);
    return 0;
}

int main(int argc, char **argv) {
    if (argc > 1 && strcmp(argv[1], "--selftest") == 0) return SelfTest();
    /* --dump dir: write the generated scene's parts to text files, for checking against a reference */
    if (argc > 2 && strcmp(argv[1], "--dump") == 0) { SceneGenerate(argv[2]); return 0; }

    /* --shot out.png x z yawDeg [elevation] [dist] [map|list|win]: render one frame to a file */
    bool shot = argc > 5 && strcmp(argv[1], "--shot") == 0;
    bool startFull = argc > 1 && strcmp(argv[1], "--fullscreen") == 0;
    bool iconMode = argc > 2 && strcmp(argv[1], "--icon") == 0;

    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | (iconMode ? FLAG_WINDOW_HIDDEN : 0));
    InitWindow(1280, 720, "Rhyme Roundup");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);                  /* Esc does nothing; close the window (or Cmd+Q) to quit */
    RenderInit();
    BuildIcons();
    if (iconMode) { ExportAppIcon(argv[2]); CloseWindow(); return 0; }
    GameInit(shot ? 7u : (unsigned)time(NULL));
    RenderLoadScene();

    if (shot) {
        simpleMode = argc > 8 && strcmp(argv[8], "simple") == 0;
        G.player.x = (float)atof(argv[3]);
        G.player.z = (float)atof(argv[4]);
        camYaw = (float)atof(argv[5]) * DEG2RAD;
        G.player.facing = PI - camYaw;
        if (argc > 6) camElev = (float)atof(argv[6]);
        if (argc > 7) camDist = (float)atof(argv[7]);
        const char *mode = argc > 8 ? argv[8] : "";
        showMap = strcmp(mode, "map") == 0;
        showList = strcmp(mode, "list") == 0;
        confirmRestart = strcmp(mode, "confirm") == 0;
        if (strcmp(mode, "talk") == 0) GameAction();
        if (strcmp(mode, "carry") == 0) { G.items[14].state = ITEM_HELD; G.player.held = 14; GameAction(); }
        GameUpdate(0.5f);
        for (int i = 0; i < 4; i++) RenderFrame(-1);
        Image img = LoadImageFromScreen();
        ExportImage(img, argv[2]);
        UnloadImage(img);
        CloseWindow();
        return 0;
    }

    if (startFull) ToggleBorderlessWindowed();
    DisableCursor();
    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        if (dt > 0.05f) dt = 0.05f;
        HandleInput(dt);
        if (!confirmRestart) GameUpdate(dt);
        RenderFrame(dt);
    }
    for (int i = 0; i < NUM_QUESTS; i++) UnloadRenderTexture(icons[i]);
    RenderUnload();
    CloseWindow();
    return 0;
}
