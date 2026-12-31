/**
 * @file web.h
 * @brief A very small web server, inside the game: it gives some pages, and talks with whoever has opened them. For the network of a house.
 *
 * Only whoever knows its secret gets anything: it is in the address, and goes in the code that is scanned. It never waits, and it has an end
 * for everything: how many can be connected, how long what they say is, and how long they can say nothing. It uses nothing of the engine.
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/** The most that can be connected at once. */
#define WEB_MOST 48
/** The longest that they can say, in bytes. */
#define WEB_LONG 1000

/** @brief A page, or anything that it needs. */
typedef struct {
    const char *path; ///< after the secret: "" is the first one, and the others are like "face.png"
    const char *kind; ///< such as "text/html; charset=utf-8"
    const void *data; ///< what it says; it has to last
    int size; ///< how long it is
} WebPage;

/** @brief What has happened. */
typedef enum {
    WEB_NOTHING, ///< nothing else for now
    WEB_CAME, ///< somebody has opened the page, and can be talked to
    WEB_SAID, ///< they have said something
    WEB_LEFT, ///< they are not there any more
} WebEvent;

/** @brief A server. */
typedef struct Web Web;

/**
 * @brief Opens it.
 * @param port the door; if it is taken, the next ones are tried
 * @param only_here for tests: only for this computer
 * @param secret what the address has to have, of letters and digits
 * @param pages what it gives, which has to last
 * @param count how many pages
 * @return NULL if it cannot be
 */
Web *web_new(uint16_t port, bool only_here, const char *secret, const WebPage *pages, int count);
void web_free(Web *web); ///< closes it
uint16_t web_port(const Web *web); ///< the door that it has in the end
void web_update(Web *web, float dt); ///< once per picture: reads what has arrived, and sends what is waiting
/** What has happened since web_update(), one thing after another. `text` ends in 0, and is what they have said. */
WebEvent web_next(Web *web, int *who, char *text, int room);
bool web_say(Web *web, int who, const char *text); ///< tells something to one of them; false if they are not there
void web_close(Web *web, int who); ///< lets one of them go
