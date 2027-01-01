/**
 * @file rules.c
 * @brief The rules of Siesta.
 */
#include "rules.h"
#include "base/random.h"
#include <string.h>

Siesta now;
void (*rules_tell)(Did what, Vec2 where, int which, int more);

const Step STEPS[GUARDS][4] = {
    [GRANNY] = {{70, 150, 26, 1.25f}, {65, 160, 38, 1.15f}, {120, 250, 115, 2.1f}, {120, 180, 42, 1.5f}},
    [FAN] = {{55, 138, .4f, 0}, {50, 150, .5f, 0}, {95, 168, .64f, 0}, {95, 160, .45f, 5}},
    [SPRINKLER] = {{85, 132, 12, .8f}, {75, 142, 20, .75f}, {125, 175, 52, .45f}, {125, 160, 31, .8f}},
    [CHAIRS] = {{60, 130, 3.6f, 6.5f}, {50, 140, 4.6f, 6}, {90, 150, 5.6f, 6}, {90, 150, 4.6f, 5}},
};
const NoiseKind NOISE_KINDS[NOISES] = {
    [KID] = {42, 44, 4, 6, false, true},
    [POT] = {60, 40, 6, 9, false, true},
    [MOSQUITO] = {18, 68, 4, 5, true, false},
    [SCOOTER] = {92, 80, 8, 11, false, false},
    [MELONS] = {560, 26, 20, 28, false, false},
    [GRINDER] = {85, 36, 7, 12, false, true},
    [MUSICIAN] = {520, 23, 13, 18, false, false},
};
const Vec2 SPOTS[PLACES] = {{150, 380}, {360, 300}, {352, 500}, {124, 572}, {566, 690}, {770, 690}, {956, 548},
    {956, 384}, {1168, 410}, {1030, 196}};
const Vec2 BED = {660, 440};

/** @brief Who comes in a wave. */
typedef struct {
    const char
        *who; ///< a letter for each, in order: small ones from the left, big ones from the right, and a dot is a wait
    float apart; ///< seconds from one to the next
} Wave;

/** @brief All of them, written by hand: one of a single kind asks a question, and the next one is the exam. */
static const Wave WAVE[WAVES] = {
    ///< all of them
    {"kkkk", 1.6f},
    {"KKKKKK", 1.1f},
    {"mmm..MMMM", .9f},
    {"kkkkkkKKKKKK", .6f},
    {"pp..PP..kkkKKK", 1.0f},
    {"sss..SSS..kkkk", 1.1f},
    {"kkkkkkkkKKKKKKKKkkkkkkkkKKKKKKKK", .33f},
    {"v..kkkk..mmMMmm", 1.1f},
    {"gkkkpp..GKKKPP", .9f},
    {"ssSSmmMMssSSmm", .8f},
    {"v...V...ppPPgkkkKKK", .9f},
    {"BBBBB......kkkKKK..ssSS..mmMM..ppPP", .85f},
};

/** @brief The two streets, as points. */
static Vec2 way[2][WAY_POINTS];
/** @brief How many points each one has. */
static int way_count[2];
/** @brief How far along each point is. */
static float way_far[2][WAY_POINTS];

static void happened(Did what, Vec2 where, int which, int more);

/** @brief A curve, as points. It gives how many, without the last one, which is the first of the next curve. */
static int bend(Vec2 *out, Vec2 a, Vec2 b, Vec2 c, Vec2 d, int count) {
    for (int i = 0; i <= count; i++) {
        float t = (float)i / (float)count, u = 1 - t;
        out[i] = (Vec2){u * u * u * a.x + 3 * u * u * t * b.x + 3 * u * t * t * c.x + t * t * t * d.x,
            u * u * u * a.y + 3 * u * u * t * b.y + 3 * u * t * t * c.y + t * t * t * d.y};
    }
    return count;
}

