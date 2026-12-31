/**
 * @file main.c
 * @brief Tag, for up to eight, each on their own computer: whoever is it catches another one, and the one who has been it the least wins.
 *
 * Each one says where they are, and the others are drawn smoothly a little behind. Who is it, and the time, are only decided by the host:
 * that way there are never two truths. To try it alone, open it twice, with --another yes.
 *
 * It plays without any server. To have codes and quick matches, put yours in the TAG_SERVER variable of the system, or in SERVER.
 */
#include "base/settings.h"
#include "base/text.h"
#include "base/window.h"
#include "draw/particles.h"
#include "draw/prompts.h"
#include "draw/widgets.h"
#include "online/online.h"
#include "online/smooth.h"
#include "run/door.h"
#include "run/engine.h"
#include <SDL3/SDL_main.h>

/** Where the server of the game is. The engine brings none: this is for that of whoever makes the game. */
#define SERVER ""
/** How many can play. */
#define PLAYERS 8
/** How big each one is. */
#define BODY 25.f
/** How fast they run, in units a second. */
#define SPEED 320.f
/** Whoever is it runs a bit more, or would never catch anybody. */
#define SPEED_IT 365.f
/** Seconds of a round. */
#define ROUND_S 60
/** Seconds that the winner is seen. */
#define WIN_S 6
/** Seconds after being caught in which nobody can be caught. */
#define SAFE_S 1.3f
/** Seconds between two times that one says where they are. */
#define SAY_S .05f

/** @brief The effects, in the order of SOUNDS. */
enum { S_HOVER, S_PRESS, S_CAUGHT, S_WIN, S_COME, S_LEFT };

/** The files of the effects. */
static const SoundFile SOUNDS[] = {
    {"hover"}, {"press", .vary = .05f}, {"hit", .vary = .08f}, {"cheer"}, {"power"}, {"lose"}};

/** @brief The buttons. */
enum { B_NAME = 1, B_OPEN, B_ANYONE, B_JOIN, B_GO, B_QUICK, B_LEAVE, B_ROOM = 20 };

/** The colour of each one. */
static const Uint32 COLORS[PLAYERS] = {0xFF5A4F, 0x3D8BFF, 0xFFC93C, 0x9B5DE5, 0xFF8FB1, 0x18C29C, 0xFF9233, 0xE8ECF4};
/** What there is to hide behind. */
static const Rect BLOCKS[] = {
    {250, 210, 150, 90}, {880, 210, 150, 90}, {250, 470, 150, 90}, {880, 470, 150, 90}, {595, 300, 90, 170}};
/** The court. */
static const Rect COURT = {40, 96, 1200, 584};

/** @brief What each message is. */
enum { SAYS_PLACE = 1, SAYS_RULES };

/** @brief Where one is: each player sends their own, many times a second. If one gets lost, the next one is better. */
typedef struct {
    Uint32 kind; ///< SAYS_PLACE
    float time; ///< the clock of whoever sends it
    float x; ///< where
    float y; ///< the same, downwards
} Place;

/** @brief How the game is going: only the host sends it. */
typedef struct {
    Uint32 kind; ///< SAYS_RULES
    Uint32 number; ///< which one, so that an old one is not believed after a new one
    Sint32 it; ///< who is it
    Sint32 winner; ///< who has won, or -1 while it is played
    float left; ///< seconds that are left
    float been[PLAYERS]; ///< seconds that each one has been it
} Rules;

static Online *online; ///< the others; NULL if this computer has no network
static char my_name[NAME_LONG + 1]; ///< what the player is called; it is kept
static char wanted[64]; ///< an address or a code
static int anyone = 1; ///< the room is seen by all
static bool has_server; ///< there are codes and quick matches
static Vec2 at; ///< where this one is
static Smooth others[PLAYERS]; ///< where the others are
static Vec2 seen[PLAYERS]; ///< where each one is drawn
static Vec2 looks[PLAYERS]; ///< where each one is looking
static bool was_here[PLAYERS]; ///< who was here in the picture before
static Rules rules; ///< how it is going
static float since_say; ///< seconds since this one said where they are
static float since_rules; ///< the same, of the rules
static float safe; ///< seconds in which nobody can be caught: only the host counts them
static float since_in; ///< seconds since they came in
static OnlineState before; ///< in the picture before
static Vec2 test_place; ///< for the door
static int count_seen; ///< the same

