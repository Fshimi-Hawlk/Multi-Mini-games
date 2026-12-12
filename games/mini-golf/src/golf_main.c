/**
    @file golf_main.c
    @author Maxime CHAUVEAU
    @date 2026-04-07
    @date 2026-04-14
    @brief Core game logic for Golf 3D: wind, aim arrow, club billboard,

    Contributors:
        - Maxime CHAUVEAU:
            - v1.1 Bugfix Patch: Fix terrain and sprite texture loading (mipmaps, repeat wrapping).
            - v1.1 Bugfix Patch: Add a realistic daytime sky (gradient, soft sun) drawn behind the 3D scene.
*/
#include "golf.h"

/* ─── Vent ───────────────────────────────────────────────────────────────── */

/**
    @brief Randomizes the wind speed and direction.
    @param[in,out] g Golf game state.
*/
void Game_NewWind(GolfGame *g) {
    float kmh = (float)GetRandomValue(0, 35);
    float deg = (float)GetRandomValue(0, 359);
    float rad = deg * DEG2RAD;
    g->wind.speed = kmh;
    g->wind.direction = deg;
    /* Unit vector. Physics scales it by speed (km/h). */
    g->wind.vec = (Vector3){sinf(rad), 0.0f, cosf(rad)};
}

/* ─── Flèche de visée 3D ─────────────────────────────────────────────────── */

/**
    @brief Renders a 3D aiming arrow pointing in the current shot direction.
    @param[in] g Golf game state.
*/
static void draw_aim_arrow(GolfGame *g) {
    Ball   *b   = &g->ball;
    float   len = 2.0f;
    float   rad = g->aim_angle * DEG2RAD;
    Vector3 max_pt = {
        b->pos.x + sinf(rad)*len,
        b->pos.y + 0.1f,
        b->pos.z + cosf(rad)*len
    };
    DrawLine3D(b->pos, max_pt, (Color){100,100,255,80});
}

/* ─── Club billboard ─────────────────────────────────────────────────────── */

/**
    @brief Renders a 3D billboard representing the selected club.
    @param[in] g Golf game state.
*/
static void draw_club_3d(GolfGame *g) {
    Ball    *b   = &g->ball;
    float    off = 0.8f;
    float    rad = (g->aim_angle + 180.0f) * DEG2RAD;
    Vector3 club_pos = {
        b->pos.x + sinf(rad)*off,
        b->pos.y + 0.5f,
        b->pos.z + cosf(rad)*off
    };
    DrawBillboard(g->gcam.cam, g->tex_club, club_pos, 2.0f, WHITE);
}

/* ─── Marqueurs de départ ────────────────────────────────────────────────── */

/**
    @brief Renders the tee markers at the start of the hole.
    @param[in] g Golf game state.
*/
static void draw_tee_markers(GolfGame *g) {
    HoleData *h  = &g->holes[g->current_hole];
    Vector3   tee = h->tee_pos;
    float     ty  = tee.y + 0.05f;
    int       i;
    for (i = -1; i <= 1; i += 2) {
        DrawCylinder((Vector3){tee.x,ty,tee.z}, 0.02f,0.03f,0.08f,6,
                     (Color){180,120,60,255});
    }
}

/* ─── Textures ───────────────────────────────────────────────────────────── */

/**
    @brief Load a sprite (ball, club). Bilinear, no mipmaps required.
*/
static Texture2D load_sprite_texture(const char *path) {
    Texture2D tex = LoadTexture(path);
    if (tex.id == 0) {
        TraceLog(LOG_WARNING, "MINI-GOLF: texture manquante: %s", path);
        return tex;
    }
    SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(tex, TEXTURE_WRAP_CLAMP);
    return tex;
}

