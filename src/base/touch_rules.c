/**
 * @file touch_rules.c
 * @brief See touch_rules.h.
 */
#include "base/touch_rules.h"
#include <math.h>

/** @brief A finger goes down. */
TouchResult touch_down(TouchPad *t, long long finger, float x, float y) {
    if (x >= TOUCH_BUTTON_X) {
        return (TouchResult){.press = true};
    }
    if (!t->held) {
        *t = (TouchPad){.held = true, .finger = finger, .x0 = x, .y0 = y};
    }
    return (TouchResult){0};
}

/** @brief A finger moves. If it goes too far the stick follows it, so that turning round is always quick. */
TouchResult touch_move(TouchPad *t, long long finger, float x, float y) {
    TouchResult did = {0};
    if (!t->held || finger != t->finger) {
        return did;
    }
    float dx = x - t->x0, dy = y - t->y0, far = hypotf(dx, dy);
    t->moved = t->moved || far > TOUCH_STILL;
    if (far > TOUCH_REACH) {
        float extra = 1 - TOUCH_REACH / far;
        t->x0 += dx * extra;
        t->y0 += dy * extra;
        dx *= 1 - extra;
        dy *= 1 - extra;
        far = TOUCH_REACH;
    }
    bool still = !t->moved || far < TOUCH_STILL * .5f;
    t->x = still ? 0 : dx / TOUCH_REACH;
    t->y = still ? 0 : dy / TOUCH_REACH;
    float ax = fabsf(t->x), ay = fabsf(t->y), most = ax > ay ? ax : ay;
    if (most < .35f) {
        t->way = 0; // back in the middle: the next step can be the same one
    } else if (most > .6f) {
        int way = ax > ay ? (t->x < 0 ? 1 : 2) : (t->y < 0 ? 3 : 4);
        if (way != t->way) {
            t->way = way;
            did.step_x = way == 1 ? -1 : way == 2;
            did.step_y = way == 3 ? -1 : way == 4;
        }
    }
    return did;
}

/** @brief A finger is lifted: the stick goes back to the middle. */
TouchResult touch_up(TouchPad *t, long long finger) {
    if (!t->held || finger != t->finger) {
        return (TouchResult){0};
    }
    bool tap = !t->moved && t->t < TOUCH_TAP_S;
    *t = (TouchPad){0};
    return (TouchResult){.press = tap};
}

/** @brief Time goes by. */
void touch_time(TouchPad *t, float dt) {
    t->t += dt;
}

/** @brief Drags a list. */
float touch_drag(TouchDrag *d, bool down, float y, float dt, bool *let_go) {
    *let_go = false;
    if (!down) {
        d->held = d->pulled = false;
        d->speed *= expf(-4.5f * dt); // it goes on for a while, slower and slower
        if (fabsf(d->speed) < 12) {
            d->speed = 0;
        }
        return d->speed * dt;
    }
    if (!d->held) {
        *d = (TouchDrag){.held = true, .from = y, .last = y};
        return 0;
    }
    if (!d->pulled && fabsf(y - d->from) > TOUCH_STILL) {
        d->pulled = *let_go = true;
        d->last = y;
        return 0;
    }
    float go = d->pulled ? d->last - y : 0;
    d->last = y;
    if (dt > 0) {
        d->speed += (go / dt - d->speed) * (1 - expf(-18 * dt));
    }
    return go;
}
