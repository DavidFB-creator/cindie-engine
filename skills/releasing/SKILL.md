---
name: releasing
description: Takes a finished game made with C-Indie Engine to people - itch.io or Steam, in which order and how long before, the page, its pictures, a trailer, a demo, the price, and honest sums of how many could be sold. Use it when a game is nearly finished and somebody asks how to publish it, sell it or make it known, when they need a page, a cover or a trailer, or to know whether it makes sense to sell it.
license: MIT
---

# Giving it to people

**Publishing, paying, signing and writing to people is for the person, and never for an agent.** You prepare everything, check it, and say what has to be pressed and where. What is here about shops is from **1 January 2027**: look at their pages again before promising anything.

## First: where

| | |
|---|---|
| a free one, a first one, one made in a weekend | itch.io. A page, a cover and some pictures: an afternoon |
| to sell it | Steam, and count in months: opening the account and letting people know are slow |

Not needed for a small game: paid adverts, a trailer with a story, or a demo of something that lasts five minutes.

`package` leaves the file that is uploaded, and opens it in a clean folder.

## itch.io

1. A cover of 630 x 500, which is the only thing that is seen in the lists.
2. From 3 to 5 pictures, and a short film of somebody playing.
3. In two lines: what one does, and with what it is played.
4. A file for each system, with its name. Say if something was made by an AI: they ask.

## Steam, backwards from the day

| Months before | |
|---|---|
| 9 | open the account, pay the 100 dollars, and give the papers. In November 2026 it took some 47 days to be checked |
| 6 | the page, as "coming soon", with its trailer. At least two weeks are asked for; those who study it say six months |
| 5 | the demo, when strangers finish it without help |
| 4 to 2 | festivals about your kind of game, and writing to people who play that kind, one by one |
| 2 | the date. And the last Next Fest before it: each game has only one. The next is from 14 to 21 June 2027; the one of February was cancelled |
| 1 | the game, to be looked at: in November 2026, some 15 days |
| 0 | a weekday, 10 % off, and nothing else to do that week but to answer and to fix |

## The page

- **What kind of game it is has to be known from one picture.** It decides more than all the rest. Put yours among the ten that sell best of its kind: does it belong there, and is it told apart?
- **The small picture is seen at 120 x 45.** The name fills nearly all of it. Nothing but the name can be written on those pictures.
- Five pictures or more of 1920 x 1080, all of them playing, and each one of something different. `--shot` makes them.
- **The trailer begins with somebody playing.** No logo, no black, no story: a turn of the loop without its slow parts, in shots of 3 to 5 seconds, and with the points on the screen, because they say what kind of game it is. It has to be understood without sound. Under a minute and a half is enough if there is little to show.
- In the short text: what one does and what is special, in the first line. `writing` has how.
- 20 tags, and the first five are the ones that tell what it is.
- Only the languages and the systems that there really are.

## Sums, before getting excited

```
copies in the first week = people who have it in their list x 0.10 to 0.15
what is left             = copies x price / (1 + taxes) x 0.70, which is what Steam leaves, x 0.90, who gives it back
```

From one of 4.99, some 2.60 are left, before your own taxes. Of all the games of 2025, 3 in 100 got to a thousand opinions. With few hundreds in the list, it is not for living from it, and it is better to know it before. *Dream Warrior*, made by one person, published its numbers: 167 in the list, 107 copies, 120 dollars.

If it does not come out, the answer is nearly always a smaller game, or another kind, and not more adverts.

## What goes wrong nearly always

- **It goes out weeks late:** the account and the review were begun too late.
- **It is sent back:** it was built for testing, a language is missing, or nobody tried it on a clean computer.
- **Many see it, and nobody goes in:** the small picture does not say what kind of game it is.
- **Keys for "journalists":** nearly all those who ask are false. Answer to the address on their own page, and send one.
- **Asking for opinions inside the game,** or giving something for them: Steam does not let you.
- Who is paid to speak of it has to say so.

## Check it

- [ ] The exact size of each picture, and the small one at 120 x 45: can the name be read?
- [ ] The trailer at 0, 2 and 5 seconds: is somebody playing in the three?
- [ ] The same languages and systems on the page and in the file.
- [ ] It opens on a computer that is not yours.
- [ ] Five people who do not know it see the page for five seconds. **What does one do in this game?**
- [ ] Everything that is not yours is in `CREDITS.md`, with its licence.

From Steam: [pictures](https://partner.steamgames.com/doc/store/assets/standard) and [what cannot be on them](https://partner.steamgames.com/doc/store/assets/rules), [trailers](https://partner.steamgames.com/doc/store/trailer), [dates](https://partner.steamgames.com/doc/store/release_dates), [steps](https://partner.steamgames.com/doc/store/releasing), [Next Fest](https://partner.steamgames.com/doc/marketing/upcoming_events/nextfest), [discounts](https://partner.steamgames.com/doc/marketing/discounts) and [opinions](https://partner.steamgames.com/doc/store/reviews). From itch.io: [the first page](https://itch.io/docs/creators/getting-started). How long it takes and how much is sold: [How To Market A Game](https://howtomarketagame.com/2026/11/19/3-new-steam-tools/) and [its numbers](https://howtomarketagame.com/benchmarks/), and [GameDiscoverCo](https://newsletter.gamediscover.co/p/the-state-of-steam-wishlist-conversions). Trailers: [Derek Lieu](https://gamedeveloper.com/business/the-simplest-trailer-to-make-for-your-steam-page). And [Dream Warrior](https://high-tower-games.itch.io/dream-warrior/devlog/860725/dream-warrior-postmortem).

Also: `writing`, `art-direction` for the cover, `playtest` before the demo.
