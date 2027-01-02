/**
 * @file phones.c
 * @brief Phones as gamepads: who there is, what they do and what they see.
 *
 * What a phone says is a letter and what goes with it: "i ID NAME" is who it is, "s X Y" the stick, from -100 to 100, "d N SCREEN" and "u N" a
 * button that goes down and up, "c N SCREEN" a choice, "w SCREEN TEXT" what has been written, and "p" asks if the game is still there. SCREEN
 * is the number of the one that they were looking at. What it is told is JSON.
 */
#include "../net.h"
#include "../../third_party/qrcodegen/qrcodegen.h"
#include "phones.h"
#include "phones_page.h"
#include "web.h"
#include <SDL3/SDL.h>

/** Seconds that the place of somebody is kept when their phone is lost. */
#define KEPT_S 60
/** The biggest code that is made: with this one, up to 122 letters fit. */
#define CODE_SIZE 7
/** How much empty space a code needs around, in squares: without it, some cameras do not see where it starts. */
#define CODE_AIR 4
/** Letters of the secret of the address. Without those that look like others, because some will write it by hand. */
#define SECRET_LONG 5
/** The longest thing that a phone is told. */
#define SAYS_LONG 2048
/** What is always left free in it, so that whatever is not a text fits. */
#define CLOSES 200
/** An address that nobody has, kept for documents: only to know which way things go out. Nothing is sent. */
#define ANYWHERE 0xC0000201u

/** @brief What is behind each player. */
typedef struct {
    bool taken; ///< the place is of somebody, though their phone is not there now
    char id[33]; ///< what their page calls itself, to know them when they come back
    int guest; ///< which one of the web, or -1
    float gone; ///< seconds since their phone was lost
    Color color; ///< of their phone
    char shows[SAYS_LONG]; ///< what they see, already written, to send it only when it changes
    char has[SAYS_LONG]; ///< the same without its sentence: what can be touched
    int buttons; ///< how many buttons they see
    int choices; ///< how many big ones
    bool writes; ///< they can write
    int number; ///< which screen it is: another one each time that `has` changes
} Seat;

/** @brief All of them: see phones.h. */
struct Phones {
    Web *web; ///< the server
    char title[64]; ///< of the game
    char address[64]; ///< what has to be opened
    uint8_t code[qrcodegen_BUFFER_LEN_FOR_VERSION(CODE_SIZE)]; ///< the same, as a code for the cameras
    int most; ///< how many can play
    Phone players[PHONES_MOST]; ///< what the game sees
    Seat seats[PHONES_MOST]; ///< and what is behind
};

/** @brief A text that is being written. */
typedef struct {
    char text[SAYS_LONG]; ///< what there is
    size_t size; ///< how long it is
} Writing;

/** @brief Adds something as it is. */
static void add(Writing *w, const char *text) {
    w->size = SDL_min(w->size + SDL_strlcpy(w->text + w->size, text, sizeof w->text - w->size), sizeof w->text - 1);
}

/** @brief Adds a text between quotes, as JSON wants it. A browser hangs up if a single letter is broken, so those become another one. */
static void add_text(Writing *w, const char *text) {
    add(w, "\"");
    for (const char *at = text ? text : ""; w->size + CLOSES < sizeof w->text;) {
        char one[8] = "";
        Uint32 letter = SDL_StepUTF8(&at, NULL);
        if (!letter) {
            break;
        }
        if (letter == '"' || letter == '\\') {
            SDL_snprintf(one, sizeof one, "\\%c", (char)letter);
        } else if (letter < 32) {
            SDL_snprintf(one, sizeof one, "\\u%04x", (unsigned)letter);
        } else {
            *SDL_UCS4ToUTF8(letter, one) = 0;
        }
        add(w, one);
    }
    add(w, "\"");
}

/** @brief Adds a list of texts, up to the first that is missing. */
static void add_list(Writing *w, const char *name, const char *const *list, int most) {
    add(w, name);
    for (int i = 0; i < most && list[i]; i++) {
        add(w, i ? "," : "");
        add_text(w, list[i]);
    }
    add(w, "]");
}

/** @brief How many there are in a list that ends with a NULL, or that is full. */
static int how_many(const char *const *list, int most) {
    int n = 0;
    while (n < most && list[n]) {
        n++;
    }
    return n;
}

