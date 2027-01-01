// InstaGib for NetQuake, by Jason Brownlee

float intermission_running, intermission_exittime;
string nextmap;
float IG_CYCLE = 0.75;
float ig_bot_marks, ig_quip_at, ig_last_quip;
.vector ig_normal;
.float ig_bot_mark;
float ig_next_bot, ig_filling, ig_intro_at;
entity ig_host;
float TE_BEAM = 13;
float IG_CHAN_AWARD = 5;
float IG_CHAN_INTRO = 6;
.float ig_last_shot, ig_award_until;

// scratch2 persists between rounds. Choose uniformly from the other
// options, with no retry loop even if two levels get the same RNG seed.
float(float count, float previous) IG_Choose =
{
    local float n;
    if (previous < 1 || previous > count)
        previous = 0;
    n = count;
    if (previous)
        n = n - 1;
    n = 1 + floor(random() * 0.99999 * n);
    if (previous && n >= previous)
        n = n + 1;
    return n;
};

void(entity host) IG_Opening =
{
    local float pick;
    local string clip;
    pick = IG_Choose(10, cvar("scratch2"));
    cvar_set("scratch2", ftos(pick));
    if (pick == 1) clip = "instagib/getgibs.wav";
    else if (pick == 2) clip = "instagib/rain.wav";
    else if (pick == 3) clip = "instagib/hardway.wav";
    else if (pick == 4) clip = "instagib/capital.wav";
    else if (pick == 5) clip = "instagib/oneshot.wav";
    else if (pick == 6) clip = "instagib/lineup.wav";
    else if (pick == 7) clip = "instagib/welcome.wav";
    else if (pick == 8) clip = "instagib/crowd.wav";
    else if (pick == 9) clip = "instagib/ready.wav";
    else clip = "instagib/count.wav";
    // Keep the map introduction global and out of bot hearing logic.
    frik_sound(host, IG_CHAN_INTRO, clip, 1, ATTN_NONE);
};

void() IG_Init =
{
    ig_quip_at = time + 12 + random() * 7;
    precache_sound("instagib/ludicrous.wav");
    precache_sound("instagib/holycrap.wav");
    precache_sound("instagib/dude.wav");
    precache_model("progs/igmark.spr");
    ig_filling = TRUE;
    ig_next_bot = time + 0.65;

    precache_model("progs/beam.mdl");
    precache_model("progs/igflash.spr");
    precache_sound("instagib/rail1.wav");
    precache_sound("instagib/rail2.wav");
    precache_sound("instagib/rail3.wav");
    precache_sound("instagib/blast1.wav");
    precache_sound("instagib/blast2.wav");
    precache_sound("instagib/blast3.wav");
    precache_sound("instagib/getgibs.wav");
    precache_sound("instagib/rain.wav");
    precache_sound("instagib/hardway.wav");
    precache_sound("instagib/capital.wav");
    precache_sound("instagib/oneshot.wav");
    precache_sound("instagib/lineup.wav");
    precache_sound("instagib/welcome.wav");
    precache_sound("instagib/crowd.wav");
    precache_sound("instagib/ready.wav");
    precache_sound("instagib/count.wav");
    precache_sound("instagib/multi.wav");
    precache_sound("instagib/ultra.wav");
    precache_sound("instagib/rampage.wav");
    precache_sound("instagib/domination.wav");
    precache_sound("instagib/unstoppable.wav");
    precache_sound("instagib/godlike.wav");
    precache_sound("instagib/carnage.wav");
};

string() IG_NextMap =
{
    if (mapname == "dm1") return "dm2";
    if (mapname == "dm2") return "dm3";
    if (mapname == "dm3") return "dm4";
    if (mapname == "dm4") return "dm5";
    if (mapname == "dm5") return "dm6";
    return "dm1";
};

void() IG_Frame =
{
    if (intermission_running)
    {
        if (time >= intermission_exittime)
        {
            intermission_exittime = time + 60;
            changelevel(nextmap);
        }
        return;
    }

    BotFrame();

    // Keep the introduction centered on the first human, even if a
    // bot has joined the front of the player list during sign-on.
    if (!ig_intro_at && player_head && player_head.ishuman)
    {
        ig_host = player_head;
        ig_intro_at = time + 0.35;
    }
    if (ig_intro_at > 0 && time >= ig_intro_at)
    {
        IG_Opening(ig_host);
        ig_intro_at = -1;
    }

    // Wait for a real player, then stagger connections. Leave manual
    // impulse changes alone once the initial roster has arrived.
    if (!ig_filling || !ig_host || time < ig_next_bot || gameover)
        return;
    if (bot_count >= floor(cvar("scratch1")) || ClientNextAvailable() < 0)
    {
        ig_filling = FALSE;
        return;
    }
    BotConnect(0, 0, skill);
    ig_next_bot = time + 0.22;
};