/** What comes out when somebody is caught. */
static ParticleKind sparks = {.spread = 2 * PI,
    .speed_low = 80,
    .speed_high = 380,
    .drag = .93f,
    .life_low = .25f,
    .life_high = .6f,
    .size_from = 9,
    .size_to = 1};

/** @brief Is this one here? */
static bool here(int i) {
    return online && online_player(online, i)->here;
}

/** @brief The name that is seen. Somebody can come without one. */
static const char *name_of(int i) {
    const char *name = online_player(online, i)->name;
    return *name ? name : text_get("player");
}

/** @brief Gets ready to play with others. */
static void open_online(void) {
    const char *server = SDL_getenv("TAG_SERVER");
    server = server && *server ? server : SERVER;
    has_server = *server;
    online = online_new(&(OnlineSetup){.game = "dev.cindie.tag",
        .version = "0.1.0",
        .most = PLAYERS,
        .server = has_server ? server : NULL,
        .only_here = game_testing});
    if (online) {
        online_look(online, true);
    }
}

/** @brief Opens a room. */
static void open_room(void) {
    char room[NAME_LONG + 1];
    if (online) {
        SDL_snprintf(room, sizeof room, text_get("room_of"), *my_name ? my_name : text_get("player"));
        online_host(online, room, anyone);
    }
}

/** @brief Goes to what has been written: an address has dots or two dots, and a code does not. */
static void join_written(void) {
    if (online && *wanted) {
        SDL_strpbrk(wanted, ".:") ? online_join(online, wanted) : online_join_code(online, wanted);
    }
}

/** @brief The address of this room, for the door: a test has to know where to go. */
static void note_address(void) {
    char text[80], address[32];
    if (online) {
        online_address(online, address, sizeof address);
        SDL_snprintf(text, sizeof text, "address %s", address);
        door_note(text);
    }
}

/** @brief Once, when everything is open. */
static void start(void) {
    ui_hover_sound = S_HOVER;
    ui_style = ui_style_from(color_hex(0x173B35), color_hex(0xF4F7EE), color_hex(0xFFC93C), color_hex(0xFFFFFF));
    ui_style.radius = 14;
    char *kept = game_testing ? NULL : player_file_read("name.txt");
    SDL_utf8strlcpy(my_name, kept ? kept : "", sizeof my_name);
    SDL_free(kept);
    touch_plays = true;
    open_online();
    door_number("x", &at.x);
    door_number("y", &at.y);
    door_number("other.x", &test_place.x);
    door_number("other.y", &test_place.y);
    door_whole("players", &count_seen);
    door_whole("it", &rules.it);
    door_number("left", &rules.left);
    door_action("address", note_address);
}

/** @brief Once, before closing: the others are told. */
static void stop(void) {
    online_free(online);
    if (!game_testing) {
        player_file_write("name.txt", my_name);
    }
}

// ---------- the rules, which only the host decides

/** @brief A new round: anybody is it. */
static void new_round(void) {
    int who = 0, count = 0;
    for (int i = 0; i < PLAYERS; i++) {
        who = here(i) && SDL_rand(++count) == 0 ? i : who;
    }
    rules = (Rules){.kind = SAYS_RULES, .number = rules.number, .it = who, .winner = -1, .left = ROUND_S};
    safe = SAFE_S;
}

/** @brief Tells all of them how it is going. What changes has to arrive; the clock, if it gets lost, comes again. */
static void send_rules(bool sure) {
    rules.number++;
    since_rules = 0;
    online_send(online, ONLINE_ALL, &rules, sizeof rules, sure);
}

