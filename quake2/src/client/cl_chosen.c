/*
Quake 2 Chosen: online lobbies through the Chosen relay server (MIT license, see
common/chosen/LICENSE). The lobby logic is common/chosen/chosen_online.cpp.

Console:
  online_server ADDRESS     the relay (empty: the public one, quake.pi-mole.com)
  online_key KEY            its key (a public server needs none)
  online_password PW        a private lobby (host and players set the same)
  online_host "name" [map] [players] [bots]   opens a lobby and starts a deathmatch server
  online_join "name"        joins it through the relay (no port forwarding)
  online_list, online_say text, online_leave, online_status
*/

#include "header/client.h"
#include "../server/header/server.h"
#include "../../../common/chosen/chosen_online.h"

#define CHOSEN_NAME "Quake Chosen"
#define CHOSEN_VERSION "1.2"
#define CHOSEN_PUBLIC_SERVER "quake.pi-mole.com"

static void CHQ_Print(const char *line)
{
	Com_Printf("%s\n", line);
}

static const char *CHQ_PlayerName(void)
{
	return Cvar_VariableString("name");
}

// Quake 3 and its mods: everybody in a lobby needs the same game folder
static const char *CHQ_GameDir(void)
{
	const char *game = Cvar_VariableString("game");
	return game[0] ? game : BASEDIRNAME;
}

static int CHQ_GamePort(void)
{
	int port = (int)Cvar_VariableValue("port");
	return port > 0 ? port : PORT_SERVER;
}

static void CHQ_HostStart(const char *map, int maxPlayers, int bots)
{
	// the bots are the 3rd Zigock Bot II game (folder 3zb2); joining players switch to it by themselves
	Cbuf_AddText(va("set maxclients %d; set deathmatch 1; set coop 0; set game 3zb2; map %s\n", maxPlayers + bots, map));
	if (bots > 0)
		Cbuf_AddText(va("wait; sv spb %d\n", bots));
}

// the live page's stats (the format of NotBlood Chosen's online.cpp): the host's server
static void CHQ_JsonString(char **p, char *end, const char *text)
{
	*p += Com_sprintf(*p, end - *p, "\"");
	for (; *text && *p < end - 3; text++)
	{
		unsigned char c = (unsigned char)*text & 127;
		if (c == '"' || c == '\\')
			*(*p)++ = '\\';
		if (c >= 32 && c < 127)
			*(*p)++ = c;
	}
	*p += Com_sprintf(*p, end - *p, "\"");
}

static const char *CHQ_Stats(void)
{
	static char buf[4096];
	char *p = buf, *end = buf + sizeof(buf) - 64;
	int i, first = 1;

	if (sv.state != ss_game || !ge)
		return NULL;
	p += Com_sprintf(p, end - p, "{\"v\":1,\"mode\":\"%s\",\"level\":", Cvar_VariableValue("coop") ? "Co-op" : "Deathmatch");
	CHQ_JsonString(&p, end, sv.name);
	p += Com_sprintf(p, end - p, ",\"diff\":\"\",\"players\":[");
	for (i = 0; i < (int)maxclients->value && p < end - 300; i++)
	{
		client_t *cl = &svs.clients[i];
		edict_t *e = EDICT_NUM(i + 1);
		player_state_t *ps;
		if (cl->state != cs_spawned || !e->client)
			continue;
		ps = &e->client->ps;
		p += Com_sprintf(p, end - p, "%s{\"id\":%d,\"name\":", first ? "" : ",", i + 1);
		first = 0;
		CHQ_JsonString(&p, end, cl->name);
		p += Com_sprintf(p, end - p,
			",\"alive\":%d,\"health\":%d,\"armor\":[0,0,0],\"weapon\":\"\",\"wid\":0,\"ammo\":0,\"weapons\":[],\"keys\":[],"
			"\"items\":[],\"powerups\":[],\"frags\":%d,\"deaths\":0,\"ping\":%d,\"x\":%d,\"y\":%d,\"z\":%d,\"ang\":%d}",
			ps->stats[STAT_HEALTH] > 0, ps->stats[STAT_HEALTH], ps->stats[STAT_FRAGS], cl->ping, ps->pmove.origin[0] / 8,
			ps->pmove.origin[1] / 8, ps->pmove.origin[2] / 8, ((int)(ps->viewangles[YAW] * 2048 / 360)) & 2047);
	}
	Com_sprintf(p, end + 60 - p, "],\"enemies\":[]}");
	return buf;
}

static void CHQ_ConnectTo(int port)
{
	Cbuf_AddText(va("connect 127.0.0.1:%d\n", port));
}

static void CHQ_Command_f(void)
{
	const char *argv[16];
	int argc = Cmd_Argc(), i;

	if (argc > 16)
		argc = 16;
	for (i = 0; i < argc; i++)
		argv[i] = Cmd_Argv(i);
	Chosen_SetServer(Cvar_VariableString("online_server"));
	Chosen_SetKey(Cvar_VariableString("online_key"));
	Chosen_SetPassword(Cvar_VariableString("online_password"));
	Chosen_Command(argc, argv);
}

void CL_Chosen_Init(void)
{
	static const chosen_engine_t engine = {
		CHOSEN_NAME, CHOSEN_VERSION, CHOSEN_PUBLIC_SERVER, "q2dm1", 64,
		CHQ_Print, CHQ_PlayerName, CHQ_GameDir, CHQ_GamePort, CHQ_HostStart, CHQ_ConnectTo, NULL, CHQ_Stats,
	};
	static const char *const commands[] = { "online_host", "online_join", "online_list", "online_say", "online_leave",
		"online_status" };
	int i;

	Chosen_Init(&engine);
	Cvar_Get("online_server", "", CVAR_ARCHIVE);
	Cvar_Get("online_key", "", CVAR_ARCHIVE);
	Cvar_Get("online_password", "", 0);
	for (i = 0; i < (int)(sizeof(commands) / sizeof(commands[0])); i++)
		Cmd_AddCommand(commands[i], CHQ_Command_f);
}

void CL_Chosen_Frame(void)
{
	Chosen_Frame();
}

void CL_Chosen_Shutdown(void)
{
	Chosen_Shutdown();
}
