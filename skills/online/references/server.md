# A server of your own

It is only needed for codes, the list of open rooms, quick matches, and for those whose routers do not let them connect. It introduces the players; they play directly and, if there is no way, through it. It has no database, no accounts and nothing to keep: if it is closed, only the rooms are lost.

**It belongs to somebody.** Ask whose it is, where it goes and who pays, before anything else. Never use the computer of somebody for this without their yes, and never write their address in a document or in a place that everybody can see.

## What it needs

Any Linux with an address that can be reached from outside, and one UDP port, 27450. It takes 2 MB of memory. What goes through it directly between players costs nothing; what it passes on is limited to 128 KB a second for each pair.

## Try it here first

```sh
cmake --build --preset default --target meet
./build/modules/online/meet 27450 here
```

With `here`, nobody outside the computer can get to it. Then the game, with `.server = "localhost"`. In `examples/tag` it is enough with the variable `TAG_SERVER=localhost`.

## Put it there

It is two files of C and needs nothing else:

```sh
cc -O2 modules/online/server/meet.c modules/online/udp.c -o meet
sudo install meet /usr/local/bin/meet
```

`/etc/systemd/system/meet.service`, so that it starts on its own, and with a user that cannot touch anything:

```ini
[Unit]
Description=Where the players meet
After=network-online.target
Wants=network-online.target

[Service]
ExecStart=/usr/local/bin/meet 27450
DynamicUser=yes
ProtectSystem=strict
ProtectHome=yes
PrivateDevices=yes
NoNewPrivileges=yes
MemoryMax=64M
Restart=always
RestartSec=2

[Install]
WantedBy=multi-user.target
```

```sh
sudo systemctl enable --now meet
sudo ufw allow 27450/udp        # or the same in the panel of the provider: nearly always both
```

If it does not answer, it is nearly always the port: it has to be **UDP**, and open in the panel of the provider and in the system.

In the game, a name and not a number, so that it can be moved to another computer: `.server = "meet.example.org"`.

## What it does to protect itself

- Nobody gets an answer longer than their question without having proved that they are where they say, so it cannot be used to flood somebody else.
- It limits how much each address asks, how many rooms it opens and how much is passed on.
- It only passes on what comes from the two that it has introduced.

- What the players say goes encrypted between them, and the server cannot read it.

What it does not do: it does not know who anybody is, it does not throw out whoever cheats, and what is asked to the server itself, such as the names of the rooms and their codes, goes open. A big game needs more than this.

## When it grows

It has room for 4096 rooms at once. But it is still the host who has the game: if you need a match to go on without the host, or to trust nobody, what you need is a dedicated server of your game, with its rules and without a screen. That is another program: the same rules, `online_host()` and nobody playing in it.