/** @brief Copies a text that somebody has written, without what cannot be drawn, and with no letter cut in half. */
static void copy_clean(char *to, size_t room, const char *from) {
    size_t size = 0;
    for (Uint32 letter; (letter = SDL_StepUTF8(&from, NULL)) != 0;) {
        char one[8] = "";
        SDL_UCS4ToUTF8(letter < 32 || letter == 127 ? ' ' : letter, one);
        if (size + strlen(one) >= room) {
            break;
        }
        size += SDL_strlcpy(to + size, one, room - size);
    }
    to[size] = 0;
}

/** @brief Whose phone it is, or -1. */
static int player_of(const Phones *p, int guest) {
    for (int i = 0; i < p->most; i++) {
        if (p->seats[i].taken && p->seats[i].guest == guest) {
            return i;
        }
    }
    return -1;
}

/** @brief Tells a phone who they are. */
static void tell_who(Phones *p, int player) {
    Writing w = {0};
    char color[48];
    const Color c = p->seats[player].color;
    SDL_snprintf(color, sizeof color, ",\"color\":\"#%02x%02x%02x\",\"number\":%d}", c.r, c.g, c.b, player);
    add(&w, "{\"title\":");
    add_text(&w, p->title);
    add(&w, ",\"name\":");
    add_text(&w, p->players[player].name);
    add(&w, color);
    web_say(p->web, p->seats[player].guest, w.text);
}

static void let_go(Phone *player);

/** @brief Somebody says who they are: they go to their place, or to a new one. */
static void come_in(Phones *p, int guest, const char *text) {
    static const Uint32 COLORS[8] = {0xFF5A4F, 0x3D8BFF, 0x18A67E, 0xE0A100, 0x9B5DE5, 0xE85D9A, 0x00A3B5, 0xB8693D};
    char id[33] = "";
    int n = 0, place = -1;
    while (n < 32 && SDL_isalnum((unsigned char)text[n])) {
        id[n] = text[n];
        n++;
    }
    if (n < 8 || player_of(p, guest) >= 0) {
        return;
    }
    for (int i = p->most - 1; i >= 0; i--) {
        if (p->seats[i].taken && !SDL_strcmp(p->seats[i].id, id)) {
            place = i;
            break;
        }
        place = p->seats[i].taken ? place : i;
    }
    if (place < 0) {
        web_say(p->web, guest, "{\"full\":true}");
        return;
    }
    Seat *seat = &p->seats[place];
    Phone *player = &p->players[place];
    if (seat->taken && seat->guest >= 0) { // the same page again, before knowing that it had left
        int old = seat->guest;
        seat->guest = -1;
        web_say(p->web, old, "{\"moved\":true}"); // or it would come back, and take the place again
        web_close(p->web, old);
    } else if (!seat->taken) {
        *seat = (Seat){.taken = true, .color = color_hex(COLORS[place % 8])};
        *player = (Phone){.chosen = -1};
        SDL_strlcpy(seat->id, id, sizeof seat->id);
    }
    let_go(player); // the page that comes does not know what was held in the one before
    seat->guest = guest;
    player->here = true;
    player->away = false;
    if (text[n] == ' ') {
        copy_clean(player->name, sizeof player->name, text + n + 1);
    }
    tell_who(p, place);
    if (seat->shows[0]) {
        web_say(p->web, guest, seat->shows);
    }
}

/** @brief Was it done in the screen of now? It says so in its second number: a tap that was on its way when the screen changed is not for this one. */
static bool of_now(const Seat *seat, const char *text) {
    int which, number;
    return sscanf(text, "%d %d", &which, &number) == 2 && number == seat->number;
}

/** @brief A player does something. */
static void does(Phone *player, const Seat *seat, const char *text) {
    int x = 0, y = 0, which = SDL_atoi(text[0] ? text + 1 : "");
    switch (text[0]) {
        case 's':
            if (sscanf(text + 1, "%d %d", &x, &y) == 2) {
                Vec2 at = {(float)SDL_clamp(x, -100, 100) / 100, (float)SDL_clamp(y, -100, 100) / 100};
                float far = SDL_sqrtf(at.x * at.x + at.y * at.y);
                player->stick = far > 1 ? (Vec2){at.x / far, at.y / far} : at;
            }
            break;
        case 'd':
            if (which >= 0 && which < seat->buttons && of_now(seat, text + 1)) {
                player->pressed[which] = player->down[which] = true;
            }
            break;
        case 'u':
            if (which >= 0 && which < PHONE_BUTTONS) {
                player->down[which] = false;
            }
            break;
        case 'c':
            if (of_now(seat, text + 1)) {
                player->chosen = which >= 0 && which < seat->choices ? which : -1;
            }
            break;
        case 'w':
            if (seat->writes && which == seat->number) {
                text = SDL_strchr(text + 1 + (text[1] == ' '), ' ');
                copy_clean(player->wrote, sizeof player->wrote, text ? text + 1 : "");
            }
            break;
        default: // it is only still there
            break;
    }
}

