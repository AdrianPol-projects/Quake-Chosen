/*
Quake 1 Chosen: online lobbies through the Chosen relay server (MIT license, see
common/chosen/LICENSE). The lobby logic is common/chosen/chosen_online.cpp.

Console:
  online_server ADDRESS     the relay (empty: the public one, quake.pi-mole.com)
  online_key KEY            its key (a public server needs none)
  online_password PW        a private lobby (host and players set the same)
  online_host "name" [map] [players] [bots]   opens a lobby and starts a deathmatch server
  online_join "name"        joins it through the relay (no port forwarding)
  online_list, online_say text, online_leave, online_status
*/

#include "quakedef.h"
#include "../../common/chosen/chosen_online.h"

#define CHOSEN_NAME "Quake Chosen"
#define CHOSEN_VERSION "1.4"
#define CHOSEN_PUBLIC_SERVER "quake.pi-mole.com"

int chosen_tunnel_port;

static cvar_t online_server = {"online_server", "", CVAR_ARCHIVE};
static cvar_t online_key = {"online_key", "", CVAR_ARCHIVE};
static cvar_t online_password = {"online_password", "", CVAR_NONE};

static void CHQ_Print (const char *line)
{
	Con_Printf ("%s\n", line);
}

static const char *CHQ_PlayerName (void)
{
	return cl_name.string;
}

// id1 or the mod: everybody in a lobby needs the same game folder
static const char *CHQ_GameDir (void)
{
	const char *slash = strrchr (com_gamedir, '/');
	return slash ? slash + 1 : com_gamedir;
}

static int CHQ_GamePort (void)
{
	return net_hostport;
}

static void CHQ_HostStart (const char *map, int maxPlayers, int bots)
{
	Cbuf_AddText (va ("disconnect\nmaxplayers %d\ndeathmatch 1\ncoop 0\nbot_quota %d\nmap %s\n", maxPlayers + bots, bots, map));
}

// the live page's stats (the format of NotBlood Chosen's online.cpp): the host's server
static void CHQ_JsonString (char **p, char *end, const char *text)
{
	*p += q_snprintf (*p, end - *p, "\"");
	for (; *text && *p < end - 3; text++)
	{
		unsigned char c = (unsigned char)*text & 127;	// Quake's colored characters
		if (c == '"' || c == '\\')
			*(*p)++ = '\\';
		if (c >= 32 && c < 127)
			*(*p)++ = c;
	}
	*p += q_snprintf (*p, end - *p, "\"");
}

static const char *CHQ_Stats (void)
{
	static char buf[4096];
	char *p = buf, *end = buf + sizeof (buf) - 64;
	int i, first = 1;

	if (!sv.active)
		return NULL;
	p += q_snprintf (p, end - p, "{\"v\":1,\"mode\":\"%s\",\"level\":", coop.value ? "Co-op" : "Deathmatch");
	CHQ_JsonString (&p, end, sv.name);
	p += q_snprintf (p, end - p, ",\"diff\":\"\",\"players\":[");
	for (i = 0; i < svs.maxclients && p < end - 300; i++)
	{
		client_t *cl = &svs.clients[i];
		edict_t *e = cl->edict;
		if (!cl->active || !e)
			continue;
		p += q_snprintf (p, end - p, "%s{\"id\":%d,\"name\":", first ? "" : ",", i + 1);
		first = 0;
		CHQ_JsonString (&p, end, cl->name);
		p += q_snprintf (p, end - p,
			",\"alive\":%d,\"health\":%d,\"armor\":[%d,0,0],\"weapon\":\"\",\"wid\":%d,\"ammo\":%d,\"weapons\":[],\"keys\":[],"
			"\"items\":[],\"powerups\":[],\"frags\":%d,\"deaths\":0,\"ping\":0,\"x\":%d,\"y\":%d,\"z\":%d,\"ang\":%d}",
			e->v.health > 0, (int)e->v.health, (int)e->v.armorvalue, (int)e->v.weapon, (int)e->v.currentammo, (int)e->v.frags,
			(int)e->v.origin[0], (int)e->v.origin[1], (int)e->v.origin[2], ((int)(e->v.angles[1] * 2048 / 360)) & 2047);
	}
	q_snprintf (p, end + 60 - p, "],\"enemies\":[]}");
	return buf;
}

static void CHQ_ConnectTo (int port)
{
	chosen_tunnel_port = port;
	Cbuf_AddText (va ("connect 127.0.0.1:%d\n", port));
}

static void CHQ_Command_f (void)
{
	const char *argv[16];
	int argc = Cmd_Argc (), i;

	if (cmd_source != src_command)
		return;
	if (argc > 16)
		argc = 16;
	for (i = 0; i < argc; i++)
		argv[i] = Cmd_Argv (i);
	Chosen_SetServer (online_server.string);
	Chosen_SetKey (online_key.string);
	Chosen_SetPassword (online_password.string);
	Chosen_Command (argc, argv);
}

void CH_OnlineInit (void)
{
	static const chosen_engine_t engine = {
		CHOSEN_NAME, CHOSEN_VERSION, CHOSEN_PUBLIC_SERVER, "dm4", 16,
		CHQ_Print, CHQ_PlayerName, CHQ_GameDir, CHQ_GamePort, CHQ_HostStart, CHQ_ConnectTo, NULL, CHQ_Stats,
	};
	static const char *const commands[] = { "online_host", "online_join", "online_list", "online_say", "online_leave",
		"online_status", "online_join_policy", "online_allow", "online_deny" };
	int i;

	Chosen_Init (&engine);
	Cvar_RegisterVariable (&online_server);
	Cvar_RegisterVariable (&online_key);
	Cvar_RegisterVariable (&online_password);
	for (i = 0; i < (int)Q_COUNTOF (commands); i++)
		Cmd_AddCommand (commands[i], CHQ_Command_f);
}

void CH_OnlineFrame (void)
{
	Chosen_Frame ();
}