/** @brief The host looks at who catches whom, and at the time. */
static void referee(float dt) {
    int least = 0;
    bool changes = false;
    safe -= dt;
    since_rules += dt;
    if (online_count(online) < 2) {
        rules.winner = -1;
        rules.left = ROUND_S;
        SDL_zeroa(rules.been);
        rules.it = online_me(online);
        return;
    }
    rules.left -= dt;
    if (rules.winner < 0) {
        rules.been[rules.it] += dt;
        for (int i = 0; i < PLAYERS && safe <= 0; i++) {
            if (i != rules.it && here(i) &&
                SDL_powf(seen[i].x - seen[rules.it].x, 2) + SDL_powf(seen[i].y - seen[rules.it].y, 2) <
                    4 * BODY * BODY) {
                rules.it = i;
                safe = SAFE_S;
                changes = true;
            }
        }
        for (int i = 0; i < PLAYERS; i++) {
            least = here(i) && (!here(least) || rules.been[i] < rules.been[least]) ? i : least;
        }
        if (rules.left <= 0) {
            rules.winner = least;
            rules.left = WIN_S;
            changes = true;
        }
    }
    if (!here(rules.it) ||
        (rules.winner >= 0 && rules.left <= 0)) { // whoever was it has left, or it is time for another round
        new_round();
        changes = true;
    }
    if (changes || since_rules > .25f) {
        send_rules(changes);
    }
}

// ---------- what goes and what comes

/** @brief The host has said how it is going. It has been sent by another computer: only what makes sense is believed. */
static void hear_rules(const Rules *r) {
    if (r->number > rules.number && r->it >= 0 && r->it < PLAYERS && r->winner >= -1 && r->winner < PLAYERS) {
        rules = *r;
    }
}

/** @brief All that has arrived. */
static void hear(void) {
    union {
        Uint32 kind;
        Place place;
        Rules rules;
    } said;

    int from;
    for (int size; (size = online_receive(online, &from, &said, sizeof said)) > 0;) {
        if (size == sizeof(Place) && said.kind == SAYS_PLACE && from < PLAYERS) {
            smooth_put(&others[from], said.place.time, &said.place.x, 2);
        } else if (size == sizeof(Rules) && said.kind == SAYS_RULES && from == 0) { // only from the host
            hear_rules(&said.rules);
        }
    }
}

/** @brief This one says where they are. */
static void say_place(float dt) {
    since_say += dt;
    if (since_say > SAY_S) {
        since_say = 0;
        online_send(online, ONLINE_ALL, &(Place){SAYS_PLACE, input.time, at.x, at.y}, sizeof(Place), false);
    }
}

// ---------- playing

/** @brief Pushes a body out of the blocks and into the court. */
static Vec2 pushed_out(Vec2 p) {
    for (size_t i = 0; i < SDL_arraysize(BLOCKS); i++) {
        const Rect *b = &BLOCKS[i];
        float x = SDL_clamp(p.x, b->x, b->x + b->w), y = SDL_clamp(p.y, b->y, b->y + b->h),
              far = SDL_sqrtf((p.x - x) * (p.x - x) + (p.y - y) * (p.y - y));
        if (far > .01f && far < BODY) {
            p = (Vec2){x + (p.x - x) / far * BODY, y + (p.y - y) / far * BODY};
        } else if (far <= .01f) { // right inside: out through the top
            p.y = b->y - BODY;
        }
    }
    return (Vec2){SDL_clamp(p.x, COURT.x + BODY, COURT.x + COURT.w - BODY),
        SDL_clamp(p.y, COURT.y + BODY, COURT.y + COURT.h - BODY)};
}

