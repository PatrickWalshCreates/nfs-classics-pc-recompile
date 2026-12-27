/* SPDX-License-Identifier: GPL-3.0-or-later
 * NFS4 (High Stakes): the chase and far chase cameras without the shake of the car's body, for the picture only.
 *
 * The game hangs these cameras on the car: each step 0x43e7d0 turns an offset by the car's whole matrix (car +0x34) and
 * adds the car's position, and each picture 0x43bb50 aims the view from there. So every bounce of the suspension moves
 * and tilts the view, and with a steady car the tilt still alternates between two rates. NFS III's chase camera does not.
 *
 * Here the view of a picture (D_VIEW) is set just before the world's matrices are derived from it (the hook on
 * A_VIEW_CAMERA, fps60.c): the tilt and the camera's height over the car follow the game's values with a delay of about
 * 8 steps (1/8 s), the heading is the mean of two steps. The view gets the game's values back after the picture. The
 * steps, the cars and the game's camera records (D_CAMERAS) are only read, so the simulation is the same.
 * At 60 and 120 fps (fps60.c) the smoothed view of each tick is what is recorded and blended.
 *
 * Every other camera (bumper, cockpit, the fly-in, replays' trackside, helicopter) is left alone; the one the game
 * uses to fly from one view to the next (0x13) starts from the smoothed view, the difference fades out.
 *
 * Tests: NFSPC_STEADY=0|1 (over the settings row). */
#include "../../runtime/win32/win32.h"
#include "../../runtime/host/host.h"
#include "addr.h"
#include "steady.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum {
    CAM_FAR = 3, CAM_CHASE = 6, CAM_MOVE = 0x13,             /* camera record +0: its kind */
    CAM_CAR = 4, CAM_AIMS = 0xe4,                            /* the car it follows; aimed at it by 0x43bb50 */
    VIEW_PLAYER = 4, V_POS = 8, V_ROT = 0x14, V_TRANS = 0x38, V_ROTT = 0x44, VIEW_LEN = 0x68,
    MAX_STEPS = 16                                           /* more between two pictures: start afresh */
};
#define FOLLOW 0.12f             /* of the difference, each step */
#define FADE   0.88f             /* of the offset kept each step, in the flight to another view */

typedef struct {
    int have;
    uint32_t step, car;
    float pitch, height, yaw;    /* the game's, at the last step */
    float dp, dh, dy;            /* the smoothed view's difference from them */
} Steady;
static Steady st[2];
static volatile int want = 1;

static struct { int used; uint8_t was[VIEW_LEN], set[VIEW_LEN]; } put;

static float wrap(float a) {
    while (a > 3.14159265f) a -= 6.28318531f;
    while (a < -3.14159265f) a += 6.28318531f;
    return a;
}
static float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
static int in_data(uint32_t a, uint32_t n) { return (a >= D_DATA_LO && a + n <= D_DATA_HI) || (a >= 0x20000000u && a + n <= x86_mem_top()); }

void nfs4_steady_begin(void) { put.used = 0; }

