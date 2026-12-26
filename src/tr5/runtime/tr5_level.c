#include "../ui/tr5_inventory_view.h"
#include "../../shared/ui/menu_actions.h"
#include "../render/tr5_items.h"
#include "../objects/tr5_inventory.h"
#include "../player/tr5_combat.h"
#include "tr5_level.h"
#include "../data/tr5_world.h"
#include "../render/tr5_scene.h"
#include "../render/tr5_lara.h"
#include "../camera/tr5_camera.h"
#include "../input/tr5_keyboard.h"
#include "../../platform/windows/window.h"
#include "../render/tr5_cinematic.h"
#include <mmsystem.h>
#include <math.h>
#include <string.h>

/* Inspection camera only. Keep it separate from Lara's simulation. */
typedef struct {
    double x, y, z, yaw, pitch;
} Camera;
static const double radians = 3.14159265358979323846 / 180.;

typedef struct {
    Tr5World world;
    Tr5Scene scene;
    Camera start;
    Tr5Motion motion;
    Tr5Player player;
    Tr5Camera chase;
    Tr5Director director;
    int audio, audio_paused;
    const char *root;
    Tr5Skin skin;
    Tr5ItemMeshes meshes;
    Tr5Hair hair;
    Tr5InventoryView inventory;
    Tr5Font font;
} Level;

static void reset_player(Level *l) {
    tr5_reset(&l->motion, &l->player);
    tr5_camera_reset(&l->motion, &l->player, &l->chase);
    memset(&l->hair, 0, sizeof l->hair);
    if (l->skin.hair_count)
        tr5_hair_tick(&l->motion, &l->player, &l->hair);
}

static Camera follow(const Tr5Camera *c) {
    double x = c->target.x - c->pos.x, y = c->pos.y - c->target.y, z = c->target.z - c->pos.z;
    return (Camera){c->pos.x / 1024., -c->pos.y / 1024., c->pos.z / 1024., atan2(x, z) / radians,
                    atan2(y, hypot(x, z)) / radians};
}

static void release_level(Level *level) {
    if (level->audio)
        mciSendStringA("close tr5clip", NULL, 0, NULL);
    tr5_director_free(&level->director);
    tr5_font_free(&level->font);
    tr5_items_free(&level->meshes);
    tr5_objects_free(&level->motion);
    tr5_skin_free(&level->skin);
    tr5_motion_free(&level->motion);
    tr5_scene_free(&level->scene);
    tr5_world_free(&level->world);
}

static int load_level(const char *root, int number, Level *level) {
    char path[MAX_PATH], magic[4], name[16];
    snprintf(path, sizeof path, "%s/Source/TR5/PC/CACHE/LEVELS/index.bin", root);
    FILE *file = fopen(path, "rb");
    if (!file)
        return 0;
    int ok = fread(magic, 1, 4, file) == 4 && !memcmp(magic, "T5I1", 4) &&
             !fseek(file, 16 * (number - 1), SEEK_CUR) && fread(name, 1, 16, file) == 16;
    fclose(file);
    if (!ok || !name[0] || name[15] || strspn(name, "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_") != strlen(name))
        return 0;
    snprintf(path, sizeof path, "%s/Source/TR5/PC/DATA/%s.TRC", root, name);
    Tr5World *w = &level->world;
    if (!tr5_world_load(w, path))
        return 0;
    snprintf(path, sizeof path, "%s/Source/TR5/PC/CACHE/LEVELS/%02d.bin", root, number);
    file = fopen(path, "rb");
    if (!file)
        return 0;
    ok = tr5_scene_load(&level->scene, file);
    fclose(file);
    if (!ok || w->room_count != level->scene.room_count || level->scene.replacement[w->room])
        return 0;
    level->start = (Camera){w->x / 1024., -w->y / 1024. + .65, w->z / 1024., w->yaw * 360. / 65536., 0};
    snprintf(path, sizeof path, "%s/Source/TR5/PC/CACHE/LEVELS/angles.bin", root);
    if (!tr5_motion_init(&level->motion, w, path))
        return 0;
    snprintf(path, sizeof path, "%s/Source/TR5/PC/CACHE/LEVELS/%02d.skin", root, number);
    if (!tr5_skin_load(&level->skin, &level->scene, &level->motion, path))
        return 0;
    snprintf(path, sizeof path, "%s/Source/TR5/PC/CACHE/LEVELS/%02d.items", root, number);
    if (!tr5_items_load(&level->meshes, w, &level->scene, path) || !tr5_objects_init(&level->motion, w))
        return 0;
    snprintf(path, sizeof path, "%s/Source/TR5/PC/CACHE/LEVELS/%02d.inv", root, number);
    if (!tr5_inventory_load(&level->motion, path))
        return 0;
    snprintf(path, sizeof path, "%s/Source/TR5/PC/CACHE/menu.bin", root);
    file = fopen(path, "rb");
    if (!file)
        return 0;
    ok = !fseek(file, 4 + 512 * 256 * 4, SEEK_SET) && tr5_font_read(&level->font, file);
    fclose(file);
    if (!ok)
        return 0;
    level->root = root;
    snprintf(path, sizeof path, "%s/Source/TR5/PC/DATA/CUTSEQ.BIN", root);
    if (number <= 6 && !tr5_director_init(&level->director, w, path))
        return 0;
    reset_player(level);
    tr5_inventory_start(&level->motion, &level->player, 0);
    return glGetError() == GL_NO_ERROR;
}