// Pick a random free start, falling back to the least crowded one.
entity() IG_SpawnPoint =
{
    local entity spot, best, p;
    local float nearest, distance, score, top;
    spot = find(world, classname, "info_player_deathmatch");
    while (spot)
    {
        nearest = 192;
        p = player_head;
        while (p)
        {
            if (p != self && p.health > 0)
            {
                distance = vlen(p.origin - spot.origin);
                if (distance < nearest)
                    nearest = distance;
            }
            p = p._next;
        }
        score = nearest + random() * 8;
        if (!best || score > top)
        {
            best = spot;
            top = score;
        }
        spot = find(spot, classname, "info_player_deathmatch");
    }
    return best;
};

// Use one edict for the flash and the scorch. Only bot marks share
// a budget. Each player's firing interval already limits their marks.
void() IG_Cool =
{
    if (self.frame >= 2)
    {
        if (self.ig_bot_mark)
            ig_bot_marks = ig_bot_marks - 1;
        remove(self);
        return;
    }
    self.frame = self.frame + 1;
    self.nextthink = time + 1.1;
};

void(entity mark) IG_Mark =
{
    if (mark.ig_normal == '0 0 0' || (mark.ig_bot_mark && ig_bot_marks >= 4))
    {
        remove(mark);
        return;
    }
    if (mark.ig_bot_mark)
        ig_bot_marks = ig_bot_marks + 1;
    // SPR_ORIENTED uses the camera's winding. Its forward axis must
    // point INTO the wall, while the origin sits just OUTSIDE it.
    mark.angles = vectoangles(mark.ig_normal * -1);
    mark.angles_x = 0 - mark.angles_x;
    mark.frame = 0;
    setmodel(mark, "progs/igmark.spr");
    setsize(mark, '0 0 0', '0 0 0');
    setorigin(mark, mark.pos1 + mark.ig_normal * 0.875);
    mark.think = IG_Cool;
    mark.nextthink = time + 1.3;
};

void() IG_FlashFrame =
{
    if (self.frame >= 4)
    {
        IG_Mark(self);
        return;
    }
    self.frame = self.frame + 1;
    self.nextthink = time + 0.045;
};

void(vector impact, vector surface, vector normal, float closeup) IG_Flash =
{
    local entity flash;
    flash = spawn();
    flash.ig_normal = normal;
    flash.ig_bot_mark = !self.ishuman;
    flash.pos1 = surface;
    flash.classname = "ig_flash";
    flash.movetype = MOVETYPE_NONE;
    flash.solid = SOLID_NOT;
    // At point-blank range the full flash would cover the screen.
    if (closeup)
    {
        IG_Mark(flash);
        return;
    }
    setmodel(flash, "progs/igflash.spr");
    setsize(flash, '0 0 0', '0 0 0');
    setorigin(flash, impact);
    flash.think = IG_FlashFrame;
    flash.nextthink = time + 0.045;
};

// QuakeSpasm repeats beam.mdl every 30 units for 0.2 s. A unique ID
// outside player slots keeps the trail fixed even as the shooter moves.
void(vector start, vector finish, vector dir, float wall, vector normal) IG_Trail =
{
    local vector step, pos;
    local float i, count, length;
    length = vlen(finish - start);
    if (length < 14)
    {
        if (wall && normal != '0 0 0' && pointcontents(finish + dir * 2) != CONTENT_SKY)
            IG_Flash(finish, finish, normal, TRUE);
        return;
    }

    WriteByte(MSG_BROADCAST, SVC_TEMPENTITY);
    WriteByte(MSG_BROADCAST, TE_BEAM);
    WriteShort(MSG_BROADCAST, 1000 + self.b_clientno);
    WriteCoord(MSG_BROADCAST, start_x);
    WriteCoord(MSG_BROADCAST, start_y);
    WriteCoord(MSG_BROADCAST, start_z);
    WriteCoord(MSG_BROADCAST, finish_x);
    WriteCoord(MSG_BROADCAST, finish_y);
    WriteCoord(MSG_BROADCAST, finish_z);

    // Quake chooses an eight-color range for each particle effect.
    // Alternate cool white sparks with blue, drifting apart as they die.
    count = 1 + floor(length / 38);
    if (count > 5) count = 5;
    step = (finish - start) * (1 / count);
    for (i = 1; i < count; i = i + 1)
    {
        pos = start + step * i;
        if (i & 1)
            particle(pos, '0 0 1.5', 208, 5);
        else
            particle(pos, '0 0 -1', 32, 4);
    }
    if (!wall || pointcontents(finish + dir * 2) == CONTENT_SKY)
        return;
    pos = finish - dir * 4;
    particle(pos, dir * -3, 208, 9);
    particle(pos, dir * -1, 32, 5);
    if (length > 100 || normal != '0 0 0')
        IG_Flash(pos, finish, normal, length <= 100);
};