void nfs4_steady_view(void) {
    uint32_t kind = rd32(D_VIEW), player = rd32(D_VIEW + VIEW_PLAYER);
    if (kind != 0 || player > 1 || put.used) return;         /* the main view of a player, not the mirror */
    Steady *s = &st[player];
    uint32_t cam = rd32(D_CAMERAS + 8 + 4 * player);          /* as 0x43c260: this one first when it is set */
    if (!cam) cam = rd32(D_CAMERAS + 4 * player);
    if (!want || !cam || !in_data(cam, 0x100)) { s->have = 0; return; }
    uint32_t type = rd32(cam), car = rd32(cam + CAM_CAR), step = rd32(D_STEPS_RUN);
    int chase = (type == CAM_CHASE || type == CAM_FAR) && rd32(cam + CAM_AIMS);
    if ((!chase && !(type == CAM_MOVE && s->have)) || !car || !in_data(car, 0x100)) { s->have = 0; return; }

    float pos[3], rot[9], at[3];
    memcpy(pos, M + D_VIEW + V_POS, sizeof pos);
    memcpy(rot, M + D_VIEW + V_ROT, sizeof rot);
    memcpy(at, M + car + 8, sizeof at);
    float up = clampf(rot[7], -1, 1);
    if (!(fabsf(up) < 0.95f)) { s->have = 0; return; }       /* straight up or down (or not a number) has no heading */
    float pitch = asinf(up), yaw = atan2f(rot[6], rot[8]), height = pos[1] - at[1];

    int n = s->have ? (int)(step - s->step) : -1;
    if (n < 0 || n > MAX_STEPS || s->car != car || fabsf(wrap(yaw - s->yaw)) > 0.5f ||
        fabsf(pitch - s->pitch) > 0.35f || fabsf(height - s->height) > 1.5f) {   /* new, a cut, a look to the side */
        s->dp = s->dh = s->dy = 0;
        s->have = 1;
    } else if (n > 0) {
        float keep = powf(chase ? 1 - FOLLOW : FADE, (float)n);
        if (chase) {
            /* smoothed += (the game's - smoothed) * (1 - keep), written for the difference */
            s->dp = (s->pitch + s->dp - pitch) * keep;
            s->dh = (s->height + s->dh - height) * keep;
            s->dy = -wrap(yaw - s->yaw) / 2;
        } else {
            s->dp *= keep; s->dh *= keep; s->dy *= keep;
        }
        s->dh = clampf(s->dh, -0.15f, 0.3f);                 /* near the game's height: not into the ground or a roof */
    }
    s->pitch = pitch; s->height = height; s->yaw = yaw;
    s->step = step; s->car = car;
    if (s->dp == 0 && s->dh == 0 && s->dy == 0) return;

    /* the view from the new angles: rows right, up, forward; no roll (the game's chase views have none) */
    float p = pitch + s->dp, y = yaw + s->dy, cp = cosf(p), sp = sinf(p), cy = cosf(y), sy = sinf(y);
    float r[9] = { cy, 0, -sy, -sp * sy, cp, -sp * cy, cp * sy, sp, cp * cy }, rt[9], tr[3];
    pos[1] += s->dh;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) rt[3 * j + i] = r[3 * i + j];
        tr[i] = -(r[3 * i] * pos[0] + r[3 * i + 1] * pos[1] + r[3 * i + 2] * pos[2]);
    }
    uint8_t *v = M + D_VIEW;
    memcpy(put.was, v, VIEW_LEN);
    memcpy(v + V_POS, pos, sizeof pos);
    memcpy(v + V_ROT, r, sizeof r);
    memcpy(v + V_TRANS, tr, sizeof tr);
    memcpy(v + V_ROTT, rt, sizeof rt);
    memcpy(put.set, v, VIEW_LEN);
    put.used = 1;
}

/* the game's own view back, unless the game has set a new one since */
void nfs4_steady_end(void) {
    if (put.used && !memcmp(M + D_VIEW, put.set, VIEW_LEN)) memcpy(M + D_VIEW, put.was, VIEW_LEN);
    put.used = 0;
}

static const char *const cam_choices[] = { "Steady", "Original" };
static const char *const cam_values[] = { "steady", "original" };
static void apply_cam(int choice, int at_start) {
    if (at_start && getenv("NFSPC_STEADY")) return;
    want = choice != 1;
}

void nfs4_steady_setup(void) {
    const char *e = getenv("NFSPC_STEADY");
    if (e) want = atoi(e) != 0;
    static const OverlayOption row = {
        .page = "Graphics", .label = "Chase camera",
        .help = "Steady: the chase and far chase cameras no longer shake with the car's body. "
                "Original: as in 1999. The car drives the same with both.",
        .where = "Races, in the chase and far chase views.",
        .choices = cam_choices, .n = 2, .def = 0, .key = "chase_camera", .values = cam_values, .apply = apply_cam
    };
    host_add_option(&row);
}