static int down(int key) { return (GetAsyncKeyState(key) & 0x8000) != 0; }
static void move_camera(Camera *c, double dt) {
    c->yaw += dt * 90 * (down(VK_RIGHT) - down(VK_LEFT));
    c->pitch = fmax(-89, fmin(89, c->pitch + dt * 90 * (down(VK_UP) - down(VK_DOWN))));
    double step = dt * (down(VK_SHIFT) ? 8. : 2.), angle = c->yaw * radians;
    double forward = step * (down('W') - down('S')), side = step * (down('D') - down('A'));
    c->x += sin(angle) * forward + cos(angle) * side;
    c->z += cos(angle) * forward - sin(angle) * side;
    c->y += step * (down('E') - down('Q'));
}

static void draw_level(const Camera *cam, int width, int height, double fov) {
    glViewport(0, 0, width, height);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    double top = .03 * tan(fov * .5 * radians) * .75, right = top * width / height;
    glFrustum(-right, right, -top, top, .03, 300);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glScalef(-1, 1, 1);
    glRotated(-cam->pitch, 1, 0, 0);
    glRotated(180 - cam->yaw, 0, 1, 0);
    glTranslated(-cam->x, -cam->y, -cam->z);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, .01f);
}

static void clip_audio(Level *level) {
    Tr5Director *d = &level->director;
    if (!d->phase && level->audio) {
        mciSendStringA("close tr5clip", NULL, 0, NULL);
        level->audio = 0;
    }
    if (d->phase != 2 || level->audio || d->clip.frame)
        return;
    const char *name = NULL;
    switch (d->clip.audio) {
    case 96:
        name = "XA13_JOBY3.WAV";
        break;
    case 103:
        name = "XA13_JOBY7.WAV";
        break;
    case 105:
        name = "XA14_JOBY1.WAV";
        break;
    case 110:
        name = "XA14_JOBY6.WAV";
        break;
    case 20:
        name = "XA3_STEALTH2.WAV";
        break;
    case 115:
        name = "XA15_JOBY5.WAV";
        break;
    case 113:
        name = "XA15_JOBY2.WAV";
        break;
    case 98:
        name = "XA13_ANDREA3B.WAV";
        break;
    case 102:
        name = "XA13_ANDREA3.WAV";
        break;
    case 108:
        name = "XA14_ANDREA1.WAV";
        break;
    case 131:
        name = "XA17_ANDREA2.WAV";
        break;
    case 133:
        name = "XA17_ANDREA4.WAV";
        break;
    default:
        return;
    }
    char command[MAX_PATH + 100];
    snprintf(command, sizeof command, "open \"%s/Source/TR5/PC/AUDIO/%s\" type mpegvideo alias tr5clip",
             level->root, name);
    if (!mciSendStringA(command, NULL, 0, NULL)) {
        level->audio = 1;
        mciSendStringA("play tr5clip", NULL, 0, NULL);
    }
}
static void tick_level(Level *level, unsigned input) {
    Tr5Director *d = &level->director;
    if (!d->phase) {
        unsigned gameplay_input = d->locked ? 0 : input;
        const Tr5Point eye = level->chase.pos;
        int32_t *camera = level->motion.objects->creature_camera;
        camera[0] = eye.x;
        camera[1] = eye.y;
        camera[2] = eye.z;
        tr5_objects_tick(&level->motion, &level->player, gameplay_input);
        level->player.selected_inventory = -1;
        if (level->player.inventory_request >= 0)
            tr5_inventory_open(&level->inventory, &level->motion, &level->player);
        tr5_camera_tick(&level->motion, &level->player, &level->chase);
        if (level->skin.hair_count)
            tr5_hair_tick(&level->motion, &level->player, &level->hair);
    }
    tr5_director_tick(d, &level->motion, &level->player, &level->chase, input);
    clip_audio(level);
}