/**
    @brief Load a terrain texture and make it a complete mipmapped texture.

    TRILINEAR sampling without mipmaps leaves the texture incomplete.
    Mesa (llvmpipe and the WSL d3d12 GL layer) then draws it black or
    as garbage. Mipmaps plus repeat wrapping is what the terrain UVs need.
*/
static Texture2D load_terrain_texture(const char *path) {
    Texture2D tex = LoadTexture(path);
    if (tex.id == 0) {
        TraceLog(LOG_WARNING, "MINI-GOLF: texture manquante: %s", path);
        return tex;
    }
    GenTextureMipmaps(&tex);
    if (tex.mipmaps > 1) {
        SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR);
    } else {
        SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
    }
    SetTextureWrap(tex, TEXTURE_WRAP_REPEAT);
    return tex;
}

static void golf_sync_screen(GolfGame *g) {
    int w = GetScreenWidth();
    int h = GetScreenHeight();
    g->screen_w = (w > 0) ? w : SCREEN_W;
    g->screen_h = (h > 0) ? h : SCREEN_H;
}

/* ─── Init ───────────────────────────────────────────────────────────────── */

/**
    @brief Initializes the golf game state, textures, and cameras.
    @param[in,out] g Golf game state to initialize.
*/
void Game_Init(GolfGame *g) {
    int i;
    memset(g, 0, sizeof(GolfGame));

    g->screen_w = SCREEN_W;
    g->screen_h = SCREEN_H;
    g->state    = STATE_MENU;

    for (i = 0; i < MAX_HOLES; i++) g->score.strokes[i] = SCORE_HOLE_OUT;

    Golf_InitCourse(g);
    Ball_Init(&g->ball, (Vector3){0,0,0});
    GCam_Init(&g->gcam, (Vector3){0,0,0});

    g->tex_ball = load_sprite_texture(ASSET_PATH "balle.png");
    g->tex_club = load_sprite_texture(ASSET_PATH "club.png");
    g->tex_fairway = load_terrain_texture(ASSET_PATH "pelouse.jpg");
    g->tex_rough = load_terrain_texture(ASSET_PATH "pelouse.jpg");
    g->tex_green = load_terrain_texture(ASSET_PATH "pelouse.jpg");
    g->tex_sand = load_terrain_texture(ASSET_PATH "sable.jpg");
    g->tex_water = load_terrain_texture(ASSET_PATH "eau.jpg");

    g->show_trajectory = true;
    g->power           = 0.0f;
    g->power_rising    = true;
    g->club            = CLUB_DRIVER;
}

/* ─── Update ─────────────────────────────────────────────────────────────── */

