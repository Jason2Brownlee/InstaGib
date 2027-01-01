[[![InstaGib — Quake deathmatch with bots by Jason Brownlee](images/InstaGib-Social.jpg)](https://github.com/Jason2Brownlee/InstaGib/releases)](https://youtu.be/mwRDRkEtgZM?si=Zsnu6gtAvJG_Mvze)

# InstaGib

**Jump into a quick round of Quake with bots. One hit and you're gibs.**

- Fire a blue rail straight through a line of opponents.
- See the rail launcher in everyone's hands. Dark charge bars mean they've just fired.
- Unlimited ammo. No pickups. Respawn in 0.8 seconds.
- Hear who's on a killing streak, even around the corner.
- First to 15 frags wins. Five minutes per round. DM1 through DM6 on repeat.

**[Watch Teaser](https://youtu.be/mwRDRkEtgZM?si=Zsnu6gtAvJG_Mvze)** | **[Watch Trailer](https://youtu.be/3mQPw1e00LE?si=z3s8NuMartMd-Ihc)** | **[Download InstaGib](https://github.com/Jason2Brownlee/InstaGib/releases)** | **[Installation and configuration](readme.txt)**

<details>
<summary>Build and release</summary>


Copy [local.mk.example](local.mk.example) to `local.mk` to change paths, resolution or match settings. Make uses FTEQCC from your PATH or builds it locally. On macOS, install the Command Line Tools with `xcode-select --install` if needed.

```sh
make build       # Compile build/progs.dat
make assets      # Rebuild models, sprites and weapon sounds (optional)
make sounds      # Rebuild just the six weapon sounds
make run         # Play in a 1280x720 window
make play        # Play fullscreen at 1920x1080
make snapshot    # Zip the complete source project
make release     # Zip the playable mod with QuakeC source
make clean       # Remove build/ and dist/
```

The mod targets deathmatch. Stock monsters and pickups are discarded when a map loads. The six DM waypoint sets are compiled into the game.

The finished assets in `progs/` and `sound/instagib/` are ready to use. Only `make assets` needs the original player model from `$(QUAKE_DIR)/id1/pak0.pak`. The three recordings in `assets/audio/` feed `src/sound.c`. Each produces a short bot shot and a player shot with a recharge. The project snapshot includes these recordings and the C generators. The playable release includes the finished assets and QuakeC.

To release, set `VERSION` in [Makefile](Makefile), run `make release`, then commit and push. [Create a GitHub release](https://github.com/Jason2Brownlee/InstaGib/releases/new) tagged `v<VERSION>` and attach `dist/instagib-<VERSION>.zip`.

</details>

## Credits

- [Jason Brownlee](https://jasonbrownlee.me) · [jason.brownlee05@gmail.com](mailto:jason.brownlee05@gmail.com).
- id Software — [QuakeC 1.06](https://github.com/Jason2Brownlee/QuakeOfficialArchive/blob/main/bin/progs106.zip). The player body and animations in `progs/w_rail.mdl` come from the original `player.mdl`.
- Ryan "FrikaC" Smith — [FrikBot X (FBXc)](https://github.com/Jason2Brownlee/QuakeBotArchive/blob/main/bin/fbxc.zip), adapted for InstaGib. Includes the six bundled DM waypoint sets, with credits to Electro and FrikaC. Original notices are in [src/frikbot](src/frikbot).
- MDQNet's QuakeWorld VWep 1.3 (1999) — the idea of one complete player model per visible weapon. Studied through Ryan "FrikaC" Smith's [FrikBot for QW VWep](https://github.com/Jason2Brownlee/QuakeBotArchive/blob/main/bin/frikvwep.zip). InstaGib's version is new and uses no VWep code or models.