#ifdef TOMB_BUILD_TESTS
#include "../../../tests/tr5/tr5_replay.inc"
#endif

int tr5_level_preview(const char *root, int number, const char *capture) {
    Level level = {0};
    if (!load_level(root, number, &level)) {
        fprintf(stderr, "Cannot load Chronicles level %d from %s\n", number, root);
        release_level(&level);
        return 1;
    }
#ifdef TOMB_BUILD_TESTS
    if (capture && !tr5_test_replay(&level, number)) {
        release_level(&level);
        return 1;
    }
#endif
    Camera camera = level.start;
    LARGE_INTEGER frequency, last, now;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&last);
    int result = 0, free_camera = 0;
    double accumulator = 0;
    unsigned pending = 0;
    int wait_action = 0;
    launcher_window.input = 0;
    while (!launcher_window.quit) {
        MSG msg;
        int change = 0, restart = 0;
        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT ||
                (free_camera && msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE)) {
                launcher_window.quit = 1;
                break;
            }
            if (!level.director.locked && !level.inventory.active && msg.message == WM_KEYDOWN &&
                !(msg.lParam & (1L << 30))) {
                if (!free_camera && msg.wParam == VK_SPACE)
                    pending |= TR5_DRAW;
                if (msg.wParam == 'F') {
                    free_camera = !free_camera;
                    accumulator = 0;
                }
                if (free_camera && msg.wParam == VK_NEXT)
                    change = 1;
                if (free_camera && msg.wParam == VK_PRIOR)
                    change = -1;
                if (!free_camera && msg.wParam == 'R')
                    restart = 1;
            }
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        if (launcher_window.quit)
            break;
        RECT area;
        GetClientRect(launcher_window.window, &area);
        QueryPerformanceCounter(&now);
        double dt = fmin(.25, (double)(now.QuadPart - last.QuadPart) / frequency.QuadPart);
        last = now;
        int suspended =
            !capture && (GetActiveWindow() != launcher_window.window || !area.right || !area.bottom);
        if (level.audio && level.audio_paused != suspended) {
            mciSendStringA(suspended ? "pause tr5clip" : "resume tr5clip", NULL, 0, NULL);
            level.audio_paused = suspended;
        }
        if (suspended) {
            MsgWaitForMultipleObjectsEx(0, NULL, 50, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
            continue;
        }
        if (!capture) {
            unsigned menu = launcher_window.input;
            launcher_window.input = 0;
            if (level.inventory.active) {
                tr5_inventory_input(&level.inventory, &level.motion, &level.player, menu);
                if (!level.inventory.active) {
                    wait_action = 1;
                    accumulator = 0;
                }
            } else if (!level.director.locked && !free_camera && (menu & TOMB_RING_BACK)) {
                tr5_inventory_open(&level.inventory, &level.motion, &level.player);
                accumulator = 0;
                pending = 0;
            }
            int advance = level.motion.objects->finished && !restart && !change && number >= 1 && number <= 6;
            if (advance)
                change = 1;
            if (restart || (change && number + change >= 1 && number + change <= 13)) {
                Level next = {0};
                if (load_level(root, number + change, &next)) {
                    if (advance)
                        tr5_inventory_carry(&next.motion, &next.player, &level.motion, &level.player);
                    release_level(&level);
                    level = next;
                    number += change;
                    wait_action = 0;
                    pending = 0;
                    camera = level.start;
                    accumulator = 0;
                } else {
                    release_level(&next);
                    if (advance) {
                        result = 1;
                        break;
                    }
                }
                continue;
            }
            if (level.inventory.active) {
                accumulator += dt;
                while (accumulator >= 1. / 30) {
                    tr5_inventory_tick(&level.inventory, &level.motion);
                    accumulator -= 1. / 30;
                }
            } else if (free_camera) {
                if (down(VK_HOME))
                    camera = level.start;
                else
                    move_camera(&camera, dt);
            } else {
                accumulator += dt;
                unsigned input = tr5_keyboard();
                while (accumulator >= 1. / 30) {
                    if (wait_action) {
                        wait_action = (input & TR5_ACTION) != 0;
                        input &= ~TR5_ACTION;
                    }
                    tick_level(&level, input | pending);
                    pending = 0;
                    if (level.inventory.active || (level.motion.objects->finished && number <= 6)) {
                        accumulator = 0;
                        break;
                    }
                    accumulator -= 1. / 30;
                }
            }
        }
        if (!free_camera)
            camera = follow(&level.chase);
        if (area.right <= 0 || area.bottom <= 0) {
            result = 1;
            break;
        }
        Tr5Director *d = &level.director;
        double fov = 80;
        if (!free_camera && (d->phase >= 2 || d->flying)) {
            Tr5Camera shot = {0};
            shot.pos = (Tr5Point){d->view[0], d->view[1], d->view[2], 0};
            shot.target = (Tr5Point){d->view[3], d->view[4], d->view[5], 0};
            camera = follow(&shot);
            if (d->view[6] > 0)
                fov = d->view[6] * 360. / 65536.;
        }
        Tr5Sight *sight = &level.motion.objects->sight;
        int scoped = !free_camera && !d->flying && !d->phase && sight->zoom;
        if (scoped) {
            Tr5Camera aim = {.pos = sight->pos, .target = sight->target};
            camera = follow(&aim);
            fov = (2080 - sight->zoom) * 7 * 360. / 65536.;
        }
        draw_level(&camera, area.right, area.bottom, fov);
        for (unsigned i = 0; i < level.scene.room_count; i++)
            level.scene.flipped[i] = (uint8_t)level.motion.objects->flipped[level.world.rooms[i].group];
        for (unsigned j = 0; j < level.scene.breakable_count; j++) {
            struct Tr5Breakable *b = level.scene.breakables + j;
            for (unsigned k = 0; k < level.motion.nstatic; k++) {
                const Tr5Static *s = level.motion.statics + k;
                if ((unsigned)s->source_room == b->room && (unsigned)s->instance == b->instance) {
                    b->hidden = s->broken;
                    break;
                }
            }
        }
        tr5_scene_draw(&level.scene, 0);
        tr5_draw_items(&level.meshes, &level.motion);
        if (d->phase >= 2) {
            tr5_draw_clip(d, &level.meshes);
            if (d->masks[0] && d->clip.actors[0].object == 0)
                tr5_draw_skin_pose(&level.skin, &level.scene, &level.motion, &d->actor, &d->hair,
                                   &level.meshes, d->pose, d->masks[0]);
        } else if (scoped) {
            /* The normal Lara draw refreshes the joints used by enemy targeting. */
            tr5_lara_joint_cache(&level.motion, &level.player, &level.motion.objects->lara_joints);
            glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_POINT_BIT);
            glDisable(GL_DEPTH_TEST);
            glDisable(GL_TEXTURE_2D);
            glDisable(GL_ALPHA_TEST);
            glColor3f(1, 0, 0);
            glPointSize(3);
            glBegin(GL_POINTS);
            glVertex3d(sight->target.x / 1024., -sight->target.y / 1024., sight->target.z / 1024.);
            glEnd();
            glPopAttrib();
        } else if (!d->flying || !(d->records[d->path.first].flags & 0x10))
            tr5_draw_lara(&level.skin, &level.scene, &level.motion, &level.player, &level.hair,
                          &level.meshes);
        tr5_draw_borders(d);
        if (level.inventory.active)
            tr5_inventory_draw(&level.inventory, &level.font, &level.motion, &level.player, &level.meshes,
                               area.right, area.bottom);
        if (capture) {
            result = !window_capture(capture, area.right, area.bottom) || glGetError() != GL_NO_ERROR;
            break;
        }
        SwapBuffers(launcher_window.dc);
        MsgWaitForMultipleObjectsEx(0, NULL, 8, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
    }
    release_level(&level);
    return result;
}
