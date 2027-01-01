// Quake looks up these spawn functions by classname. Discard pickups
// before loading their models, sounds or touch handlers.
void() item_health = { remove(self); };
void() item_armor1 = { remove(self); };
void() item_armor2 = { remove(self); };
void() item_armorInv = { remove(self); };
void() weapon_supershotgun = { remove(self); };
void() weapon_nailgun = { remove(self); };
void() weapon_supernailgun = { remove(self); };
void() weapon_grenadelauncher = { remove(self); };
void() weapon_rocketlauncher = { remove(self); };
void() weapon_lightning = { remove(self); };
void() item_shells = { remove(self); };
void() item_spikes = { remove(self); };
void() item_rockets = { remove(self); };
void() item_cells = { remove(self); };
void() item_weapon = { remove(self); };
void() item_key1 = { remove(self); };
void() item_key2 = { remove(self); };
void() item_sigil = { remove(self); };
void() item_artifact_invulnerability = { remove(self); };
void() item_artifact_envirosuit = { remove(self); };
void() item_artifact_invisibility = { remove(self); };
void() item_artifact_super_damage = { remove(self); };

void() noclass =
{
	dprint ("noclass spawned at");
	dprint (vtos(self.origin));
	dprint ("\n");
	remove (self);
};