void() IG_ShotSound =
{
    local string clip;
    self.ig_last_shot = IG_Choose(3, self.ig_last_shot);
    // Player clips include the recharge. Bot blasts stop at the tail
    // of the impact so a packed room never fills with charging tones.
    if (self.ishuman)
    {
        if (self.ig_last_shot == 1) clip = "instagib/rail1.wav";
        else if (self.ig_last_shot == 2) clip = "instagib/rail2.wav";
        else clip = "instagib/rail3.wav";
        sound(self, CHAN_WEAPON, clip, 1, ATTN_NORM);
    }
    else
    {
        if (self.ig_last_shot == 1) clip = "instagib/blast1.wav";
        else if (self.ig_last_shot == 2) clip = "instagib/blast2.wav";
        else clip = "instagib/blast3.wav";
        sound(self, CHAN_WEAPON, clip, 0.68, ATTN_NORM);
    }
};

// Position every award on its shooter. A dedicated channel keeps it
// independent of weapon fire and pain sounds. Only the owner sees text.
void(string message, string clip) IG_Announce =
{
    if (ig_quip_at < time + 2) ig_quip_at = time + 2;
    if (self.ishuman)
        centerprint(self, message);
    sound(self, IG_CHAN_AWARD, clip, 1, 0.45);
    self.ig_award_until = time + 1.45;
};

// Quips fill gaps between awards, never the opening or the winning frag.
void() IG_Quip =
{
    local string clip;
    local float limit;
    if (time < ig_quip_at || random() > 0.42)
        return;
    limit = cvar("fraglimit");
    if (limit && self.frags >= limit)
        return;
    ig_last_quip = IG_Choose(3, ig_last_quip);
    if (ig_last_quip == 1) clip = "instagib/ludicrous.wav";
    else if (ig_last_quip == 2) clip = "instagib/holycrap.wav";
    else clip = "instagib/dude.wav";
    frik_sound(ig_host, IG_CHAN_INTRO, clip, 0.82, ATTN_NONE);
    ig_quip_at = time + 18 + random() * 12;
};

void(float kills, float distance) IG_Award =
{
    local float before, streak;
    if (!kills)
        return;
    before = self.ig_streak;
    streak = before + kills;
    self.ig_streak = streak;

    // Count thresholds crossed by a penetrating shot as well.
    if (streak >= 10 && floor(streak / 5) > floor(before / 5))
        IG_Announce("GODLIKE!", "instagib/godlike.wav");
    else if (before < 7 && streak >= 7)
        IG_Announce("UNSTOPPABLE!", "instagib/unstoppable.wav");
    else if (before < 5 && streak >= 5)
        IG_Announce("DOMINATION!", "instagib/domination.wav");
    else if (kills >= 3)
        IG_Announce("ULTRA KILL!\nThree or more in one shot", "instagib/ultra.wav");
    else if (before < 3 && streak >= 3)
        IG_Announce("RAMPAGE!", "instagib/rampage.wav");
    else if (kills == 2)
        IG_Announce("DOUBLE RAIL!\nTwo with one shot", "instagib/multi.wav");
    else if (time >= self.ig_award_until)
    {
        if (distance >= 900)
            IG_Announce("LONG SHOT!", "instagib/carnage.wav");
        else if (self.ig_lastkill && time - self.ig_lastkill < 1.6)
            IG_Announce("MULTI KILL!", "instagib/multi.wav");
        else if (ig_host)
            IG_Quip();
    }
    self.ig_lastkill = time;
};

void() IG_Fire =
{
    local entity hit;
    local vector eye, muzzle, dir, finish, cursor, endpoint, normal;
    local float kills, distance, wall;

    self.attack_finished = time + IG_CYCLE;
    IG_ShotSound();
    self.punchangle_x = -5;
    eye = self.origin + self.view_ofs;
    makevectors(self.v_angle);
    dir = v_forward;
    muzzle = eye + dir * 12 - v_up * 10;
    finish = eye + dir * 8192;
    cursor = eye;
    kills = 0;
    distance = 0;

    // A gibbed player becomes non-solid immediately. Trace again from
    // the impact, stopping at world geometry, switches or a surviving hit.
    while (kills < 16)
    {
        traceline(cursor, finish, FALSE, self);
        wall = trace_fraction < 1;
        hit = trace_ent;
        endpoint = trace_endpos;
        normal = '0 0 0';
        if (wall && !trace_startsolid && (hit == world || hit.classname == "func_wall"))
            normal = trace_plane_normal;
        if (!hit.takedamage)
            break;
        if (hit.classname != "player")
        {
            T_Damage(hit, self, self, 200);
            break;
        }
        if (hit.health <= 0)
            break;
        T_Damage(hit, self, self, 200);
        if (hit.health > 0 || hit.solid != SOLID_NOT)
            break;
        kills = kills + 1;
        distance = vlen(endpoint - eye);
        cursor = endpoint;
    }
    IG_Trail(muzzle, endpoint, dir, wall, normal);
    IG_Award(kills, distance);
};