/**
    @brief Updates the game state based on elapsed time and user input.
    @param[in,out] g Golf game state.
    @param[in]     dt Elapsed time since the last frame.
*/
void Game_Update(GolfGame *g, float dt) {
    int k;

    golf_sync_screen(g);

    switch (g->state) {

    case STATE_MENU:
        break;

    case STATE_HOLE_INTRO:
        g->intro_timer += dt;
        GCam_Update(&g->gcam, g, dt);
        if (g->intro_timer > 3.5f) {
            g->state = STATE_AIMING;
            GCam_SetMode(&g->gcam, CAM_ORBIT);
        }
        break;

    case STATE_AIMING:
        GCam_Update(&g->gcam, g, dt);
        if (IsKeyDown(KEY_LEFT))  g->aim_angle -= 60.0f * dt;
        if (IsKeyDown(KEY_RIGHT)) g->aim_angle += 60.0f * dt;

        if (IsKeyPressed(KEY_TAB))
            g->club = (ClubType)((g->club + 1) % CLUB_COUNT);
        for (k = KEY_ONE; k <= KEY_SIX; k++)
            if (IsKeyPressed(k)) g->club = (ClubType)(k - KEY_ONE);

        if (g->ball.surface == SURF_GREEN && g->club != CLUB_PUTTER)
            g->club = CLUB_PUTTER;

        if (IsKeyPressed(KEY_T)) g->show_trajectory = !g->show_trajectory;

        if (IsKeyPressed(KEY_SPACE)) {
            g->state        = STATE_POWER;
            g->power        = 0.0f;
            g->power_rising = true;
        }
        if (IsKeyPressed(KEY_ESCAPE)) g->state = STATE_PAUSED;
        break;

    case STATE_POWER: {
        float speed_rate = 1.2f;
        GCam_Update(&g->gcam, g, dt);
        if (g->power_rising) {
            g->power += speed_rate * dt;
            if (g->power >= 1.0f) { g->power = 1.0f; g->power_rising = false; }
        } else {
            g->power -= speed_rate * dt;
            if (g->power <= 0.0f) { g->power = 0.0f; g->power_rising = true; }
        }
        if (IsKeyPressed(KEY_SPACE) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Ball_Shoot(g);
            g->state = STATE_BALL_MOVING;
            GCam_SetMode(&g->gcam, CAM_FOLLOW);
        }
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) {
            g->state = STATE_AIMING;
            g->power = 0.0f;
        }
        break;
    }

    case STATE_BALL_MOVING: {
        int strokes;
        Ball_Update(g, dt);
        GCam_Update(&g->gcam, g, dt);

        if (Ball_IsInHole(g)) {
            g->ball.state = BALL_IN_HOLE;
            strokes = g->ball.strokes + g->ball.penalty;
            g->score.strokes[g->current_hole] = strokes;
            g->score.total  += strokes;
            g->score.to_par += strokes - g->holes[g->current_hole].par;
            g->state        = STATE_HOLE_RESULT;
            g->state_timer  = 0.0f;
            GCam_SetMode(&g->gcam, CAM_ORBIT);
            break;
        }
        if (g->ball.state == BALL_IDLE) {
            g->state = STATE_AIMING;
            g->power = 0.5f;
            GCam_SetMode(&g->gcam, CAM_ORBIT);
            if (g->ball.surface == SURF_GREEN) g->club = CLUB_PUTTER;
        }
        break;
    }

    case STATE_HOLE_RESULT: {
        int next;
        g->state_timer += dt;
        GCam_Update(&g->gcam, g, dt);
        if (IsKeyPressed(KEY_SPACE) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (g->current_hole < MAX_HOLES - 1) {
                next = g->current_hole + 1;
                Golf_StartHole(g, next);
                g->state       = STATE_HOLE_INTRO;
                g->intro_timer = 0.0f;
                GCam_SetMode(&g->gcam, CAM_HOLE);
            } else {
                g->state = STATE_SCORECARD;
            }
        }
        break;
    }

    case STATE_SCORECARD:
        /* ESC ou ESPACE sur le scorecard → fin de partie (retour lobby) */
        /* Géré dans golfAPI.c (golf_gameLoop) pour setter base.running = false */
        break;

    case STATE_PAUSED:
        if (IsKeyPressed(KEY_ESCAPE)) g->state = g->prev_state;
        break;
    }

    if (g->state != STATE_PAUSED) g->prev_state = g->state;
}

/* ─── Daytime sky ────────────────────────────────────────────────────────── */

static Color sky_lerp(Color a, Color b, float t) {
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return (Color){
        (unsigned char)(a.r + (b.r - a.r) * t),
        (unsigned char)(a.g + (b.g - a.g) * t),
        (unsigned char)(a.b + (b.b - a.b) * t),
        255
    };
}