/** @brief The streets, which are some curves one after another. */
static void find_ways(void) {
    int n = bend(way[0], (Vec2){-70, 250}, (Vec2){170, 190}, (Vec2){330, 250}, (Vec2){250, 390}, 24);
    n += bend(way[0] + n, (Vec2){250, 390}, (Vec2){190, 510}, (Vec2){250, 640}, (Vec2){450, 615}, 24);
    way_count[0] = n + bend(way[0] + n, (Vec2){450, 615}, (Vec2){590, 598}, (Vec2){640, 590}, (Vec2){660, 505}, 18) + 1;
    n = bend(way[1], (Vec2){1350, 300}, (Vec2){1130, 220}, (Vec2){990, 290}, (Vec2){1060, 410}, 24);
    n += bend(way[1] + n, (Vec2){1060, 410}, (Vec2){1130, 530}, (Vec2){1060, 650}, (Vec2){870, 620}, 24);
    way_count[1] = n + bend(way[1] + n, (Vec2){870, 620}, (Vec2){730, 598}, (Vec2){668, 590}, (Vec2){660, 505}, 18) + 1;
    for (int w = 0; w < 2; w++) {
        for (int i = 1; i < way_count[w]; i++) {
            way_far[w][i] = way_far[w][i - 1] + distance(way[w][i - 1], way[w][i]);
        }
    }
}

float way_length(int w) {
    if (!way_count[0]) {
        find_ways();
    }
    return way_far[w][way_count[w] - 1];
}

Vec2 way_at(int w, float far) {
    far = SDL_clamp(far, 0, way_length(w));
    int i = 1;
    while (i + 1 < way_count[w] && way_far[w][i] < far) {
        i++;
    }
    float long_ = way_far[w][i] - way_far[w][i - 1], part = long_ > 0 ? (far - way_far[w][i - 1]) / long_ : 0;
    return (Vec2){way[w][i - 1].x + (way[w][i].x - way[w][i - 1].x) * part,
        way[w][i - 1].y + (way[w][i].y - way[w][i - 1].y) * part};
}

float way_nearest(Vec2 from, int *which, float *off) {
    float best = 1e9f, far = 0;
    for (int w = 0; w < 2; w++) {
        for (float d = 20; d < way_length(w); d += 12) {
            float away = distance(from, way_at(w, d));
            if (away < best) {
                best = away;
                far = d;
                *which = w;
            }
        }
    }
    if (off) {
        *off = best;
    }
    return far;
}

/** @brief Tells it to whoever wants to know. */
static void happened(Did what, Vec2 where, int which, int more) {
    if (rules_tell) {
        rules_tell(what, where, which, more);
    }
}

/** @brief Who each letter of a wave is. */
static Noise noise_of(char c) {
    switch (c | 32) {
        case 'p':
            return POT;
        case 'm':
            return MOSQUITO;
        case 's':
            return SCOOTER;
        case 'v':
            return MELONS;
        case 'g':
            return GRINDER;
        case 'b':
            return MUSICIAN;
        default:
            return KID;
    }
}

int wave_size(int wave) {
    return wave < WAVES ? (int)strlen(WAVE[wave].who) : 0;
}

int wave_count(int wave, Noise kind, int w) {
    int count = 0;
    for (int i = 0; i < wave_size(wave); i++) {
        char c = WAVE[wave].who[i];
        count += c != '.' && noise_of(c) == kind && (w < 0 || (c < 'a') == w);
    }
    return count;
}

void siesta_begin(void) {
    way_length(0);
    now = (Siesta){.stage = ON_PLAY, .coins = 220, .sleep = 100, .until_next = -1, .since_woken = 99};
}

/** @brief The next one of a wave comes out. */
static void come_out(char c, int which) {
    if (c == '.') {
        return;
    }
    Noise kind = noise_of(c);
    for (int i = 0; i < MOST; i++) {
        if (now.noises[i].here) {
            continue;
        }
        float health = NOISE_KINDS[kind].health * (kind == MUSICIAN ? 1 : 1 + .09f * (float)(now.wave - 1));
        now.noises[i] = (Someone){.here = true,
            .kind = kind,
            .way = c < 'a',
            .which = which,
            .health = health,
            .full = health,
            .potted = kind == POT,
            .slow = 1,
            .hit = 9,
            .wet = 9,
            .side = kind == MELONS     ? 0
                    : kind == MUSICIAN ? (which % 2 ? 15.f : -15.f)
                                       : (float)(which * 7 % 3 - 1) * 17};
        Someone *s = &now.noises[i];
        s->at =
            kind == MOSQUITO ? (Vec2){c < 'a' ? -50.f : 1330.f, 300 + (float)(which * 5 % 4) * 60} : way_at(s->way, 0);
        return;
    }
}

/** @brief The game ends like this. */
static void end_with(Stage how) {
    now.stage = how;
    now.since_stage = 0;
    now.stars = how == ON_WOKEN ? 0 : now.sleep >= 85 ? 3 : now.sleep >= 50 ? 2 : 1;
    happened(DID_END, BED, how, now.stars);
}

