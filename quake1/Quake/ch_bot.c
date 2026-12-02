/*
Quake 1 Chosen: computer players inside the engine (MIT license, see common/chosen/LICENSE).

A bot is a client slot without a network connection (netconnection NULL). The server runs it like
any player: the progs (QuakeC) see a normal client (ClientConnect, PutClientInServer, PlayerPreThink,
weapons, frags), the bot only fills in what a player's keys would: view angles, movement, fire,
jump and weapon impulses. So bots work with id1 and with mods.

  bot_quota N    keeps N bots in the game (also after a map change; 0: none). A player who joins
                 a full game takes a bot's place.
  bot_skill 0-3  how fast they turn and how well they aim
  bot_add, bot_kick   one more / one less
*/

#include "quakedef.h"

static cvar_t bot_quota = {"bot_quota", "0", CVAR_NONE};
static cvar_t bot_skill = {"bot_skill", "1", CVAR_ARCHIVE};

static const char *const bot_names[] = { "Grim", "Vex", "Kord", "Mara", "Thane", "Ash", "Bram", "Nyx", "Orin", "Sable",
	"Tor", "Wren", "Cael", "Dusk", "Ember", "Fen" };

typedef struct
{
	double next_strafe, next_weapon, next_unstick, next_jump;
	float strafe_dir;
	float yaw_offset;        // roaming: where it goes when nothing is in sight
	vec3_t last_origin;
	float aim_err[2];
	double next_aim_err;
} botstate_t;

static botstate_t bots[MAX_SCOREBOARD];

static qboolean IsBot(const client_t *cl)
{
	return cl->active && !cl->netconnection;
}

static int CountBots(void)
{
	int i, n = 0;
	for (i = 0; i < svs.maxclients; i++)
		n += IsBot(&svs.clients[i]);
	return n;
}

static void Broadcast_ClientInfo(int slot)
{
	client_t *cl = &svs.clients[slot];
	MSG_WriteByte(&sv.reliable_datagram, svc_updatename);
	MSG_WriteByte(&sv.reliable_datagram, slot);
	MSG_WriteString(&sv.reliable_datagram, cl->name);
	MSG_WriteByte(&sv.reliable_datagram, svc_updatecolors);
	MSG_WriteByte(&sv.reliable_datagram, slot);
	MSG_WriteByte(&sv.reliable_datagram, cl->colors);
}

// what Host_Spawn_f does for a new player (also after every map change)
void CH_BotSpawn(client_t *cl)
{
	edict_t *ent = cl->edict;
	int i;

	memset(&ent->v, 0, progs->entityfields * 4);
	ent->v.colormap = NUM_FOR_EDICT(ent);
	ent->v.team = (cl->colors & 15) + 1;
	ent->v.netname = PR_SetEngineString(cl->name);
	for (i = 0; i < NUM_SPAWN_PARMS; i++)
		(&pr_global_struct->parm1)[i] = cl->spawn_parms[i];
	pr_global_struct->time = sv.time;
	pr_global_struct->self = EDICT_TO_PROG(ent);
	PR_ExecuteProgram(pr_global_struct->ClientConnect);
	PR_ExecuteProgram(pr_global_struct->PutClientInServer);
	cl->spawned = true;
	memset(&bots[cl - svs.clients], 0, sizeof(botstate_t));
	Broadcast_ClientInfo(cl - svs.clients);
}

static qboolean AddBot(void)
{
	client_t *cl;
	int i, slot;
	char name[32];

	if (!sv.active || svs.maxclients < 2)
		return false;
	for (slot = 0; slot < svs.maxclients; slot++)
		if (!svs.clients[slot].active)
			break;
	if (slot == svs.maxclients)
		return false;

	// a name nobody uses yet
	for (i = 0; i < (int)Q_COUNTOF(bot_names); i++)
	{
		int j;
		q_snprintf(name, sizeof(name), "%s", bot_names[(i + slot) % Q_COUNTOF(bot_names)]);
		for (j = 0; j < svs.maxclients; j++)
			if (svs.clients[j].active && !strcmp(svs.clients[j].name, name))
				break;
		if (j == svs.maxclients)
			break;
	}

	// as SV_ConnectClient, without a connection and without the signon messages
	cl = &svs.clients[slot];
	memset(cl, 0, sizeof(*cl));
	q_strlcpy(cl->name, name, sizeof(cl->name));
	cl->active = true;
	cl->edict = EDICT_NUM(slot + 1);
	cl->message.data = cl->msgbuf;
	cl->message.maxsize = sizeof(cl->msgbuf);
	cl->message.allowoverflow = true;
	cl->colors = ((slot * 3 + 4) % 14) * 16 + (slot * 5 + 1) % 14;
	pr_global_struct->self = EDICT_TO_PROG(cl->edict);
	PR_ExecuteProgram(pr_global_struct->SetNewParms);
	for (i = 0; i < NUM_SPAWN_PARMS; i++)
		cl->spawn_parms[i] = (&pr_global_struct->parm1)[i];
	CH_BotSpawn(cl);
	SV_BroadcastPrintf("%s joined the game\n", cl->name);
	return true;
}

