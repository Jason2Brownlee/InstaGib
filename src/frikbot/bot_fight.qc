/***********************************************
*                                              *
*             FrikBot Fight Code               *
*      "Because I ain't no Ghandi code"        *
*                                              *
***********************************************/

/*

This program is in the Public Domain. My crack legal
team would like to add:

RYAN "FRIKAC" SMITH IS PROVIDING THIS SOFTWARE "AS IS"
AND MAKES NO WARRANTY, EXPRESS OR IMPLIED, AS TO THE
ACCURACY, CAPABILITY, EFFICIENCY, MERCHANTABILITY, OR
FUNCTIONING OF THIS SOFTWARE AND/OR DOCUMENTATION. IN
NO EVENT WILL RYAN "FRIKAC" SMITH BE LIABLE FOR ANY
GENERAL, CONSEQUENTIAL, INDIRECT, INCIDENTAL,
EXEMPLARY, OR SPECIAL DAMAGES, EVEN IF RYAN "FRIKAC"
SMITH HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH
DAMAGES, IRRESPECTIVE OF THE CAUSE OF SUCH DAMAGES. 

You accept this software on the condition that you
indemnify and hold harmless Ryan "FrikaC" Smith from
any and all liability or damages to third parties,
including attorney fees, court costs, and other
related costs and expenses, arising out of your use
of this software irrespective of the cause of said
liability. 

The export from the United States or the subsequent
reexport of this software is subject to compliance
with United States export control and munitions
control restrictions. You agree that in the event you
seek to export this software, you assume full
responsibility for obtaining all necessary export
licenses and approvals and for assuring compliance
with applicable reexport restrictions. 

Any reproduction of this software must contain
this notice in its entirety. 

*/



float(entity e) bot_size_player =
{
	local float sz;

	sz = e.health + e.armorvalue * e.armortype;
	if (e.weapon == 32)
		sz = sz + 60;
	else if (e.weapon == 64)
		sz = sz + 60;
	else if (e.weapon == 16)
		sz = sz + 50;
	else if (e.weapon == 8)
		sz = sz + 50;
	else if (e.weapon == 4)
		sz = sz + 40;
	else if (e.weapon == 2)
		sz = sz + 40;
	else if (e.weapon == 1)
		sz = sz + 10;
	else if (e.weapon == 4096)
		sz = sz - 50;
	if (e.items & 4194304) // Quad
		sz = sz + 200;
	if (e.items & 1048576) // Invul
		sz = sz + 300;
	if (e.items & 524288) // Invis
		sz = sz + 250;
	return sz;
};

// The rail is instant. Only players are threats, so skip the three
// full entity scans for grenades, rockets and nails on each AI tick.
void() bot_find_enemy =
{
    local entity foe;
    local float best, score;
    if (waypoint_mode > WM_LOADED)
        return;

    best = 9999999;
    if (self.enemy)
        best = bot_size_player(self.enemy) + vlen(self.origin - realorigin(self.enemy)) * 0.5;

    foe = player_head;
    while (foe)
    {
        if (foe != self && foe != self.enemy && foe.modelindex && foe.health > 0
            && !(teamplay && self.team == foe.team))
        {
            score = bot_size_player(foe) + vlen(foe.origin - self.origin) * 0.5;
            if (score < best)
            {
                if (foe.b_sound <= time && self.b_skill != 3)
                    if (!fov(foe))
                        score = best;
            }
            if (score < best)
            {
                if (fisible(foe))
                {
                    self.enemy = foe;
                    best = score;
                }
            }
        }
        foe = foe._next;
    }
};




/*
-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

weapon_range

_x "sweet spot range" - try to maintain this range if possible
_y minimum range bot can be to be effective (rl/gl) (move away)
_z maximum range bot can be to be effective (lg/axe) (move in)
-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=
*/

vector(float wep) weapon_range =
{
    return '300 0 8192';
};
/*
-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

bot_weapon_switch

Pick a weapon based on range / ammo

-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=
*/

void(float brange) bot_weapon_switch =
{
    // One weapon with unlimited ammunition.
};

void() bot_shoot = 
{
    // React to a newly visible opponent, then fire only when facing them.
    if (self.ig_target != self.enemy)
    {
        self.ig_target = self.enemy;
        self.ig_ready = time + 0.12 + (3 - self.b_skill) * 0.12 + random() * 0.12;
    }
    if (time < self.ig_ready)
        return;
    if (fabs(angcomp(self.v_angle_x, self.b_angle_x)) > 12)
        return;
    if (fabs(angcomp(self.v_angle_y, self.b_angle_y)) > 12)
        return;
    self.button0 = TRUE;
};

/*
-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

Bot_fight_style

This is the core of the bot's thinking when
attacking an enemy. 

-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=
*/

void() bot_fight_style =
{
	local vector v, org;
	local float foedist, mysz, foesz;


	if (self.enemy.health <= 0)
	{
		self.ig_target = self.enemy = world;
		return;
	}
	else if (!self.enemy.takedamage)
	{
		self.ig_target = self.enemy = world;
		return;
	}
	else if (!fisible(self.enemy))
	{
		self.ig_target = self.enemy = world;
		return;
	}

	org = realorigin(self.enemy);
	makevectors(self.v_angle);

	// decide if I should shoot

	foedist = vlen(org - self.origin);
	v = weapon_range(self.weapon);
	if (foedist > v_y && foedist < v_z)
	{
        // The rail has no splash radius. Only team games need a
        // second trace to check for a teammate in the firing line.
        if (teamplay || coop)
        {
            traceline(self.origin + self.view_ofs, self.origin + self.view_ofs + v_forward * v_z, FALSE, self);
            if (trace_ent.classname == "player" && (coop || trace_ent.team == self.team))
                return;
        }
        bot_shoot();
    }

	if (!(self.b_aiflags & (AI_PRECISION | AI_BLIND | AI_OBSTRUCTED)))
	{
		foesz = bot_size_player(self.enemy);
		mysz = bot_size_player(self) + 5;

		if (foesz > mysz)
		{
			if (teamplay)
			{
				if (random() < 0.02)
				{
					bot_start_topic(5);
					self.b_chattime = 1;
				}
			}
			
			return;
		}
		else if (mysz < 140)
			return;
		else if (!(self.enemy.flags & FL_MONSTER))
		{
			if (foedist + 32 <  v_x)
				frik_walkmove(self.origin - org);
			else if (foedist - 32 >  v_x)
				frik_walkmove(org - self.origin);
			else if (self.wallhug)
				frik_walkmove(v_right);
			else
				frik_walkmove(v_right * -1);
		}
	}
	else
	{
		foesz = bot_size_player(self.enemy);
		mysz = bot_size_player(self) + 5;

		if (foesz > mysz)
			return;
		else if (mysz < 140)
			return;
		self.keys = self.keys & 960;
	}
};


