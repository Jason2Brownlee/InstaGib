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

// The rail aims at the torso. One trace there replaces the old
// multi-corner test, which could pick a target with only a foot exposed.
float(entity foe) bot_rail_visible =
{
    traceline(self.origin + self.view_ofs, realorigin(foe), TRUE, self);
    if (trace_inwater && trace_inopen)
        return FALSE;
    return trace_fraction == 1;
};

// Everyone has the same weapon and dies in one hit. Pick the nearest
// visible player. A shot within earshot still draws the bot's attention.
void(entity lost) bot_find_enemy =
{
    local entity foe;
    local float best, distance;

    best = 8192;
    foe = player_head;
    while (foe)
    {
        if (foe != self && foe != lost && foe.health > 0 && foe.takedamage
            && foe.classname == "player" && !(teamplay && self.team == foe.team))
        {
            distance = vlen(foe.origin - self.origin);
            if (distance < best && foe.b_sound <= time && self.b_skill != 3)
                if (!fov(foe))
                    distance = best;
            if (distance < best)
            {
                if (bot_rail_visible(foe))
                {
                    self.enemy = foe;
                    best = distance;
                }
            }
        }
        foe = foe._next;
    }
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

void() bot_fight_style =
{
    local vector delta;
    local float distance;
    if (self.enemy.health <= 0 || !self.enemy.takedamage)
    {
        self.ig_target = self.enemy = world;
        return;
    }

    // Keep shootable switches and doors available to the waypoint code.
    if (self.enemy.classname != "player")
    {
        if (fisible(self.enemy))
            bot_shoot();
        else
            self.ig_target = self.enemy = world;
        return;
    }
    if (!bot_rail_visible(self.enemy))
    {
        self.ig_target = self.enemy = world;
        return;
    }
    if (teamplay || coop)
    {
        makevectors(self.v_angle);
        traceline(self.origin + self.view_ofs, self.origin + self.view_ofs + v_forward * 8192, FALSE, self);
        if (trace_ent.classname == "player" && (coop || trace_ent.team == self.team))
            return;
    }
    bot_shoot();

    if (self.b_aiflags & (AI_PRECISION | AI_BLIND | AI_OBSTRUCTED))
    {
        self.keys = self.keys & 960;
        return;
    }
    // Close the distance, then strafe at FrikBot's usual fighting range.
    delta = self.enemy.origin - self.origin;
    distance = vlen(delta);
    if (distance < 268)
        frik_walkmove(delta * -1);
    else if (distance > 332)
        frik_walkmove(delta);
    else
    {
        makevectors(self.v_angle);
        if (self.wallhug)
            frik_walkmove(v_right);
        else
            frik_walkmove(v_right * -1);
    }
};