/**
    @brief Draws the daytime sky behind the 3D scene (2D, before BeginMode3D).

    The gradient follows the camera pitch: deep blue at the zenith, pale blue
    at the horizon, a soft haze under it. A discreet sun is projected from a
    fixed world direction.
    @param[in] g Golf game state.
*/
static void draw_sky(GolfGame *g) {
    const Camera3D *cam = &g->gcam.cam;
    const Color zenith  = { 22,  84, 186, 255};
    const Color horizon = {176, 218, 246, 255};
    const Color haze_a  = {176, 218, 246, 255};
    const Color haze_b  = {150, 196, 150, 255};
    int     sw = g->screen_w, sh = g->screen_h;
    Vector3 fwd = Vector3Normalize(Vector3Subtract(cam->target, cam->position));
    float   pitch = asinf(Clamp(-fwd.y, -1.0f, 1.0f));      /* >0: looking down */
    float   tanh2 = tanf(cam->fovy * 0.5f * DEG2RAD);
    float   half  = sh * 0.5f;
    float   hy    = half - (tanf(pitch) / tanh2) * half;    /* horizon line (px) */
    int     bands = 240, i;

    /* Sky: horizontal bands based on the elevation of each screen row */
    for (i = 0; i < bands; i++) {
        float y0 = sh * (float)i / bands;
        float y1 = sh * (float)(i + 1) / bands;
        float ym = (y0 + y1) * 0.5f;
        float elev = -pitch - atanf((ym - half) / half * tanh2);   /* rad above the horizon */
        Color c;
        if (elev >= 0.0f) c = sky_lerp(horizon, zenith, powf(elev / (60.0f * DEG2RAD), 0.6f));
        else              c = sky_lerp(haze_a, haze_b, -elev / (12.0f * DEG2RAD));
        DrawRectangle(0, (int)y0, sw, (int)(y1 - y0) + 1, c);
    }
    (void)hy;

    /* Soft sun (fixed world direction, in front of the tee) */
    {
        Vector3 sun_dir = Vector3Normalize((Vector3){-0.32f, 0.13f, 0.88f});
        if (Vector3DotProduct(sun_dir, fwd) > 0.15f) {
            Vector2 sp = GetWorldToScreen(Vector3Add(cam->position, Vector3Scale(sun_dir, 500.0f)), *cam);
            float   k  = half / tanh2;                      /* px per unit of tan(angle) */
            float   r  = 0.07f * k;
            DrawCircleGradient((int)sp.x, (int)sp.y, r * 4.0f,
                               (Color){255,244,200,90}, (Color){255,244,200,0});
            DrawCircleGradient((int)sp.x, (int)sp.y, r * 1.6f,
                               (Color){255,248,215,170}, (Color){255,248,215,0});
            DrawCircle((int)sp.x, (int)sp.y, r * 0.45f, (Color){255,252,235,255});
        }
    }
}

/* ─── Draw ───────────────────────────────────────────────────────────────── */

/**
    @brief Draws the 3D scene and the UI.
    @param[in] g Golf game state.
*/
void Game_Draw(GolfGame *g) {
    golf_sync_screen(g);
    ClearBackground((Color){150,196,150,255});

    if (g->state == STATE_MENU)      { UI_DrawMenu(g);      return; }
    if (g->state == STATE_SCORECARD) { UI_DrawScorecard(g); return; }

    draw_sky(g);

    GCam_BeginMode3D(&g->gcam);
        /* Distant meadow removed: it formed a flat band under the sky */
        DrawPlane(
            (Vector3){0, -1.5f, g->holes[g->current_hole].distance_m * SCALE / 2.0f},
            (Vector2){100, g->holes[g->current_hole].distance_m * SCALE + 40},
            (Color){58,120,52,255}
        );
        Golf_DrawTerrain(g);
        Golf_DrawHazards(g);
        Golf_DrawFlag(g);
        Golf_DrawHoleCup(g);
        draw_tee_markers(g);
        draw_aim_arrow(g);
        draw_club_3d(g);
        Ball_DrawTrajectory(g);
        Ball_Draw(g);
    GCam_EndMode3D();

    UI_DrawHUD(g);
    UI_DrawPower(g);
    if (g->state == STATE_HOLE_INTRO)  UI_DrawHoleIntro(g);
    if (g->state == STATE_HOLE_RESULT) UI_DrawHoleResult(g);
    if (g->state == STATE_PAUSED)      UI_DrawPaused(g);
}

/* ─── Cleanup ────────────────────────────────────────────────────────────── */

/**
    @brief Frees loaded resources (textures, etc.).
    @param[in,out] g Golf game state.
*/
void Game_Cleanup(GolfGame *g) {
    UnloadTexture(g->tex_ball);
    UnloadTexture(g->tex_club);
    UnloadTexture(g->tex_fairway);
    UnloadTexture(g->tex_rough);
    UnloadTexture(g->tex_green);
    UnloadTexture(g->tex_sand);
    UnloadTexture(g->tex_water);
}
