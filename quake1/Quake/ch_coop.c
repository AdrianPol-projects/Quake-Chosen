/*
Quake 1 Chosen: co-op saves for network games (MIT license, see common/chosen/LICENSE).

Quake refuses to save multiplayer games. In a co-op game Quake Chosen's SAVE writes <name>.coop
instead: the map and, for every player by name, what Quake itself carries from one level to the
next (the spawn parms: health, armor, weapons, ammo - SetChangeParms of the progs). LOAD of such a
save starts that map again, and every player who was in it gets their gear back when they spawn,
also players who join later. Works with id1 and with mods (it is their own level-change data).
*/

#include "quakedef.h"

#define CH_COOP_MAX 16

typedef struct
{
	char name[32];
	float parms[NUM_SPAWN_PARMS];
	qboolean given;
} coopgear_t;

static coopgear_t pending[CH_COOP_MAX];
static int numpending;
static char pending_map[64];

qboolean CH_CoopActive (void)
{
	return sv.active && svs.maxclients > 1 && coop.value && !deathmatch.value;
}

static void CoopFile (const char *name, char *path, size_t size)
{
	char base[MAX_OSPATH];
	q_strlcpy (base, name, sizeof(base));
	COM_StripExtension (base, base, sizeof(base));
	q_snprintf (path, size, "%s/%s.coop", com_gamedir, base);
}

// SAVE in a co-op network game
void CH_CoopSave (const char *name)
{
	char path[MAX_OSPATH];
	FILE *f;
	int i, j;
	client_t *cl;

	CoopFile (name, path, sizeof(path));
	f = fopen (path, "w");
	if (!f)
	{
		Con_Printf ("ERROR: couldn't open %s.\n", path);
		return;
	}
	fprintf (f, "QUAKECOOP 1\n%s\n%d\n", sv.name, (int)skill.value);
	for (i = 0, cl = svs.clients; i < svs.maxclients; i++, cl++)
	{
		if (!cl->active || !cl->spawned || !cl->edict)
			continue;
		// what the progs carry to the next level, as at a level change
		pr_global_struct->self = EDICT_TO_PROG (cl->edict);
		PR_ExecuteProgram (pr_global_struct->SetChangeParms);
		fprintf (f, "player %s\n", cl->name);
		for (j = 0; j < NUM_SPAWN_PARMS; j++)
			fprintf (f, "%f ", (&pr_global_struct->parm1)[j]);
		fprintf (f, "\n");
	}
	fclose (f);
	SV_BroadcastPrintf ("Co-op game saved (%s)\n", name);
}

// LOAD: true when name is a co-op save (and its map is starting)
qboolean CH_CoopLoad (const char *name)
{
	char path[MAX_OSPATH], line[256];
	FILE *f;
	int skill_level = 1;

	CoopFile (name, path, sizeof(path));
	f = fopen (path, "r");
	if (!f)
		return false;
	numpending = 0;
	if (!fgets (line, sizeof(line), f) || strncmp (line, "QUAKECOOP 1", 11) || !fgets (pending_map, sizeof(pending_map), f))
	{
		fclose (f);
		return false;
	}
	pending_map[strcspn (pending_map, "\r\n")] = 0;
	if (fgets (line, sizeof(line), f))
		skill_level = atoi (line);
	while (numpending < CH_COOP_MAX && fgets (line, sizeof(line), f))
	{
		coopgear_t *g = &pending[numpending];
		char *p;
		int j;
		if (strncmp (line, "player ", 7))
			continue;
		q_strlcpy (g->name, line + 7, sizeof(g->name));
		g->name[strcspn (g->name, "\r\n")] = 0;
		if (!fgets (line, sizeof(line), f))
			break;
		for (j = 0, p = line; j < NUM_SPAWN_PARMS; j++)
			g->parms[j] = strtod (p, &p);
		g->given = false;
		numpending++;
	}
	fclose (f);
	Con_Printf ("Continuing the co-op game on %s with the gear of %d players\n", pending_map, numpending);
	// a running server changes level, so the players already in it stay connected
	Cbuf_AddText (va ("coop 1\ndeathmatch 0\nskill %d\n%s %s\n", skill_level, sv.active ? "changelevel" : "map", pending_map));
	return true;
}

// Host_Spawn_f, before the parms go to the progs: a player of the save gets their gear back
void CH_CoopSpawn (client_t *cl)
{
	int i;

	if (!numpending || !sv.active || q_strcasecmp (sv.name, pending_map))
		return;
	for (i = 0; i < numpending; i++)
	{
		if (pending[i].given || q_strcasecmp (pending[i].name, cl->name))
			continue;
		memcpy (cl->spawn_parms, pending[i].parms, sizeof(cl->spawn_parms));
		pending[i].given = true;
		return;
	}
}
