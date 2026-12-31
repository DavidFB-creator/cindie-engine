/**
 * @file touch_test.c
 * @brief Tests of what the fingers on the screen mean.
 */
#include "base/touch_rules.h"
#include "check.h"
#include <math.h>

/** @brief The stick and the button. */
static void test_pad(void) {
    TouchPad t = {0};
    check(touch_down(&t, 1, 900, 400).press && !t.held, "a finger on the right is the button, at once");
    check(!touch_down(&t, 1, 200, 400).press && t.held, "one on the left is the stick");
    check(touch_down(&t, 2, 1000, 300).press && t.held && t.finger == 1, "and both can be used at the same time");
    check(!touch_down(&t, 3, 300, 300).press && t.finger == 1, "a third one does not take the stick away");
    TouchResult did = touch_move(&t, 1, 206, 402);
    check(t.x == 0 && t.y == 0 && !did.step_x, "a thumb is never quite still, and that is not a move");
    did = touch_move(&t, 1, 280, 400);
    check(t.x > .8f && did.step_x == 1 && !did.step_y, "to the right: it points there, and it is a step");
    did = touch_move(&t, 1, 290, 400);
    check(!did.step_x, "a step is only given once");
    did = touch_move(&t, 1, 700, 400);
    check(fabsf(t.x - 1) < .01f && t.x0 > 590, "if the thumb goes too far, the stick goes with it");
    did = touch_move(&t, 1, 560, 400);
    check(t.x < 0, "so turning round is quick");
    did = touch_move(&t, 1, t.x0, t.y0 - 90);
    check(did.step_y == -1 && !did.step_x, "up is also a step");
    check(!touch_move(&t, 7, 0, 0).step_x, "other fingers do not move it");
    check(!touch_up(&t, 1).press && !t.held && t.x == 0, "lifting it stops, and is not a tap");
    touch_down(&t, 4, 100, 100);
    touch_time(&t, .1f);
    check(touch_up(&t, 4).press, "a quick tap on the left is also the button");
    touch_down(&t, 5, 100, 100);
    touch_time(&t, 1);
    check(!touch_up(&t, 5).press, "but resting the thumb is not");
}

/** @brief The lists. */
static void test_drag(void) {
    TouchDrag d = {0};
    bool off;
    float went = 0;
    touch_drag(&d, true, 500, .016f, &off);
    went += touch_drag(&d, true, 494, .016f, &off);
    check(!off && went == 0, "a tap does not move the list");
    went += touch_drag(&d, true, 480, .016f, &off);
    check(off, "a drag lets go of what was under the finger");
    for (int i = 1; i <= 10; i++) {
        went += touch_drag(&d, true, 480 - 20.f * (float)i, .016f, &off);
    }
    check(fabsf(went - 200) < 1 && !off, "the list goes with the finger, and it is only let go once");
    float after = 0;
    for (int i = 0; i < 200; i++) {
        after += touch_drag(&d, false, 0, .016f, &off);
    }
    check(after > 100 && after < 400, "it goes on for a while when it is let go");
    check(touch_drag(&d, false, 0, .016f, &off) == 0, "and then it stops");
    touch_drag(&d, true, 300, .016f, &off);
    check(d.speed == 0, "a finger on it stops it at once");
}

int main(void) {
    test_pad();
    test_drag();
    return bad > 0;
}
