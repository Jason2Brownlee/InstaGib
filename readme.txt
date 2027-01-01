INSTAGIB 0.1.0
Quake deathmatch with bots by Jason Brownlee
https://github.com/Jason2Brownlee/InstaGib

One shot. Nine bots. No pickups. Put a rail through a whole line of
opponents. The announcer calls your best shots and killing streaks.

PLAY

Download the release from https://github.com/Jason2Brownlee/InstaGib/releases
and unzip it into your registered Quake folder. You should have id1/
and instagib/ side by side, with progs.dat inside instagib/.

Start QuakeSpasm with these arguments:
    -game instagib -listen 16 -nolan

DM1 starts automatically. Hold fire for a shot every 0.75 seconds.
You respawn automatically. First to 30 frags wins, or highest score
after five minutes. The scoreboard stays up for five seconds, then
the next map starts. After DM6 it's back to DM1.

OPTIONS

Open the console with ~ and type a command.

    addbot       Add a bot (impulse 100)
    removebot    Remove a bot (impulse 102)
    botcam       Watch the next bot, then cycle back to play (impulse 103)

    temp1 9      Bots at map start, from 0 to 15
    skill 2      Bot skill, from 0 (easy) to 3 (nightmare)
    fraglimit 30 Frags to win, or 0 for no limit
    timelimit 5  Minutes per map, or 0 for no limit
    restart      Restart with the new bot count and skill
    map dm4      Jump straight to DM4

Edit instagib/autoexec.cfg to keep your preferences between sessions.

CREDITS

Jason Brownlee - https://jasonbrownlee.me - jason.brownlee05@gmail.com
Announcer clips from Jason Brownlee's Gib Rush.
QuakeC 1.06 by id Software (progs106.zip).
FrikBot X by Ryan "FrikaC" Smith (fbxc.zip), adapted for InstaGib.
The DM1-DM6 waypoints come from FBXc, with credits to Electro and FrikaC.
Source and original FrikBot notices are included in src/.