static void KickBot(void)
{
	int i;
	client_t *save = host_client;
	for (i = svs.maxclients - 1; i >= 0; i--)
	{
		if (IsBot(&svs.clients[i]))
		{
			host_client = &svs.clients[i];
			SV_DropClient(false);
			break;
		}
	}
	host_client = save;
}

// a player wants into a full game: a bot leaves (false: there are no bots)
qboolean CH_BotMakeRoom(void)
{
	if (!CountBots())
		return false;
	KickBot();
	return true;
}

static void Bot_Add_f(void)
{
	if (cmd_source != src_command)
		return;
	if (!AddBot())
		Con_Printf("no room for a bot (maxplayers %d, or no game running)\n", svs.maxclients);
	else
		Cvar_SetValue("bot_quota", CountBots());
}

static void Bot_Kick_f(void)
{
	if (cmd_source != src_command)
		return;
	KickBot();
	Cvar_SetValue("bot_quota", CountBots());
}

void CH_BotInit(void)
{
	Cvar_RegisterVariable(&bot_quota);
	Cvar_RegisterVariable(&bot_skill);
	Cmd_AddCommand("bot_add", Bot_Add_f);
	Cmd_AddCommand("bot_kick", Bot_Kick_f);
}

// ---- seeing and moving ----------------------------------------------------------------------

static qboolean Visible(edict_t *self, edict_t *other)
{
	vec3_t a, b;
	trace_t tr;
	VectorAdd(self->v.origin, self->v.view_ofs, a);
	VectorAdd(other->v.origin, other->v.view_ofs, b);
	tr = SV_Move(a, vec3_origin, vec3_origin, b, MOVE_NOMONSTERS, self);
	return tr.fraction == 1 || tr.ent == other;
}

// can the bot walk `dist` units towards `yaw` without falling into a pit, lava or slime?
static qboolean PathClear(edict_t *self, float yaw, float dist, qboolean *jump)
{
	vec3_t dir, end, down;
	trace_t tr;
	int contents;
	float rad = yaw * M_PI / 180;

	dir[0] = cos(rad);
	dir[1] = sin(rad);
	dir[2] = 0;
	VectorMA(self->v.origin, dist, dir, end);
	tr = SV_Move(self->v.origin, self->v.mins, self->v.maxs, end, MOVE_NORMAL, self);
	if (tr.fraction < 1)
	{
		// a step or a low ledge: jump on it
		vec3_t up, upend;
		VectorCopy(self->v.origin, up);
		up[2] += 40;
		VectorMA(up, dist, dir, upend);
		tr = SV_Move(up, self->v.mins, self->v.maxs, upend, MOVE_NORMAL, self);
		if (tr.fraction < 1)
			return false;
		if (jump)
			*jump = true;
		VectorCopy(upend, end);
	}
	VectorCopy(end, down);
	down[2] -= 160;
	tr = SV_Move(end, vec3_origin, vec3_origin, down, MOVE_NOMONSTERS, self);
	if (tr.fraction == 1)
		return false;   // a deep drop
	tr.endpos[2] -= 2;
	contents = SV_PointContents(tr.endpos);
	return contents != CONTENTS_LAVA && contents != CONTENTS_SLIME && contents != CONTENTS_SKY;
}

static float YawTo(edict_t *self, const vec3_t target)
{
	return atan2(target[1] - self->v.origin[1], target[0] - self->v.origin[0]) * 180 / M_PI;
}

static float AngleDiff(float a, float b)
{
	float d = anglemod(a - b);
	return d > 180 ? d - 360 : d;
}

static qboolean IsEnemy(edict_t *self, edict_t *e)
{
	if (e == self || e->free || e->v.health <= 0 || e->v.takedamage == DAMAGE_NO)
		return false;
	if ((int)e->v.flags & FL_CLIENT)
		return coop.value == 0 && (!teamplay.value || e->v.team != self->v.team)
			&& !((int)e->v.items & IT_INVISIBILITY && rand() % 3);
	return ((int)e->v.flags & FL_MONSTER) != 0;
}

static edict_t *FindEnemy(edict_t *self)
{
	edict_t *e, *best = NULL;
	float bestdist = 2000;
	int i;
	for (i = 1, e = NEXT_EDICT(sv.edicts); i < sv.num_edicts; i++, e = NEXT_EDICT(e))
	{
		vec3_t d;
		float dist;
		if (!IsEnemy(self, e))
			continue;
		VectorSubtract(e->v.origin, self->v.origin, d);
		dist = VectorLength(d);
		if (dist < bestdist && Visible(self, e))
		{
			best = e;
			bestdist = dist;
		}
	}
	return best;
}

