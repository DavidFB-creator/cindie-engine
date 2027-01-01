# Kinds of fights, of groups and of bosses

What big games do, said so that it fits in a small one. How one enemy works is in the skill; here, how many of them are put together.

## Kinds of fights

| | How it goes | Take it if | Not if |
|---|---|---|---|
| **all at sight** (*DOOM*) | an open place, and nobody hides | moving is quick | moving is slow |
| **your ambush** (*BioShock*) | the giant walks by; you choose where and when | there are traps | there is only one good way |
| **the house** (*The Last of Us*) | five people with habits, and you with three bullets | being seen is not the end | failing starts it again |
| **from above** (*Batman*) | you hunt them one by one, and they are afraid | you want to give power | fifteen times the same |
| **the crowd** (*Left 4 Dead*) | 3 of 4 come from where you have already been | one goes forward | it is not heard coming |
| **sets of three or four** (*Mega Man 2*) | the same one, harder and harder, and **the last one easy** | levels with enemies | |
| **the one with a name** | a rival who has habits, and remembers | it comes back | it is met once |
| **the one that is not killed** (*Alien: Isolation*) | it is avoided | a short game | twenty hours |
| **the one who stands still** | it bothers, and it is better not to wake it up | tension without a fight | |

## When they are a group

**It gets harder with how many attack at once,** or with what they are asked to do, and not with more life: it is what *DOOM* and *God of War* do.

| | How it goes | Take it if |
|---|---|---|
| **turns to attack** | asked for, used, given back | more than three enemies |
| **a turn that is stolen** | whoever is better placed takes it from one that has not warned yet | the hero runs a lot |
| **a turn that is kept** | if it is interrupted, it keeps it for 1 s | interrupting has to be worth it |
| **jobs, with places** (*The Last of Us*) | one looks, one goes round, two come, one watches | noise, and hiding |
| **one shoots, the rest move** (*F.E.A.R.*) | nobody changes place without cover | there are bullets |
| **the sentence that explains it** (*F.E.A.R.*) | they shout what they are about to do, after deciding it. Going from one wall to another looks like a plan | always, also in a balloon |
| **two heads** (*Alien: Isolation*) | one knows where you are and gives hints; the other one looks for you | only one is after you |
| **they tell the others** | those that are near, with when it was | hiding |

Without a turn, it waits in a ring of 220 units, goes sideways, and pretends. Dead or dazed, it gives it back **always**.

## Who decides when it is quiet

*Left 4 Dead* changes **how often**, and not how hard: good players and bad ones fight the same things, at another pace.

```
tension += damage / all the life;   += .05 when somebody falls near;   -= dt / 12 if nobody attacks
RISE    one each 2 to 4 s             until tension > .7
STAY    the same, 4 s
FADE    nobody new                    until tension < .4
REST    nobody, 12 to 20 s, something useful and another music     then RISE
bosses: apart, from a pack of {one, another, none}, never the same one twice
```

There it rests for 30 to 45 s, in games of an hour. Chance decides **when and where** something comes, and never what it does once it is seen.

## Aim that warms up

A shot that could not be expected is not fair. In *Uncharted 2* they hit nothing at first, and reach their usual aim 3.5 s after seeing you; running makes it 0.9, and rolling 0.5. In *BioShock* the first bullet always misses. Those that miss go near, and are seen.

## Being found out, little by little

```
seen = light (0 to 1) x zone (near 1, far .5) x (still .6, walking 1)
doubt += seen x dt;   -= dt / 6 if it does not see
under .3 calm | .3 stops and looks | .6 goes to where it was | 1 alarm.   Each change, a sentence and a pose; and back through all of them
```

## Kinds of bosses

| | How it goes | Numbers | For |
|---|---|---|---|
| **only its pattern** (*Punch-Out!!*) | look, dodge, answer | 3 or 4 warnings | one screen |
| **three blows, and it changes** | each time around, harder | 3 | platforms |
| **one weapon undoes it** (*Mega Man 2*) | the rest scratch it | 1, 2 or 7 of 28 | any order |
| **your mirror** | it moves like you | it fails 1 of 5 on purpose | fights |
| **a machine in parts** | break one, and that attack is gone | 3 parts | a big drawing that hardly moves |
| **the race** | who gets there first | 30 to 60 s | moving is what you do best |
| **all that has been learnt** | without warning | each 4 levels | rhythm, small games |
| **none** | sometimes there is nobody, and waiting was the fright | 1 of 3 | playing again |
| **another person** | the boss is a friend | 2.5 times the life | a sofa |

## Check it

One that stands still has to lose. One that covers itself each 3 s nearly always wins. Never more attacking than turns. None begun out of the screen. No rest of less than what was decided.

From: [the director of Left 4 Dead](https://cdn.fastly.steamstatic.com/apps/valve/2009/ai_systems_of_l4d_mike_booth.pdf), by who made it; [DOOM](https://www.gamedeveloper.com/design/cyber-demons-the-ai-of-doom-2016-), [Uncharted 2](https://gamedeveloper.com/design/the-secrets-of-enemy-ai-in-i-uncharted-2-i-), [The Last of Us](https://gamedeveloper.com/design/endure-and-survive-the-ai-of-the-last-of-us), [Alien: Isolation](https://www.gamedeveloper.com/design/the-perfect-organism-the-ai-of-alien-isolation), [F.E.A.R.](https://pages.cs.wisc.edu/~dyer/cs540/handouts/gdc2006_orkin_jeff_fear.pdf) and [Thief](https://www.gamedeveloper.com/programming/building-an-ai-sensory-system-examining-the-design-of-i-thief-the-dark-project-i-), some of them read in summaries. Numbers without the name of a game are ours, to start from, and nobody has tried them yet.