/** @brief Has everybody of this wave come out? */
static bool all_out(void) {
    return now.wave == 0 || now.out >= wave_size(now.wave - 1);
}

/** @brief Is there nobody left? */
static bool quiet(void) {
    for (int i = 0; i < MOST; i++) {
        if (now.noises[i].here) {
            return false;
        }
    }
    return all_out();
}

bool siesta_can_call(void) {
    return now.stage == ON_PLAY && now.wave < WAVES && all_out();
}

/** @brief The next wave begins, and what had been agreed is paid. */
static void start_wave(void) {
    now.coins += now.wave ? 30 + 4 * now.wave : 0;
    now.wave++;
    now.out = 0;
    now.since_out = 9;
    now.until_next = -1;
    happened(DID_WAVE, BED, now.wave, 0);
}

void siesta_call(void) {
    if (!siesta_can_call()) {
        return;
    }
    if (now.until_next > 0) { // a coin for each second, and the helps are ready that much sooner
        now.coins += (int)now.until_next;
        now.cat_in = SDL_max(now.cat_in - now.until_next, 0);
        now.bells_in = SDL_max(now.bells_in - now.until_next, 0);
    }
    start_wave();
}

bool siesta_build(int place, Guard kind) {
    Place *p = &now.places[place];
    if (p->here || now.coins < STEPS[kind][0].price) {
        return false;
    }
    now.coins -= STEPS[kind][0].price;
    *p = (Place){.here = true, .kind = kind, .since = 9, .spent = STEPS[kind][0].price};
    p->far = way_nearest(SPOTS[place], &p->way, NULL);
    return true;
}

int siesta_cost(int place, int trade) {
    const Place *p = &now.places[place];
    return !p->here || p->step >= 2 ? 0 : p->step == 0 ? STEPS[p->kind][1].price : STEPS[p->kind][1 + trade].price;
}

bool siesta_improve(int place, int trade) {
    Place *p = &now.places[place];
    int cost = siesta_cost(place, trade);
    if (!cost || now.coins < cost) {
        return false;
    }
    now.coins -= cost;
    p->spent += cost;
    p->step = p->step == 0 ? 1 : 1 + trade;
    p->born = 0;
    return true;
}

int siesta_back(int place) {
    return now.wave == 0 ? now.places[place].spent : now.places[place].spent * 7 / 10;
}

void siesta_sell(int place) {
    now.coins += siesta_back(place);
    now.places[place] = (Place){0};
}

bool siesta_cat(Vec2 where) {
    if (now.stage != ON_PLAY || now.cat_in > 0) {
        return false;
    }
    int w = 0;
    float far = way_nearest(where, &w, NULL);
    for (int i = 0; i < MOST_CATS; i++) {
        if (!now.cats[i].here) {
            now.cats[i] = (Cat){.here = true, .at = way_at(w, far), .strokes = 4};
            now.cat_in = CAT_RESTS_S;
            happened(DID_CAT, now.cats[i].at, 0, 0);
            return true;
        }
    }
    return false;
}

bool siesta_bells(void) {
    if (now.stage != ON_PLAY || now.bells_in > 0) {
        return false;
    }
    now.bells_in = BELLS_REST_S;
    now.bells = 4;
    happened(DID_BELLS, BED, 0, 0);
    return true;
}

/** @brief Somebody has been made quiet. */
static void gone(int which) {
    Someone *s = &now.noises[which];
    s->here = false;
    now.stopped++;
    now.coins += NOISE_KINDS[s->kind].coins;
    happened(DID_STOP, s->at, which, s->kind);
}

bool siesta_melon(int which) {
    Someone *s = &now.noises[which];
    if (!s->here || s->kind != MELONS || now.coins < MELON_PRICE) {
        return false;
    }
    now.coins -= MELON_PRICE;
    s->here = false;
    now.stopped++;
    happened(DID_BUY, s->at, which, MELONS);
    return true;
}

bool siesta_cool(void) {
    if (now.stage != ON_PLAY || now.coins < COOL_PRICE) {
        return false;
    }
    now.coins -= COOL_PRICE;
    end_with(ON_COOL);
    return true;
}

