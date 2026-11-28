#include "game.h"
#include "rlgl.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Flat shading from screen-space derivatives (no vertex normals needed) plus distance fog. */
static const char *VS =
    "#version 330\n"
    "in vec3 vertexPosition; in vec2 vertexTexCoord; in vec4 vertexColor;\n"
    "uniform mat4 mvp;\n"
    "out vec3 fragPos; out vec2 fragTexCoord; out vec4 fragColor;\n"
    "void main(){ fragPos = vertexPosition; fragTexCoord = vertexTexCoord; fragColor = vertexColor;\n"
    "  gl_Position = mvp*vec4(vertexPosition, 1.0); }\n";
static const char *FS =
    "#version 330\n"
    "in vec3 fragPos; in vec2 fragTexCoord; in vec4 fragColor;\n"
    "uniform sampler2D texture0; uniform vec4 colDiffuse; uniform vec3 viewPos; uniform float fogDensity;\n"
    "out vec4 finalColor;\n"
    "void main(){\n"
    "  vec4 base = texture(texture0, fragTexCoord)*fragColor*colDiffuse;\n"
    "  vec3 n = cross(dFdx(fragPos), dFdy(fragPos));\n"
    "  float l = length(n);\n"
    "  n = (l > 1e-12) ? n/l : vec3(0.0, 1.0, 0.0);\n"
    "  if (dot(n, viewPos - fragPos) < 0.0) n = -n;\n"
    "  float light = 0.66 + 0.34*dot(n, normalize(vec3(0.45, 0.8, 0.35))) + 0.06*n.y;\n"
    "  vec3 c = base.rgb*light;\n"
    "  float fog = 1.0 - exp(-pow(length(viewPos - fragPos)*fogDensity, 2.0));\n"
    "  finalColor = vec4(mix(c, vec3(0.62, 0.80, 0.95), fog), base.a);\n"
    "}\n";

static Shader shader;
static int locViewPos, locFog;
static RenderTexture2D icons[NUM_QUESTS];
static float camYaw = 0.0f, camElev = 0.36f, camDist = 9.0f;
static bool showMap = false, showList = false, confirmRestart = false;

/* Two control schemes, toggled with M. Simple: arrow keys or WASD only, the camera stays behind
   the player and walking up to something uses it. Advanced: mouse look, and you click to act. */
#define SIMPLE_ELEV 0.40f
#define SIMPLE_DIST 9.5f
static bool simpleMode = true;
static Target autoLast = { TARGET_NONE, -1 };   /* what simple mode last acted on, so it acts once per approach */

static void SetShaderView(Vector3 pos, float fog) {
    SetShaderValue(shader, locViewPos, &pos, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader, locFog, &fog, SHADER_UNIFORM_FLOAT);
}