/** @brief Nothing is held any more. */
static void let_go(Phone *player) {
    player->stick = (Vec2){0, 0};
    SDL_zeroa(player->down);
}

/** @brief Once per picture. */
void phones_update(Phones *p, float dt) {
    char text[WEB_LONG + 1];
    int guest = -1;
    for (int i = 0; i < p->most; i++) {
        SDL_zeroa(p->players[i].pressed);
        p->players[i].chosen = -1;
        p->players[i].wrote[0] = 0;
        Seat *seat = &p->seats[i];
        if (seat->taken && seat->guest < 0 && (seat->gone += dt) > KEPT_S) {
            phones_drop(p, i);
        }
    }
    web_update(p->web, dt);
    for (WebEvent what; (what = web_next(p->web, &guest, text, sizeof text)) != WEB_NOTHING;) {
        int player = player_of(p, guest);
        if (what == WEB_SAID && text[0] == 'i') {
            come_in(p, guest, text[1] ? text + 2 : "");
        } else if (what == WEB_SAID && player >= 0) {
            does(&p->players[player], &p->seats[player], text);
            if (text[0] == 'p') { // it asks if there is somebody here
                web_say(p->web, guest, "{\"p\":1}");
            }
        } else if (what == WEB_LEFT && player >= 0) {
            p->seats[player].guest = -1;
            p->seats[player].gone = 0;
            p->players[player].away = true;
            let_go(&p->players[player]);
        }
    }
}

/** @brief What one of them sees. */
void phones_show(Phones *p, int player, const PhoneScreen *screen) {
    if (player < 0 || player >= p->most || !p->seats[player].taken) {
        return;
    }
    Writing w = {0};
    Seat *seat = &p->seats[player];
    char question[24], number[24];
    add(&w, screen->stick ? "\"stick\":true" : "\"stick\":false");
    add(&w, screen->writes ? ",\"writes\":true" : ",\"writes\":false");
    SDL_snprintf(question, sizeof question, ",\"question\":%d", screen->question);
    add(&w, question);
    add_list(&w, ",\"buttons\":[", screen->buttons, PHONE_BUTTONS);
    add_list(&w, ",\"choices\":[", screen->choices, PHONE_CHOICES);
    bool same = seat->number && !SDL_strcmp(w.text, seat->has);
    seat->writes = screen->writes; // only what they see can be touched, whatever the page says
    seat->buttons = how_many(screen->buttons, PHONE_BUTTONS);
    seat->choices = how_many(screen->choices, PHONE_CHOICES);
    if (!same) { // another screen, and not only another sentence
        SDL_strlcpy(seat->has, w.text, sizeof seat->has);
        seat->number++;
        SDL_zeroa(p->players[player].down); // what they were holding may not be there any more
        if (!screen->stick) {
            p->players[player].stick = (Vec2){0, 0};
        }
    }
    w = (Writing){0};
    SDL_snprintf(number, sizeof number, "{\"n\":%d,", seat->number);
    add(&w, number);
    add(&w, seat->has);
    add(&w, ",\"says\":");
    add_text(&w, screen->says);
    add(&w, "}");
    if (SDL_strcmp(w.text, seat->shows) != 0) {
        SDL_strlcpy(seat->shows, w.text, sizeof seat->shows);
        web_say(p->web, seat->guest, w.text);
    }
}

/** @brief The colour of a phone. */
void phones_color(Phones *p, int player, Color color) {
    if (player >= 0 && player < p->most && p->seats[player].taken) {
        Color now = p->seats[player].color;
        p->seats[player].color = color;
        if (now.r != color.r || now.g != color.g || now.b != color.b) {
            tell_who(p, player);
        }
    }
}

/** @brief Shakes a phone. */
void phones_buzz(Phones *p, int player, int ms) {
    char text[32];
    if (player >= 0 && player < p->most && p->seats[player].taken) {
        SDL_snprintf(text, sizeof text, "{\"buzz\":%d}", SDL_clamp(ms, 1, 1000));
        web_say(p->web, p->seats[player].guest, text);
    }
}