/** @brief Something hits somebody. Water runs off the pots, and does not touch the mosquitoes. */
static void hurt(int which, float damage, bool water) {
    Someone *s = &now.noises[which];
    if (!s->here || (water && s->kind == MOSQUITO)) {
        return;
    }
    if (s->potted) {
        if (water || damage < 20) { // it runs off the pot
            damage *= .25f;
        } else { // a slipper takes it off
            s->potted = false;
            s->hit = 0;
            happened(DID_POT, s->at, which, 0);
            return;
        }
    }
    damage *= s->held > 0 && s->cold > 0 ? 1.5f : 1;
    damage *= water && s->kind == SCOOTER ? 1.5f : 1;
    s->health -= damage;
    s->hit = 0;
    if (s->health <= 0) {
        gone(which);
    } else {
        happened(DID_HIT, s->at, which, s->kind);
    }
}

/** @brief How much is left until the bed. */
static float left_of(const Someone *s) {
    return s->kind == MOSQUITO ? distance(s->at, BED) : way_length(s->way) - s->far;
}

/** @brief Of those that can be reached, the one that is nearest to the bed. */
static int first_near(Vec2 from, float reach, bool with_water) {
    int best = -1;
    float nearest = 1e9f;
    for (int i = 0; i < MOST; i++) {
        const Someone *s = &now.noises[i];
        if (s->here && s->at.x > -20 && s->at.x < 1300 && !(with_water && s->kind == MOSQUITO) &&
            distance(from, s->at) < reach && left_of(s) < nearest) {
            nearest = left_of(s);
            best = i;
        }
    }
    return best;
}

/** @brief A granny throws. */
static void throw_slipper(const Place *p, Vec2 from, int who) {
    for (int i = 0; i < MOST_SLIPPERS; i++) {
        Slipper *s = &now.slippers[i];
        if (s->here) {
            continue;
        }
        Vec2 at = {from.x, from.y - 62}, to = now.noises[who].at;
        *s = (Slipper){
            .here = true, .at = at, .from = at, .goes_to = who, .step = p->step, .damage = STEPS[GRANNY][p->step].does};
        float x = to.x - at.x, y = to.y - 16 - at.y, long_ = SDL_max(SDL_sqrtf(x * x + y * y), 1);
        s->to = (Vec2){at.x + x / long_ * 250, at.y + y / long_ * 250};
        return;
    }
}

/** @brief The neighbours stop those who walk by. */
static void chat(int place, Place *p, const Step *step) {
    Vec2 where = way_at(p->way, p->far);
    int most = p->step == 2 ? 6 : 3, stopped = 0;
    for (int i = 0; i < MOST && stopped < most; i++) {
        Someone *s = &now.noises[i];
        if (s->here && NOISE_KINDS[s->kind].walks && s->chatted <= 0 && s->held <= 0 && distance(s->at, where) < 44) {
            s->held = step->does;
            s->chatted = step->does + 9;
            s->potted = false; // "take that off, child"
            s->cold = p->step == 2 ? step->does : 0;
            now.coins += p->step == 3 ? 2 : 0;
            stopped++;
        }
    }
    if (stopped) {
        p->since = 0;
        happened(DID_CHAT, where, place, stopped);
    }
}

/** @brief How much slower they are for being too many: grannies gossip with each other, and the water has less force. */
float siesta_crowd(Guard kind) {
    int count = 0;
    for (int i = 0; i < PLACES; i++) {
        count += now.places[i].here && now.places[i].kind == kind;
    }
    return kind == GRANNY || kind == SPRINKLER ? 1 + .2f * (float)SDL_max(count - 2, 0) : 1;
}