/** @brief Where everybody is now. */
static void place_all(float dt) {
    int me = online_me(online);
    Vec2 way = input_move();
    float speed = rules.it == me ? SPEED_IT : SPEED;
    if (rules.winner < 0) {
        at = pushed_out((Vec2){at.x + way.x * speed * dt, at.y + way.y * speed * dt});
    }
    count_seen = 0;
    for (int i = 0; i < PLAYERS; i++) {
        Vec2 now = seen[i];
        if (!here(i)) {
            others[i] = (Smooth){0};
        } else if (i == me) {
            now = at;
        } else {
            smooth_update(&others[i], dt);
            if (smooth_get(&others[i], &now.x, 2)) {
                now = pushed_out(now);
                test_place = now;
                count_seen++;
            } else {
                now = (Vec2){-500, -500}; // nothing is known yet
            }
        }
        float x = now.x - seen[i].x, y = now.y - seen[i].y, far = SDL_sqrtf(x * x + y * y);
        if (far > .3f && far < 60) {
            looks[i].x = follow(looks[i].x, x / far, 14, dt);
            looks[i].y = follow(looks[i].y, y / far, 14, dt);
        }
        seen[i] = now;
    }
    count_seen++;
}

/** @brief What is heard when something changes: each computer sees it for itself. */
static void notice_changes(void) {
    static int it, winner;
    if (rules.it != it && online_count(online) > 1 && rules.winner < 0) {
        sound_play(S_CAUGHT, .8f, 1);
        sparks.from = sparks.to = color_hex(COLORS[rules.it]);
        particles_throw(&sparks, seen[rules.it].x, seen[rules.it].y, 26);
    }
    if (rules.winner != winner && rules.winner >= 0) {
        sound_play(S_WIN, .7f, 1);
    }
    for (int i = 0; i < PLAYERS; i++) {
        if (here(i) != was_here[i] && since_in > .5f) {
            sound_play(here(i) ? S_COME : S_LEFT, .5f, 1);
        }
        was_here[i] = here(i);
    }
    it = rules.it;
    winner = rules.winner;
}

/** @brief They have just come in. */
static void come_in(void) {
    static const Vec2 STARTS[PLAYERS] = {
        {140, 200}, {1140, 580}, {1140, 200}, {140, 580}, {640, 180}, {640, 600}, {480, 385}, {800, 385}};
    SDL_zeroa(others);
    SDL_zeroa(seen);
    particles_clear();
    at = STARTS[online_me(online)];
    since_in = 0;
    rules = (Rules){.kind = SAYS_RULES, .winner = -1, .left = ROUND_S};
}

/** @brief One that plays: round, with eyes that look where they go. */
static void draw_player(int i) {
    Vec2 p = seen[i];
    Color color = color_hex(COLORS[i]);
    bool it = rules.it == i && online_count(online) > 1;
    draw_circle(p.x, p.y + 7, BODY, color_fade(COLOR_INK, .22f));
    if (it) {
        for (int k = 0; k < 8; k++) { // whoever is it is told by its shape too, not only by a colour
            float turn = (float)k * PI / 4 + (settings.calm ? 0 : input.time * 1.6f);
            draw_circle(p.x + SDL_cosf(turn) * (BODY + 5), p.y + SDL_sinf(turn) * (BODY + 5), 8, COLOR_WHITE);
        }
        draw_circle(p.x, p.y, BODY + 4, COLOR_WHITE);
    }
    draw_circle(p.x, p.y, BODY, color);
    for (int side = -1; side <= 1; side += 2) {
        float x = p.x + looks[i].x * 9 + (float)side * 8, y = p.y + looks[i].y * 7 - 3;
        draw_circle(x, y, 6.5f, COLOR_WHITE);
        draw_circle(x + looks[i].x * 2.5f, y + looks[i].y * 2.5f, 3.4f, COLOR_INK);
    }
    text_draw(FONT_BOLD, 18, 0, p.x, p.y - BODY - 20, ALIGN_CENTER, COLOR_WHITE, name_of(i));
}