/* Render every item once into a small texture: these are the "pictures" characters show. */
static void BuildIcons(void) {
    Camera3D cam = { { 1.7f, 1.5f, 2.2f }, { 0, 0.5f, 0 }, { 0, 1, 0 }, 30.0f, CAMERA_PERSPECTIVE };
    for (int i = 0; i < NUM_QUESTS; i++) {
        icons[i] = LoadRenderTexture(192, 192);
        SetTextureFilter(icons[i].texture, TEXTURE_FILTER_BILINEAR);
        BeginTextureMode(icons[i]);
        ClearBackground(BLANK);
        BeginMode3D(cam);
        BeginShaderMode(shader);
        SetShaderView(cam.position, 0.0f);
        rlDisableBackfaceCulling();
        DrawItemModel(i);
        EndShaderMode();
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
    Vector3 head = { n->x, GroundHeight(n->x, n->z) + n->yOff + 2.3f * n->scale, n->z };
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

/* Draws the world map in a square at (ox, oy). The big Tab map adds trees and names. */
static void DrawMapAt(float ox, float oy, float size, bool full) {
    float k = size / (2 * WORLD_HALF + 8);
    float dot = full ? 6.0f : 3.5f;
#define MX(wx) (ox + size / 2 + (wx) * k)
#define MY(wz) (oy + size / 2 + (wz) * k)
    DrawRectangleRounded((Rectangle){ ox - 6, oy - 6, size + 12, size + 12 }, 0.05f, 6, (Color){ 244, 232, 200, full ? 240 : 215 });
    DrawRectangle((int)ox, (int)oy, (int)size, (int)size, (Color){ 150, 200, 130, 255 });
    DrawCircleV((Vector2){ MX(HILL_X), MY(HILL_Z) }, HILL_R * k, (Color){ 130, 185, 110, 255 });
    DrawCircleV((Vector2){ MX(54), MY(-50) }, 7 * k, (Color){ 90, 155, 220, 255 });
    for (int i = 0; i < NUM_PATHS; i++)
        DrawLineEx((Vector2){ MX(PATHS[i][0]), MY(PATHS[i][1]) }, (Vector2){ MX(PATHS[i][2]), MY(PATHS[i][3]) }, 2.4f * k + 1,
                   (Color){ 222, 200, 150, 255 });
    if (full)
        for (int i = 0; i < G.ntrees; i++)
            DrawCircleV((Vector2){ MX(G.trees[i].x), MY(G.trees[i].z) }, 3, (Color){ 70, 140, 75, 255 });
    for (int i = 0; i < NUM_QUESTS; i++) {
        const Npc *n = &G.npcs[i];
        Vector2 p = { MX(n->x), MY(n->z) };
        DrawCircleV(p, dot, n->done ? (Color){ 50, 160, 70, 255 } : (Color){ 220, 80, 60, 255 });
        DrawCircleLinesV(p, dot, DARKGRAY);
        if (full) {
            int tw = MeasureText(n->name, 10);
            DrawText(n->name, (int)(p.x - tw / 2), (int)p.y + ((i & 1) ? -18 : 8), 10, (Color){ 40, 40, 50, 255 });
        }
    }
    /* player arrow points where the camera looks */
    Vector2 pp = { MX(G.player.x), MY(G.player.z) };
    float yaw = simpleMode ? PI - G.player.facing : camYaw;
    Vector2 f = { sinf(yaw), -cosf(yaw) };
    float a = full ? 1.0f : 0.75f;
    DrawCircleV(pp, 9 * a, (Color){ 255, 255, 255, 200 });
    DrawCircleLinesV(pp, 9 * a, (Color){ 30, 60, 200, 255 });
    /* vertex order matters: raylib culls clockwise 2D triangles */
    DrawTriangle((Vector2){ pp.x + f.x * 15 * a, pp.y + f.y * 15 * a },
                 (Vector2){ pp.x - f.x * 6 * a + f.y * 5 * a, pp.y - f.y * 6 * a - f.x * 5 * a },
                 (Vector2){ pp.x - f.x * 6 * a - f.y * 5 * a, pp.y - f.y * 6 * a + f.x * 5 * a }, (Color){ 30, 60, 200, 255 });
#undef MX
#undef MY
}

static void DrawMap(void) {
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    float size = sh * 0.8f, ox = (sw - size) / 2, oy = (sh - size) / 2;
    DrawMapAt(ox, oy, size, true);
    DrawText("MAP  -  red: still waiting   green: happy   blue: you", (int)ox, (int)(oy + size + 14), 16, RAYWHITE);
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
    Vector3 target = { G.player.x, GroundHeight(G.player.x, G.player.z) + 1.7f, G.player.z };
    float yaw = simpleMode ? PI - G.player.facing : camYaw, elev = simpleMode ? SIMPLE_ELEV : camElev;
    float dist = simpleMode ? SIMPLE_DIST : camDist;
    Vector3 f = { sinf(yaw), 0, -cosf(yaw) };
    Vector3 pos = { target.x - f.x * dist * cosf(elev), target.y + dist * sinf(elev),
                    target.z - f.z * dist * cosf(elev) };
    float floorY = GroundHeight(pos.x, pos.z) + 0.6f;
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
        camDist -= GetMouseWheelMove() * 0.8f;
        if (camDist < 4) camDist = 4;
        if (camDist > 18) camDist = 18;
    }

    float mf = (float)((IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)) - (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)));
    float mr = (float)((IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) - (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)));
    float run = (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT)) ? 15.0f : 9.0f;
    if (simpleMode) {
        /* left / right turn the player (and the view with them), up / down walk forward / back */
        if (!G.won) G.player.facing -= mr * 2.4f * dt;
        G.player.moving = mf != 0 && !G.won;
        if (G.player.moving) {
            float speed = mf > 0 ? run : run * 0.6f;      /* backing up is slower */
            GameMovePlayer(sinf(G.player.facing) * mf * speed * dt, cosf(G.player.facing) * mf * speed * dt);
            G.player.walkPhase += dt * speed * 1.3f;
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
            G.player.walkPhase += dt * run * 1.3f;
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

static void RenderFrame(void) {
    Camera3D cam = MakeCamera();
    float t = (float)GetTime();
    BeginDrawing();
    ClearBackground((Color){ 158, 204, 242, 255 });
    BeginMode3D(cam);
    BeginShaderMode(shader);
    SetShaderView(cam.position, 0.0075f);
    rlDisableBackfaceCulling();
    DrawWorld(t);
    DrawActors(t);
    EndShaderMode();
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
    BeginShaderMode(shader);
    SetShaderView(cam.position, 0.0f);
    rlDisableBackfaceCulling();
    PlaceItem(ITEM_LANTERN, -0.95f, -0.3f, 1.0f, 20);
    PlaceItem(ITEM_FIDDLE, 0.95f, -0.4f, 0.95f, -15);
    PlaceItem(ITEM_PUMPKIN, 0.0f, 0.4f, 1.3f, 0);
    EndShaderMode();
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
    for (float r = 1.2f; r < reach - 0.2f; r += 0.2f)
        for (int a = 0; a < 32; a++) {
            float px = x + cosf(a * PI / 16) * r, pz = z + sinf(a * PI / 16) * r;
            if (!GameBlocked(px, pz, 0.6f)) { G.player.x = px; G.player.z = pz; return true; }
        }
    return false;
}

static int SelfTest(void) {
    for (unsigned seed = 1; seed <= 300; seed++) {
        GameInit(seed);
        CHECK(!GameBlocked(G.player.x, G.player.z, 0.6f), "start position blocked");
        for (int i = 0; i < NUM_SPOTS; i++)
            CHECK(!GameBlocked(SPOTS[i][0], SPOTS[i][1], 0.8f), "hiding spot %d is inside something", i);
        for (int i = 0; i < NUM_QUESTS; i++) {
            for (int j = 0; j < i; j++)
                CHECK(G.items[i].x != G.items[j].x || G.items[i].z != G.items[j].z, "seed %u: two items share a spot", seed);
            CHECK(hypotf(G.items[i].x - G.npcs[i].x, G.items[i].z - G.npcs[i].z) >= 20, "seed %u: item %d too near owner", seed, i);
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
    printf("selftest OK: 300 shuffles, %d colliders, %d trees\n", G.ncol, G.ntrees);
    return 0;
}

int main(int argc, char **argv) {
    if (argc > 1 && strcmp(argv[1], "--selftest") == 0) return SelfTest();

    /* --shot out.png x z yawDeg [elevation] [dist] [map|list|win]: render one frame to a file */
    bool shot = argc > 5 && strcmp(argv[1], "--shot") == 0;
    bool startFull = argc > 1 && strcmp(argv[1], "--fullscreen") == 0;
    bool iconMode = argc > 2 && strcmp(argv[1], "--icon") == 0;

    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | (iconMode ? FLAG_WINDOW_HIDDEN : 0));
    InitWindow(1280, 720, "Rhyme Roundup");
    SetTargetFPS(60);
    shader = LoadShaderFromMemory(VS, FS);
    locViewPos = GetShaderLocation(shader, "viewPos");
    locFog = GetShaderLocation(shader, "fogDensity");
    BuildIcons();
    if (iconMode) { ExportAppIcon(argv[2]); CloseWindow(); return 0; }
    GameInit(shot ? 7u : (unsigned)time(NULL));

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
        for (int i = 0; i < 4; i++) RenderFrame();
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
        RenderFrame();
    }
    for (int i = 0; i < NUM_QUESTS; i++) UnloadRenderTexture(icons[i]);
    UnloadShader(shader);
    CloseWindow();
    return 0;
}