static qboolean Wanted(edict_t *self, edict_t *e)
{
	const char *cls = PR_GetString(e->v.classname);
	int items = (int)self->v.items;
	if (!strncmp(cls, "weapon_", 7) || !strncmp(cls, "item_artifact", 13))
		return true;
	if (!strncmp(cls, "item_health", 11))
		return self->v.health < 100 || ((int)e->v.spawnflags & 2);   // megahealth
	if (!strncmp(cls, "item_armor", 10))
		return self->v.armorvalue < 100;
	if (!strcmp(cls, "item_shells"))
		return self->v.ammo_shells < 50;
	if (!strcmp(cls, "item_spikes"))
		return self->v.ammo_nails < 100 && (items & (IT_NAILGUN | IT_SUPER_NAILGUN));
	if (!strcmp(cls, "item_rockets"))
		return self->v.ammo_rockets < 30;
	if (!strcmp(cls, "item_cells"))
		return self->v.ammo_cells < 50 && (items & IT_LIGHTNING);
	return false;
}

static edict_t *FindItem(edict_t *self)
{
	edict_t *e, *best = NULL;
	float bestdist = 900;
	int i;
	for (i = 1, e = NEXT_EDICT(sv.edicts); i < sv.num_edicts; i++, e = NEXT_EDICT(e))
	{
		vec3_t d;
		float dist;
		if (e->free || e->v.solid != SOLID_TRIGGER || !e->v.modelindex || !e->v.touch || !Wanted(self, e))
			continue;
		VectorSubtract(e->v.origin, self->v.origin, d);
		if (fabs(d[2]) > 64)
			continue;
		dist = VectorLength(d);
		if (dist < bestdist && Visible(self, e))
		{
			best = e;
			bestdist = dist;
		}
	}
	return best;
}

// the best weapon for this distance that has ammo: its impulse
static int BestWeapon(edict_t *self, float dist)
{
	int items = (int)self->v.items;
	qboolean water = self->v.waterlevel > 1;
	if ((items & IT_LIGHTNING) && self->v.ammo_cells >= 1 && !water && dist < 600)
		return 8;
	if ((items & IT_ROCKET_LAUNCHER) && self->v.ammo_rockets >= 1 && dist > 160)
		return 7;
	if ((items & IT_SUPER_NAILGUN) && self->v.ammo_nails >= 2)
		return 5;
	if ((items & IT_GRENADE_LAUNCHER) && self->v.ammo_rockets >= 1 && dist > 200 && dist < 500)
		return 6;
	if ((items & IT_SUPER_SHOTGUN) && self->v.ammo_shells >= 2 && dist < 500)
		return 3;
	if ((items & IT_NAILGUN) && self->v.ammo_nails >= 1)
		return 4;
	if ((items & IT_SHOTGUN) && self->v.ammo_shells >= 1)
		return 2;
	return 1;
}