/** @brief The court, with its lines of chalk. */
static void draw_court(void) {
    Color chalk = color_fade(COLOR_WHITE, .3f);
    draw_rect(COURT.x, COURT.y, COURT.w, COURT.h, 26, chalk);
    draw_rect(COURT.x + 4, COURT.y + 4, COURT.w - 8, COURT.h - 8, 22, color_hex(0x2A6F62));
    draw_line(640, COURT.y + 4, 640, COURT.y + COURT.h - 4, 4, chalk);
    draw_circle(640, 385, 134, chalk);
    draw_circle(640, 385, 130, color_hex(0x2A6F62));
    for (size_t i = 0; i < SDL_arraysize(BLOCKS); i++) {
        const Rect *b = &BLOCKS[i];
        draw_rect(b->x, b->y + 10, b->w, b->h, 18, color_hex(0x143A33));
        draw_rect(b->x, b->y, b->w, b->h, 18, color_hex(0xE9DFC3));
    }
}

/** @brief How long each one has been it, and what is left. */
static void draw_board(void) {
    char text[160], address[32];
    float x = 48;
    for (int i = 0; i < PLAYERS; i++) {
        if (here(i)) {
            SDL_snprintf(text, sizeof text, "%.0f", (double)rules.been[i]);
            draw_circle(x + 14, 48, 14, color_hex(COLORS[i]));
            text_draw(FONT_BOLD, 24, 0, x + 36, 48, ALIGN_LEFT, COLOR_WHITE, text);
            x += 88;
        }
    }
    if (online_count(online) < 2) {
        online_address(online, address, sizeof address);
        bool code = *online_code(online);
        SDL_snprintf(
            text, sizeof text, text_get(code ? "alone_code" : "alone"), code ? online_code(online) : address, address);
        text_draw(FONT_BOLD, 22, 0, 1232, 48, ALIGN_RIGHT, COLOR_WHITE, text);
    } else {
        SDL_snprintf(text, sizeof text,
            text_get(rules.winner >= 0               ? "wins"
                     : rules.it == online_me(online) ? "you_are_it"
                                                     : "it_is"),
            name_of(rules.winner >= 0 ? rules.winner : rules.it));
        text_draw(FONT_BOLD, 26, 0, 1150, 48, ALIGN_RIGHT, COLOR_WHITE, text);
        SDL_snprintf(text, sizeof text, "%d", (int)SDL_ceilf(SDL_max(rules.left, 0)));
        text_draw(FONT_BOLD, 34, 0, 1232, 48, ALIGN_RIGHT, ui_style.accent, text);
    }
    prompt_text(FONT_REGULAR, 20, 640, 700, ALIGN_CENTER, COLOR_WHITE, text_get("how"));
}

/** @brief In a room. */
static void play_room(float dt) {
    since_in += dt;
    place_all(dt);
    if (online_is_host(online)) {
        referee(dt);
    }
    say_place(dt);
    notice_changes();
    draw_court();
    for (int i = 0; i < PLAYERS; i++) {
        if (here(i)) {
            draw_player(i);
        }
    }
    particles_update(dt);
    particles_draw();
    draw_board();
    if (input.back) {
        online_leave(online);
    }
}

// ---------- the menu

/** @brief The rooms that can be entered. */
static void draw_rooms(Rect area) {
    const OnlineRoom *rooms;
    int count = online ? online_rooms(online, &rooms) : 0;
    ui_panel(area);
    text_draw(FONT_BOLD, 26, 0, area.x + 28, area.y + 40, ALIGN_LEFT, ui_style.letters, text_get("near"));
    if (!count) {
        text_draw(FONT_REGULAR, 20, 0, area.x + 28, area.y + 92, ALIGN_LEFT, ui_style.quiet, text_get("looking"));
    }
    for (int i = 0; i < count && i < 5; i++) {
        char text[64];
        SDL_snprintf(text, sizeof text, "%s   %d/%d", rooms[i].name, rooms[i].count, rooms[i].most);
        if (ui_press(B_ROOM + i, (Rect){area.x + 24, area.y + 76 + 64 * (float)i, area.w - 48, 54}, text, false)) {
            online_join_room(online, &rooms[i]);
            return; // the list may have changed
        }
    }
}

