# Quake Chosen

**Quake, Quake II and Quake III Arena with online lobbies through a server of their own (no port
forwarding) and bots**: the idea of [NotBlood Chosen](https://github.com/AdrianPol-projects/NotBlood-Chosen),
Duke3D Chosen and Half-Life Chosen, for the three Quakes.

The three games have three different engines, so Quake Chosen is three programs in one download, each
built on the best maintained source port of its game. They share the lobby code
(`common/chosen/`, the same relay protocol as every Chosen port) and the public server
**quake.pi-mole.com** (live view of the games in the browser); a lobby only lists games of the same
Quake and game folder.

| | Engine | Bots | Your game files |
| --- | --- | --- | --- |
| `quake1/` | [QuakeSpasm](https://github.com/sezero/quakespasm) 0.97 | new, in the engine (`quake1/Quake/ch_bot.c`): they work with id1 and with mods | `id1/pak0.pak`, `pak1.pak` next to `quakespasm` |
| `quake2/` | [Yamagi Quake II](https://github.com/yquake2/yquake2) | [3rd Zigock Bot II](https://github.com/yquake2/3zb2) (game folder `3zb2`, included) | `baseq2/pak0.pak` ... |
| `quake3/` | [ioquake3](https://github.com/ioquake/ioq3) | Quake III's own bots | `baseq3/pak0.pk3` ... `pak8.pk3` |

Steam and GOG versions have all of these files. The shareware Quake (`pak0.pak` only) works for Quake 1.

## Online

**Quake III Arena:** main menu > **ONLINE**: lobby name, map, players, bots, password and server, then
HOST A LOBBY, or FIND LOBBIES and click one to join (the page is a new `ui.qvm` in
`baseq3/zz-quake3-chosen-ui.pk3`, loaded after Quake III's own menus).

**Quake:** Multiplayer > **ONLINE LOBBIES**: map, players and bots (left/right), Host a lobby, Find
lobbies, then Enter on a lobby to join it.

**Quake II:** Multiplayer > **online lobbies**: map, players, bots (the 3ZB2 bots), host a lobby, find
lobbies, then pick one to join.

**The console** (`~`) in all three does the same:

```
online_host "Friday frags" [map] [players] [bots]   opens a lobby and starts a deathmatch server
                                                    (Quake: dm4, Quake II: q2dm1, Quake III: q3dm17)
online_join "Friday frags"      joins it through the relay
online_list                     the open lobbies of this game
online_say hi                   chat to everybody in the lobby
online_leave, online_status
online_server ADDRESS           your own relay (empty: the public quake.pi-mole.com)
online_key KEY                  its key; online_password PW for a private lobby
```

The game's UDP traffic travels through the relay (NotBlood Chosen's `server/`, see its SERVER.md), so
the host needs no open ports. People can join while the game runs.

## Public online lobbies

Anybody can play online, with no account, no key and no port forwarding: the public server
**[quake.pi-mole.com](https://quake.pi-mole.com/)** keeps a list of lobbies that everyone sees and can join. Desktop and browser players play
together (everybody needs the same version).

- **Host a lobby:** the game's ONLINE menu (see above), or the console: `online_host "name" [map] [players] [bots]`. In a web browser: open **https://quake.pi-mole.com/play/** and choose Quake, Quake II or Quake III, pick your game files once
  (they stay in the browser), then host the same way.
- **Join a lobby:** the ONLINE menu's lobby list, or the console: `online_list`, then `online_join "name"`. Or open **https://quake.pi-mole.com/**, the live page with every lobby, and click
  **Join in browser** under one: the game starts in the browser and goes straight into that lobby.
- **Lobby settings** (the host):
  - **Password** (optional): makes the lobby private: only players who type the same password get in.
  - **Join during game:** *anybody* can join the running game, *the host lets them in* (each player waits until
    you answer: `online_allow` / `online_deny` in the console), or *locked* (nobody new gets in).
    Console: `online_join_policy open|ask|closed`; password: `online_password PW`.
- **Limits:** the server is a small Raspberry Pi, so it runs at most **4 public lobbies of this game at once**
  (and a limited number of players). When they are all taken, a new lobby says the server is busy: try again later.
  Whoever has the server's **key** (`online_key KEY`) can always host and connect, even when the public slots are full.
  On the server's page the small **Key** button at the top takes the key: the page then also lists the priority
  lobbies (hosted with the key), and the browser game started from that page uses the key too.


## In a web browser

Every Quake Chosen server (the relay) serves the three games at `/play/`: Quake (QuakeSpasm on WebGL
through gl4es), Quake II (Yamagi Quake II, software renderer; the game code and the renderer are
WebAssembly side modules, the 3zb2 bots included) and Quake III Arena (ioquake3's own web build). Pick your
game files once; they stay in the browser, nothing is uploaded. Online lobbies go through the server's
WebSocket. Built by `scripts/build-web.sh` (Emscripten).

## Co-op saves

- **Quake:** in a co-op network game SAVE (the menu or `save name`) writes `name.coop` with the map and
  every player's carried gear (Quake's own level-change data, so mods work too). `load name` starts that
  map again (the players already in the game stay connected) and everybody who was in the save gets
  their gear back when they spawn, also players who join later.
- **Quake II:** Yamagi Quake II saves co-op games itself (`save`/`load`, the menus).
- **Quake III:** has no co-op.

## Bots

- **Quake:** `bot_quota N` keeps N bots in the game (also after a map change; a player who joins a full
  game takes a bot's place), `bot_skill 0-3`, `bot_add`, `bot_kick`. They pick the weapon for the
  distance, aim with errors that shrink with skill, strafe, jump, swim, avoid lava, slime and pits,
  pick up weapons, ammo, health and armor, follow you in co-op and come back after dying. Tested on a
  headless server with the shareware data: they roam, fight and survive map changes.
- **Quake II:** the 3ZB2 bots: `sv spb N` adds N, `sv rmb N` removes them (route files for the id maps
  are in `3zb2/chdtm`). `online_host` with bots starts the `3zb2` game; players who join switch to it
  by themselves.
- **Quake III:** `addbot NAME SKILL` or `bot_minplayers N`; `online_host` with bots sets
  `bot_minplayers`, so bots leave as people come.

> **Status: test builds** (Windows x64 for now) from `.github/workflows/build.yml`
> (`scripts/build.sh`); versions are on [Releases](https://github.com/AdrianPol-projects/Quake-Chosen/releases).
> The lobby code is tested against a real relay on every build; the Quake 1 bots ran on a headless
> server; nothing has been played online between two machines yet.

## Next

1. Play it: online games with bots between two machines, in all three.
2. Android and the web version.

## Licenses

QuakeSpasm, Yamagi Quake II and ioquake3: GPL 2 (their `LICENSE`/`COPYING` files). 3ZB2: id
Software's Limited Program Source Code License (`quake2-3zb2/LICENSE`). Quake Chosen's own files: MIT
(`common/chosen/LICENSE`). No game data is included. Quake is a trademark of id Software; this project
isn't made or endorsed by id Software.

Upstream versions: `REVISIONS`.