static void Think(client_t *cl)
{
	int slot = cl - svs.clients;
	botstate_t *b = &bots[slot];
	edict_t *self = cl->edict;
	usercmd_t *cmd = &cl->cmd;
	int skill = (int)CLAMP(0, bot_skill.value, 3);
	float turn = (180 + skill * 120) * host_frametime;   // degrees this frame
	edict_t *enemy, *goal;
	float want_yaw, want_pitch = 0, d;
	qboolean jump = false;

	memset(cmd, 0, sizeof(*cmd));
	self->v.button0 = self->v.button2 = 0;
	self->v.impulse = 0;

	if (self->v.health <= 0 || self->v.deadflag != DEAD_NO)
	{
		// release, then press fire to come back
		self->v.button0 = ((int)(sv.time * 2) + slot) & 1;
		return;
	}

	enemy = FindEnemy(self);
	if (enemy)
	{
		vec3_t to;
		float dist;
		int w;

		VectorSubtract(enemy->v.origin, self->v.origin, to);
		dist = VectorLength(to);
		if (sv.time >= b->next_aim_err)
		{
			// weaker bots aim a little beside the target, with a new error now and then
			b->aim_err[0] = ((rand() % 200) - 100) / 100.0f * (4 - skill) * 2.5f;
			b->aim_err[1] = ((rand() % 200) - 100) / 100.0f * (4 - skill) * 1.5f;
			b->next_aim_err = sv.time + 0.6 + (rand() % 100) / 100.0;
		}
		want_yaw = YawTo(self, enemy->v.origin) + b->aim_err[0];
		want_pitch = -atan2(to[2] + enemy->v.view_ofs[2] * 0.3f - self->v.view_ofs[2], sqrt(to[0] * to[0] + to[1] * to[1])) * 180 / M_PI
			+ b->aim_err[1];

		w = BestWeapon(self, dist);
		if (w != 1 && sv.time >= b->next_weapon)
		{
			self->v.impulse = w;
			b->next_weapon = sv.time + 1;
		}
		if (fabs(AngleDiff(want_yaw, self->v.v_angle[YAW])) < 15 - skill * 2)
			self->v.button0 = (rand() % 4) < skill + 1;

		// keep a fighting distance, strafe, jump now and then
		cmd->forwardmove = dist > 450 ? 400 : dist < 140 && w != 1 ? -300 : 0;
		if (w == 1)
			cmd->forwardmove = 400;
		if (sv.time >= b->next_strafe)
		{
			b->strafe_dir = (rand() & 1) ? 1 : -1;
			b->next_strafe = sv.time + 0.6 + (rand() % 120) / 100.0;
		}
		if (!PathClear(self, self->v.v_angle[YAW] - 90 * b->strafe_dir, 40, NULL))
			b->strafe_dir = -b->strafe_dir;
		cmd->sidemove = 350 * b->strafe_dir;
		if (skill >= 2 && sv.time >= b->next_jump && !(rand() % 40))
		{
			jump = true;
			b->next_jump = sv.time + 1.5;
		}
	}
	else
	{
		goal = FindItem(self);
		if (!goal && coop.value)
		{
			// co-op: stay near the first player
			int i;
			for (i = 0; i < svs.maxclients; i++)
			{
				edict_t *p = svs.clients[i].edict;
				vec3_t d2;
				if (!svs.clients[i].active || !svs.clients[i].netconnection || p->v.health <= 0)
					continue;
				VectorSubtract(p->v.origin, self->v.origin, d2);
				if (VectorLength(d2) > 200 && Visible(self, p))
					goal = p;
				break;
			}
		}
		if (goal)
			want_yaw = YawTo(self, goal->v.origin);
		else
			want_yaw = self->v.v_angle[YAW] + b->yaw_offset;

		if (!PathClear(self, want_yaw, 64, &jump))
		{
			// find a way: try the directions around it
			static const float tries[] = { 30, -30, 60, -60, 90, -90, 135, -135, 180 };
			int i;
			for (i = 0; i < (int)Q_COUNTOF(tries); i++)
				if (PathClear(self, want_yaw + tries[i], 64, &jump))
					break;
			want_yaw += i < (int)Q_COUNTOF(tries) ? tries[i] : 180;
			b->yaw_offset = 0;
		}
		else if (!goal)
			b->yaw_offset *= 0.9f;
		cmd->forwardmove = 400;
	}

	// stuck (a door, a lift, a corner): turn somewhere else
	{
		vec3_t moved;
		VectorSubtract(self->v.origin, b->last_origin, moved);
		if (sv.time >= b->next_unstick)
		{
			if (VectorLength(moved) < 16 && cmd->forwardmove)
			{
				b->yaw_offset = (rand() & 1 ? 1 : -1) * (60 + rand() % 90);
				jump = true;
			}
			VectorCopy(self->v.origin, b->last_origin);
			b->next_unstick = sv.time + 0.7;
		}
	}

	// turn at the bot's speed
	d = AngleDiff(want_yaw, self->v.v_angle[YAW]);
	self->v.v_angle[YAW] = anglemod(self->v.v_angle[YAW] + CLAMP(-turn, d, turn));
	d = want_pitch - self->v.v_angle[PITCH];
	self->v.v_angle[PITCH] = CLAMP(-70, self->v.v_angle[PITCH] + CLAMP(-turn, d, turn), 80);
	VectorCopy(self->v.v_angle, cmd->viewangles);
	self->v.button2 = jump;
	if (self->v.waterlevel > 1)
		cmd->upmove = 200;   // swim up
}

// SV_RunClients, for each bot: spawn after a map change, else play
void CH_BotRun(client_t *cl)
{
	if (!cl->spawned)
	{
		CH_BotSpawn(cl);
		return;
	}
	if (!sv.paused)
	{
		// the progs turned the player (spawn, teleporter): a client takes that view when the message
		// arrives, a bot here
		if (cl->edict->v.fixangle)
		{
			VectorCopy(cl->edict->v.angles, cl->edict->v.v_angle);
			cl->edict->v.fixangle = 0;
		}
		Think(cl);
		SV_ClientThink();
	}
}

// every server frame: keep bot_quota bots in the game
void CH_BotFrame(void)
{
	static double next;
	int n, quota;

	if (!sv.active || realtime < next)
		return;
	next = realtime + 0.5;
	quota = (int)bot_quota.value;
	n = CountBots();
	if (n < quota)
	{
		if (!AddBot())
			next = realtime + 3;
	}
	else if (n > quota)
		KickBot();
}
