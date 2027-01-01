[![InstaGib — Quake deathmatch with bots by Jason Brownlee](images/InstaGib.png)](https://github.com/Jason2Brownlee/InstaGib/releases)

# InstaGib

- You against nine bots. First to 30 frags or five minutes. DM1 through DM6 on repeat.
- One launcher. Unlimited ammo. No pickups. One hit and you're gibs.
- Line up two opponents and put a rail through both. Watch the sparks hang in the air.
- Nine flying gibs and a head. You're back in 0.8 seconds.
- An announcer calls your streaks, long shots and multikills.

## Play

1. [Download the release ZIP](https://github.com/Jason2Brownlee/InstaGib/releases) and unzip it beside `id1` in your registered Quake folder.
2. Start QuakeSpasm with `-game instagib -listen 16 -nolan`. The match starts automatically.

Open the console with **~**. Type `addbot`, `removebot` or `botcam`. For an easier match, try `skill 1`, `temp1 5`, then `restart`. To keep your settings, edit [autoexec.cfg](autoexec.cfg). [Full controls](readme.txt).

## Develop

Copy [local.mk.example](local.mk.example) to `local.mk` to change paths, resolution or match settings. Make uses FTEQCC from your PATH or builds it locally. On macOS, install the Command Line Tools with `xcode-select --install` if needed.

```sh
make build       # Compile build/progs.dat
make run         # Play in a 1280x720 window
make play        # Play fullscreen at 1920x1080
make snapshot    # Zip the complete source project
make release     # Zip the playable mod with source
make clean       # Remove build/ and dist/
```

To release, set `VERSION` in [Makefile](Makefile), run `make release`, then commit and push. [Create a GitHub release](https://github.com/Jason2Brownlee/InstaGib/releases/new) tagged `v<VERSION>` and attach `dist/instagib-<VERSION>.zip`.

## Credits

- [Jason Brownlee](https://jasonbrownlee.me) · [jason.brownlee05@gmail.com](mailto:jason.brownlee05@gmail.com) · Announcer clips from [Gib Rush](https://github.com/Jason2Brownlee/GibRush).
- id Software — [QuakeC 1.06](https://github.com/Jason2Brownlee/QuakeOfficialArchive/blob/main/bin/progs106.zip).
- Ryan "FrikaC" Smith — [FrikBot X (FBXc)](https://github.com/Jason2Brownlee/QuakeBotArchive/blob/main/bin/fbxc.zip), adapted for InstaGib. Includes the six bundled DM waypoint sets, with credits to Electro and FrikaC. Original notices are in [src/frikbot](src/frikbot).
