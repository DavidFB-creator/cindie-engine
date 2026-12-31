# All at the same time

`modules/online/together.h` is for when all has to be the same for all: a fight, two heroes who push each other, an army. Only what each one presses is sent, and each computer works out the rest.

## It has to be exact

The same steps with the same things pressed have to give the same, bit by bit. So, in the rules:

- Always the same step, `1 / 60.f`, and never `input.dt`, `input.time` or the size of the screen.
- Chance from `rules/chance.h`, with a seed that the host sends to all.
- Go through things in the same order. Nothing that depends on where something is in memory.
- The same program for all. Between Windows and Linux, or with another compiler, numbers with decimals can come out different: keep places in whole numbers if you want to join them.
- Particles, shaking and sounds are not rules: they can be different.

## The code

```c
#include "online/together.h"

// the host sends the seed, who is there and how late, for sure; when it arrives, all of them start
Together *match = together_new(4, here, online_me(online), sizeof(Uint8), late);

// in every picture, with the time that has gone by
for (rest += input.dt; rest >= STEP; rest -= STEP) {
    Uint8 mine = what_is_pressed(), all[4];
    if (together_step(match, &mine, all)) {
        play_step(all);                          // the rules, with what each one presses
        together_sum(match, sum_of_the_game());  // for example, all the places and the lives mixed in a number
    }
    Uint8 packet[TOGETHER_PACKET];
    int size = together_write(match, packet, sizeof packet);
    online_send(online, ONLINE_ALL, packet, size, false);
}
```

- Put a number of your own in front of the packet, to tell it from your other messages.
- `late` is how many steps are waited before using what is pressed: the longest `ping` in steps, divided by two, and 2 more. With 60 ms, 4. From 8 it begins to be noticed.
- If `together_step()` gives false, somebody is missing: draw the same as before, and after half a second say whom you are waiting for, with `together_waits_for()`.
- If `together_agrees()` gives false, stop and say it. It is a mistake in your rules: play with a bot twice, and compare the sums.
- When one leaves, the host calls `together_leave()`, sends what it writes for sure, and the others give it to `together_left()`.

It waits; it does not guess what the others will press and go back. For fights at great distances that would be better, and it is not here yet.