/** @brief Somebody does not play any more. */
void phones_drop(Phones *p, int player) {
    if (player >= 0 && player < p->most && p->seats[player].taken) {
        int guest = p->seats[player].guest;
        p->seats[player] = (Seat){.guest = -1};
        p->players[player] = (Phone){.chosen = -1};
        web_say(p->web, guest, "{\"over\":true}");
        web_close(p->web, guest);
    }
}

/** @brief From here on they can come. */
Phones *phones_new(const PhonesSetup *setup) {
    static const WebPage PAGES[] = {{"", "text/html; charset=utf-8", PHONES_PAGE, sizeof PHONES_PAGE}};
    static const char LETTERS[] = "ABCDEFGHJKMNPQRSTUVWXYZ23456789";
    char secret[SECRET_LONG + 1] = "";
    uint64_t chance;
    Phones *p = SDL_calloc(1, sizeof *p);
    if (!p || !net_secret(&chance)) {
        SDL_free(p);
        return NULL;
    }
    for (int i = 0; i < SECRET_LONG; i++) {
        secret[i] = LETTERS[chance % (sizeof LETTERS - 1)];
        chance /= sizeof LETTERS - 1;
    }
    p->web = web_new(setup->port ? setup->port : PHONES_PORT, setup->only_here, secret, PAGES, SDL_arraysize(PAGES));
    if (!p->web) {
        SDL_free(p);
        return NULL;
    }
    copy_clean(p->title, sizeof p->title, setup->title ? setup->title : "");
    p->most = SDL_clamp(setup->most ? setup->most : 8, 1, PHONES_MOST);
    for (int i = 0; i < PHONES_MOST; i++) {
        p->seats[i].guest = -1;
        p->players[i].chosen = -1;
    }
    uint32_t ip = setup->only_here ? 0x7F000001 : net_here(ANYWHERE);
    ip = ip ? ip : 0x7F000001;
    SDL_snprintf(p->address, sizeof p->address, "http://%u.%u.%u.%u:%u/%s", ip >> 24, ip >> 16 & 255, ip >> 8 & 255,
        ip & 255, web_port(p->web), secret);
    uint8_t work[qrcodegen_BUFFER_LEN_FOR_VERSION(CODE_SIZE)];
    qrcodegen_encodeText(p->address, work, p->code, qrcodegen_Ecc_MEDIUM, 1, CODE_SIZE, qrcodegen_Mask_AUTO,
        true); // an address always fits
    return p;
}

/** @brief They are told that it is over. */
void phones_free(Phones *p) {
    if (p) {
        for (int i = 0; i < p->most; i++) {
            phones_drop(p, i);
        }
        web_free(p->web);
        SDL_free(p);
    }
}

/** @brief What has to be opened. */
const char *phones_address(const Phones *p) {
    return p->address;
}

/** @brief Draws the address as a code. Each square is a whole number of pixels, or some would be wider than others and it would be read badly. */
void phones_draw_code(const Phones *phones, Rect area) {
    const uint8_t *code = phones->code;
    int size = qrcodegen_getSize(code), all = size + 2 * CODE_AIR;
    float side = SDL_max(SDL_floorf(SDL_min(area.w, area.h) * pixels_per_unit / (float)all), 1) / pixels_per_unit;
    float x = area.x + (area.w - side * (float)all) / 2, y = area.y + (area.h - side * (float)all) / 2;
    draw_sharp_rect(x, y, side * (float)all, side * (float)all, COLOR_WHITE);
    x += side * CODE_AIR;
    y += side * CODE_AIR;
    for (int row = 0; row < size; row++) {
        for (int from = 0, to; from < size; from = to + 1) { // those that are together go in one piece
            for (to = from; to < size && qrcodegen_getModule(code, to, row); to++) {
            }
            if (to > from) {
                draw_sharp_rect(x + side * (float)from, y + side * (float)row, side * (float)(to - from), side,
                    color_hex(0x000000));
            }
        }
    }
}

/** @brief One of them. */
const Phone *phones_player(const Phones *p, int player) {
    static const Phone nobody = {.chosen = -1};
    return player >= 0 && player < PHONES_MOST ? &p->players[player] : &nobody;
}

/** @brief How many are playing. */
int phones_count(const Phones *p) {
    int count = 0;
    for (int i = 0; i < p->most; i++) {
        count += p->players[i].here;
    }
    return count;
}