/** @brief The first screen. */
static void draw_menu(void) {
    char why[8];
    text_draw(FONT_BOLD, 92, 0, 80, 116, ALIGN_LEFT, COLOR_WHITE, text_get("title"));
    for (int i = 0; i < 3; i++) { // three that run after each other
        float turn = settings.calm ? 0 : SDL_sinf(input.time * 3 + (float)i) * 6;
        draw_circle(1010 + 84 * (float)i, 120 + turn, 30, color_hex(COLORS[i]));
        draw_circle(1012 + 84 * (float)i, 114 + turn, 7, COLOR_WHITE);
        draw_circle(1028 + 84 * (float)i, 114 + turn, 7, COLOR_WHITE);
        draw_circle(1015 + 84 * (float)i, 114 + turn, 3.6f, COLOR_INK);
        draw_circle(1031 + 84 * (float)i, 114 + turn, 3.6f, COLOR_INK);
    }
    if (online) {
        online_name(online, my_name);
    }
    Rect left = {80, 200, 580, 430};
    ui_panel(left);
    ui_field(B_NAME, (Rect){104, 220, 532, 56}, text_get("name"), my_name, sizeof my_name, false);
    ui_switch(B_ANYONE, (Rect){104, 286, 532, 56}, text_get("anyone"), &anyone);
    if (ui_press(B_OPEN, (Rect){104, 352, has_server ? 258 : 532, 60}, text_get("open"), true)) {
        open_room();
        return;
    }
    if (has_server && ui_press(B_QUICK, (Rect){378, 352, 258, 60}, text_get("quick"), false) && online) {
        online_quick(online);
        return;
    }
    bool enter = ui_field(B_JOIN, (Rect){104, 456, 532, 56}, text_get("join"), wanted, sizeof wanted, false);
    if (ui_press(B_GO, (Rect){378, 528, 258, 60}, text_get("go"), false) || enter) {
        join_written();
        return;
    }
    draw_rooms((Rect){690, 200, 510, 430});
    if (online && online_why(online) != ONLINE_FINE) {
        SDL_snprintf(why, sizeof why, "why%d", online_why(online));
        text_draw(FONT_BOLD, 22, 0, 640, 668, ALIGN_CENTER, ui_style.accent, text_get(why));
    }
    game_quit = game_quit || input.back;
}

/** @brief Every picture. */
static void frame(void) {
    float dt = SDL_min(input.dt, 1 / 30.f);
    if (online) {
        online_update(online, input.dt);
        hear();
    }
    OnlineState now = online ? online_state(online) : ONLINE_OFF;
    if (now == ONLINE_IN && before != ONLINE_IN) {
        come_in();
    }
    before = now;
    if (now == ONLINE_IN) {
        play_room(dt);
    } else if (now == ONLINE_JOINING) {
        text_draw(FONT_BOLD, 40, 0, 640, 330, ALIGN_CENTER, COLOR_WHITE, text_get("joining"));
        if (ui_press(B_LEAVE, (Rect){540, 400, 200, 56}, text_get("leave"), false) || input.back) {
            online_leave(online);
        }
    } else {
        draw_menu();
    }
}

/** @brief The colour behind everything. */
static Color background(void) {
    return color_hex(0x235C52);
}

/** What the engine has to know about this game. */
static const Game TAG = {
    .name = "Tag",
    .id = "dev.cindie.tag",
    .version = "0.1.0",
    .icon = "art/icon.png",
    .gfx = {.font = {"fonts/Archivo-SemiBold.ttf", "fonts/Archivo-ExtraBold.ttf"}},
    .audio = {.sounds = SOUNDS, .sound_count = SDL_arraysize(SOUNDS)},
    .start = start,
    .frame = frame,
    .stop = stop,
    .background = background,
};

/** @brief Where the program starts. */
int main(int argc, char **argv) {
    return engine_run(&TAG, argc, argv);
}
