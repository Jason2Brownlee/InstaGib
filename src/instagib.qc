// InstaGib for NetQuake, by Jason Brownlee

float intermission_running, intermission_exittime;
string nextmap;
float ig_next_bot, ig_filling;

void() IG_Init =
{
    ig_filling = TRUE;
    ig_next_bot = time + 0.65;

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

    // Wait for a real player, then stagger connections. Leave manual
    // impulse changes alone once the initial roster has arrived.
    if (!ig_filling || !player_head || time < ig_next_bot || gameover)
        return;
    if (bot_count >= floor(cvar("temp1")) || ClientNextAvailable() < 0)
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

// The engine displays the fixed bolt for 0.2 seconds. Give each shooter
// a separate beam ID outside the player slots so it stays where fired.
void(vector start, vector finish) IG_Trail =
{
    local vector step;
    local float i, count;
    WriteByte(MSG_BROADCAST, SVC_TEMPENTITY);
    WriteByte(MSG_BROADCAST, TE_LIGHTNING2);
    WriteShort(MSG_BROADCAST, 1000 + self.b_clientno);
    WriteCoord(MSG_BROADCAST, start_x);
    WriteCoord(MSG_BROADCAST, start_y);
    WriteCoord(MSG_BROADCAST, start_z);
    WriteCoord(MSG_BROADCAST, finish_x);
    WriteCoord(MSG_BROADCAST, finish_y);
    WriteCoord(MSG_BROADCAST, finish_z);

    // Leave sparks behind as the beam clears. Bound the network cost
    // even for a long shot across the entire level.
    count = 1 + floor(vlen(finish - start) / 48);
    if (count > 12)
        count = 12;
    step = (finish - start) * (1 / count);
    for (i = 1; i <= count; i = i + 1)
        particle(start + step * i, '0 0 12', 244, 4);
    particle(finish, '0 0 50', 224, 16);
};

// Use client-local playback. A bot's streak should never be announced
// over the human player's game. One call per shot, highest priority first.
void(float kills, float distance) IG_Award =
{

    if (!self.ishuman || !kills)
        return;
    self.ig_streak = self.ig_streak + kills;

    if (kills >= 3)
    {
        centerprint(self, "ULTRA KILL!\nThree or more in one shot");
        stuffcmd(self, "play instagib/ultra.wav\n");
    }
    else if (kills == 2)
    {
        centerprint(self, "DOUBLE RAIL!\nTwo with one shot");
        stuffcmd(self, "play instagib/multi.wav\n");
    }
    else if (self.ig_streak >= 10 && self.ig_streak == floor(self.ig_streak / 5) * 5)
    {
        centerprint(self, "GODLIKE!");
        stuffcmd(self, "play instagib/godlike.wav\n");
    }
    else if (self.ig_streak == 7)
    {
        centerprint(self, "UNSTOPPABLE!");
        stuffcmd(self, "play instagib/unstoppable.wav\n");
    }
    else if (self.ig_streak == 5)
    {
        centerprint(self, "DOMINATION!");
        stuffcmd(self, "play instagib/domination.wav\n");
    }
    else if (self.ig_streak == 3)
    {
        centerprint(self, "RAMPAGE!");
        stuffcmd(self, "play instagib/rampage.wav\n");
    }
    else if (distance >= 900)
    {
        centerprint(self, "LONG SHOT!");
        stuffcmd(self, "play instagib/carnage.wav\n");
    }
    else if (self.ig_lastkill && time - self.ig_lastkill < 1.6)
    {
        centerprint(self, "MULTI KILL!");
        stuffcmd(self, "play instagib/multi.wav\n");
    }
    self.ig_lastkill = time;
};

void() IG_Fire =
{
    local entity hit;
    local vector eye, muzzle, dir, finish, cursor, endpoint;
    local float kills, distance;

    self.attack_finished = time + 0.75;
    sound(self, CHAN_WEAPON, "weapons/lstart.wav", 1, ATTN_NORM);
    self.punchangle_x = -3;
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
        hit = trace_ent;
        endpoint = trace_endpos;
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
    IG_Trail(muzzle, endpoint);
    IG_Award(kills, distance);
};