/** @brief What a guard does in this time. */
static void guard_step(int place, float dt) {
    Place *p = &now.places[place];
    const Step *step = &STEPS[p->kind][p->step];
    Vec2 from = SPOTS[place];
    p->since += dt;
    p->born += dt;
    if (p->kind == FAN) {
        int who = first_near(from, step->reach, false);
        p->aim = who >= 0 ? SDL_atan2f(now.noises[who].at.y - from.y, now.noises[who].at.x - from.x) : p->aim;
        bool gust = p->step == 3 && who >= 0 && p->since > step->rests;
        for (int i = 0; i < MOST; i++) {
            Someone *s = &now.noises[i];
            if (!s->here || distance(from, s->at) > step->reach) {
                continue;
            }
            s->slow = SDL_min(s->slow, 1 - step->does * (s->kind == MUSICIAN || s->kind == MELONS ? .6f : 1));
            if (gust) {
                s->pushed = s->kind == MELONS || s->kind == MUSICIAN ? .15f : .55f;
                s->potted = false;
            }
        }
        if (gust) {
            p->since = 0;
            happened(DID_GUST, from, place, 0);
        }
        return;
    }
    if (p->since < step->rests * siesta_crowd(p->kind)) {
        return;
    }
    if (p->kind == CHAIRS) {
        chat(place, p, step);
        return;
    }
    int who = first_near(from, step->reach, p->kind == SPRINKLER);
    if (who < 0) {
        return;
    }
    p->since = 0;
    p->aim = SDL_atan2f(now.noises[who].at.y - from.y, now.noises[who].at.x - from.x);
    if (p->kind == GRANNY) {
        throw_slipper(p, from, who);
        happened(DID_THROW, from, place, who);
        return;
    }
    happened(DID_WET, from, place, who);
    if (p->step == 2) { // the hose: all on one, and the pot is no use
        now.noises[who].potted = false;
        now.noises[who].wet = 0;
        hurt(who, step->does, true);
        return;
    }
    for (int i = 0; i < MOST; i++) {
        if (now.noises[i].here && distance(from, now.noises[i].at) < step->reach) {
            now.noises[i].wet = 0;
            now.noises[i].slow = p->step == 3 ? SDL_min(now.noises[i].slow, .7f) : now.noises[i].slow;
            hurt(i, step->does, true);
        }
    }
}

/** @brief Somebody gets to the bed. */
static void arrive(int which) {
    Someone *s = &now.noises[which];
    s->here = false;
    now.coins += NOISE_KINDS[s->kind].coins; // whoever gets through also pays, or one mistake would be the end
    if (now.bells > 0) {
        happened(DID_HUSH, s->at, which, s->kind);
        return;
    }
    now.sleep = SDL_max(now.sleep - NOISE_KINDS[s->kind].wakes, 0);
    now.since_woken = 0;
    happened(DID_WAKE, s->at, which, s->kind);
    if (!now.sleep) {
        end_with(ON_WOKEN);
    }
}

/** @brief What somebody who makes noise does in this time. */
static void noise_step(int which, float dt) {
    Someone *s = &now.noises[which];
    const NoiseKind *kind = &NOISE_KINDS[s->kind];
    s->hit += dt;
    s->wet += dt;
    s->born += dt;
    s->held = SDL_max(s->held - dt, 0);
    s->cold = SDL_max(s->cold - dt, 0);
    s->chatted = SDL_max(s->chatted - dt, 0);
    float speed = s->held > 0 || now.bells > 0 ? 0 : kind->speed * s->slow;
    if (s->kind == SCOOTER && s->wet < .5f) { // it skids
        speed *= .45f;
    }
    if (s->kind == MUSICIAN) { // the fewer they are, the more they hurry
        int left = 0;
        for (int i = 0; i < MOST; i++) {
            left += now.noises[i].here && now.noises[i].kind == MUSICIAN;
        }
        speed *= left <= 2 ? 1.5f : 1;
    }
    for (int i = 0; i < MOST; i++) {
        const Someone *o = &now.noises[i];
        if (!o->here || i == which || distance(o->at, s->at) > 120) {
            continue;
        }
        if (o->kind == MELONS && kind->walks) { // "the melon man is here!"
            speed *= 1.25f;
            break;
        }
    }
    if (s->kind == GRINDER && s->held <= 0) { // his whistle cheers them up
        for (int i = 0; i < MOST; i++) {
            Someone *o = &now.noises[i];
            if (o->here && i != which && distance(o->at, s->at) < 110) {
                o->health = SDL_min(o->health + 9 * dt, o->full);
            }
        }
    }
    if (s->pushed > 0) {
        s->pushed -= dt;
        speed = -150;
    }
    s->slow = 1;
    if (kind->flies) {
        float x = BED.x - s->at.x, y = BED.y - 20 - s->at.y, left = SDL_max(SDL_sqrtf(x * x + y * y), 1);
        s->at.x += x / left * speed * dt;
        s->at.y += y / left * speed * dt + (speed > 0 ? SDL_sinf(s->born * 6 + (float)which) * 48 * dt : 0);
        if (left < 40) {
            arrive(which);
        }
        return;
    }
    s->far = SDL_max(s->far + speed * dt, 0);
    Vec2 at = way_at(s->way, s->far), next = way_at(s->way, s->far + 6);
    float x = next.x - at.x, y = next.y - at.y, long_ = SDL_max(SDL_sqrtf(x * x + y * y), .01f);
    s->at = (Vec2){at.x - y / long_ * s->side, at.y + x / long_ * s->side};
    if (s->far >= way_length(s->way) - 4) {
        arrive(which);
    }
}

