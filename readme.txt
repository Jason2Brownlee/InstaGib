INSTAGIB 0.1.7
Quake deathmatch with bots by Jason Brownlee
https://github.com/Jason2Brownlee/InstaGib

Jump into a quick round of Quake with bots. One hit and you're gibs.

Line up your shots to rail several opponents at once. Hear the
announcer call a killing streak from across the arena.

PLAY

Download the release from https://github.com/Jason2Brownlee/InstaGib/releases
and unzip it into your registered Quake folder. You should have id1/
and instagib/ side by side, with progs.dat inside instagib/.

Start QuakeSpasm with these arguments:
    -game instagib -listen 16 -nolan

DM1 starts automatically. Hold fire for a shot every 0.75 seconds.
Watch the blue bars on the gun or the ammo counter. When all five bars
light up and the counter hits 100, you're ready to fire again. Listen
for the buzz climbing back to pitch. Other players carry the same gun,
and its bars go dark when they fire. You respawn automatically. First
to 15 frags wins, or highest score after five minutes. The scoreboard
stays up for five seconds, then the next map starts. After DM6 it's
back to DM1.

OPTIONS

Open the console with ~ and type a command.

    addbot       Add a bot (impulse 100)
    removebot    Remove a bot (impulse 102)
    botcam       Watch the next bot, then cycle back to play (impulse 103)

    skill 1      Bot skill, from 0 (easy) to 3 (nightmare)
    scratch3 12  Bot decisions per second, from 8 to 30
    fraglimit 15 Frags to win, or 0 for no limit
    timelimit 5  Minutes per map, or 0 for no limit
    restart      Restart the map with the new skill
    map dm4      Jump straight to DM4

Edit instagib/autoexec.cfg to keep your preferences between sessions.

CREDITS

Jason Brownlee - https://jasonbrownlee.me - jason.brownlee05@gmail.com
QuakeC 1.06 by id Software (progs106.zip).
Player body and animations in progs/w_rail.mdl by id Software, from the
original player.mdl. For use with registered Quake.
Visible weapon idea from QuakeWorld VWep 1.3 by MDQNet (1999), studied
through FrikaC's FrikBot for QW VWep (frikvwep.zip). InstaGib's version
is new and uses no VWep code or models.
FrikBot X by Ryan "FrikaC" Smith (fbxc.zip), adapted for InstaGib.
The DM1-DM6 waypoints come from FBXc, with credits to Electro and FrikaC.
QuakeC source and original FrikBot notices are included in src/.