/** @brief A slipper flies. */
static void slipper_step(Slipper *s, float dt) {
    s->turned += dt * 15;
    if (s->step == 3) { // it goes, and it comes back, and hits all that it finds
        Vec2 to = s->back ? s->from : s->to;
        float x = to.x - s->at.x, y = to.y - s->at.y, left = SDL_max(SDL_sqrtf(x * x + y * y), .01f), goes = 430 * dt;
        if (left <= goes) {
            s->here = !s->back;
            s->back = true;
            memset(s->touched, 0, sizeof s->touched);
            return;
        }
        s->at.x += x / left * goes;
        s->at.y += y / left * goes;
        for (int i = 0; i < MOST; i++) {
            const Someone *o = &now.noises[i];
            Uint64 mine = 1ull << (i & 63);
            if (o->here && !(s->touched[i >> 6] & mine) && distance((Vec2){o->at.x, o->at.y - 14}, s->at) < 30) {
                s->touched[i >> 6] |= mine;
                hurt(i, s->damage, false);
            }
        }
        return;
    }
    const Someone *who = &now.noises[s->goes_to];
    float x = who->at.x - s->at.x, y = who->at.y - 16 - s->at.y, left = SDL_max(SDL_sqrtf(x * x + y * y), .01f),
          goes = (s->step == 2 ? 900 : 540) * dt;
    if (!who->here) {
        s->here = false;
    } else if (left <= goes + 6) {
        s->here = false;
        hurt(s->goes_to, s->damage, false);
    } else {
        s->at.x += x / left * goes;
        s->at.y += y / left * goes;
    }
}

/** @brief A cat lets itself be stroked, and eats mosquitoes. */
static void cat_step(Cat *c, float dt) {
    c->since += dt;
    if (c->since > 7) {
        c->here = false;
        return;
    }
    for (int i = 0; i < MOST && c->since > .35f; i++) {
        Someone *s = &now.noises[i];
        if (!s->here) {
            continue;
        }
        float away = distance(s->at, c->at);
        if (s->kind == MOSQUITO && away < 95) {
            happened(DID_EAT, s->at, i, 0);
            gone(i);
        } else if (NOISE_KINDS[s->kind].walks && c->strokes > 0 && s->held <= 0 && s->chatted <= 0 && away < 42) {
            c->strokes--;
            s->held = 3;
            s->chatted = 7;
            happened(DID_STROKE, s->at, i, 0);
        }
    }
}

/** @brief Those who come, and when. */
static void wave_step(float dt) {
    if (now.wave == 0) {
        return;
    }
    if (now.out < wave_size(now.wave - 1)) {
        now.since_out += dt;
        if (now.since_out >= WAVE[now.wave - 1].apart) {
            now.since_out = 0;
            come_out(WAVE[now.wave - 1].who[now.out], now.out);
            now.out++;
            now.until_next = now.out >= wave_size(now.wave - 1) && now.wave < WAVES ? WAIT_S : -1;
        }
    } else if (now.wave == WAVES) {
        if (quiet()) {
            end_with(ON_FIVE);
        }
    } else {
        now.until_next -= dt;
        if (now.until_next <= 0) {
            start_wave();
        }
    }
}

void siesta_step(float dt) {
    now.since_stage += dt;
    now.since_woken += dt;
    if (now.stage != ON_PLAY) {
        return;
    }
    now.played += now.wave > 0 ? dt : 0;
    now.cat_in = SDL_max(now.cat_in - dt, 0);
    now.bells_in = SDL_max(now.bells_in - dt, 0);
    now.bells = SDL_max(now.bells - dt, 0);
    wave_step(dt);
    for (int i = 0; i < PLACES; i++) {
        if (now.places[i].here) {
            guard_step(i, dt);
        }
    }
    for (int i = 0; i < MOST_CATS; i++) {
        if (now.cats[i].here) {
            cat_step(&now.cats[i], dt);
        }
    }
    for (int i = 0; i < MOST && now.stage == ON_PLAY; i++) {
        if (now.noises[i].here) {
            noise_step(i, dt);
        }
    }
    for (int i = 0; i < MOST_SLIPPERS; i++) {
        if (now.slippers[i].here) {
            slipper_step(&now.slippers[i], dt);
        }
    }
}
