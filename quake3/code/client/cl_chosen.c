/*
Quake 3 Chosen: online lobbies through the Chosen relay server (MIT license, see
common/chosen/LICENSE). The lobby logic is common/chosen/chosen_online.cpp.

Console:
  online_server ADDRESS     the relay (empty: the public one, quake.pi-mole.com)
  online_key KEY            its key (a public server needs none)
  online_password PW        a private lobby (host and players set the same)
  online_host "name" [map] [players] [bots]   opens a lobby and starts a deathmatch server
  online_join "name"        joins it through the relay (no port forwarding)
  online_list, online_say text, online_leave, online_status
*/

#include "client.h"
#include "../server/server.h"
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
	const char *game = Cvar_VariableString("fs_game");
	return game[0] ? game : BASEGAME;
}

static int CHQ_GamePort(void)
{
	int port = Cvar_VariableIntegerValue("net_port");
	return port > 0 ? port : PORT_SERVER;
}

static void CHQ_HostStart(const char *map, int maxPlayers, int bots)
{
	// bot_minplayers keeps the bots in the game until people take their places
	Cbuf_AddText(va("set sv_maxclients %d; set g_gametype 0; set bot_enable 1; set g_spSkill 3; set bot_minplayers %d; map %s\n",
		maxPlayers + bots, bots > 0 ? bots + 1 : 0, map));
}

// the live page's stats (the format of NotBlood Chosen's online.cpp): the host's server
static void CHQ_JsonString(char **p, char *end, const char *text)
{
	*p += Com_sprintf(*p, end - *p, "\"");
	for (; *text && *p < end - 3; text++)
	{
		if (*text == '^' && text[1])
		{
			text++;  // a color code
			continue;
		}
		if (*text == '"' || *text == '\\')
			*(*p)++ = '\\';
		if ((unsigned char)*text >= 32 && (unsigned char)*text < 127)
			*(*p)++ = *text;
	}
	*p += Com_sprintf(*p, end - *p, "\"");
}

static const char *CHQ_Stats(void)
{
	static char buf[4096];
	char *p = buf, *end = buf + sizeof(buf) - 64;
	int i, first = 1;

	if (!com_sv_running || !com_sv_running->integer || sv.state != SS_GAME)
		return NULL;
	p += Com_sprintf(p, end - p, "{\"v\":1,\"mode\":\"Deathmatch\",\"level\":");
	CHQ_JsonString(&p, end, Cvar_VariableString("mapname"));
	p += Com_sprintf(p, end - p, ",\"diff\":\"\",\"players\":[");
	for (i = 0; i < sv_maxclients->integer && p < end - 300; i++)
	{
		client_t *cl = &svs.clients[i];
		playerState_t *ps;
		if (cl->state != CS_ACTIVE)
			continue;
		ps = SV_GameClientNum(i);
		p += Com_sprintf(p, end - p, "%s{\"id\":%d,\"name\":", first ? "" : ",", i + 1);
		first = 0;
		CHQ_JsonString(&p, end, cl->name);
		/* stats[0] is STAT_HEALTH and persistant[0] PERS_SCORE (game/bg_public.h) */
		p += Com_sprintf(p, end - p,
			",\"alive\":%d,\"health\":%d,\"armor\":[0,0,0],\"weapon\":\"\",\"wid\":%d,\"ammo\":0,\"weapons\":[],\"keys\":[],"
			"\"items\":[],\"powerups\":[],\"frags\":%d,\"deaths\":0,\"ping\":%d,\"x\":%d,\"y\":%d,\"z\":%d,\"ang\":%d}",
			ps->stats[0] > 0, ps->stats[0], ps->weapon, ps->persistant[0], cl->ping, (int)ps->origin[0], (int)ps->origin[1],
			(int)ps->origin[2], ((int)(ps->viewangles[YAW] * 2048 / 360)) & 2047);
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
		CHOSEN_NAME, CHOSEN_VERSION, CHOSEN_PUBLIC_SERVER, "q3dm17", MAX_CLIENTS,
		CHQ_Print, CHQ_PlayerName, CHQ_GameDir, CHQ_GamePort, CHQ_HostStart, CHQ_ConnectTo, NULL, CHQ_Stats,
	};
	static const char *const commands[] = { "online_host", "online_join", "online_list", "online_say", "online_leave",
		"online_status" };
	int i;

	Chosen_Init(&engine);
	Cvar_Get("online_server", "", CVAR_ARCHIVE);
	Cvar_Get("online_key", "", CVAR_ARCHIVE);
	Cvar_Get("online_password", "", 0);
	for (i = 0; i < (int)ARRAY_LEN(commands); i++)
		Cmd_AddCommand(commands[i], CHQ_Command_f);
}

void CL_Chosen_Frame(void)
{
	static char lastLobbies[2048];
	const char *lobbies;
	int i;

	Chosen_Frame();

	// for the ONLINE page (q3_ui/ui_chosen.c): the last message and the lobbies
	if (strcmp(Cvar_VariableString("online_state"), Chosen_State()))
		Cvar_Set("online_state", Chosen_State());
	lobbies = Chosen_Lobbies();
	if (strcmp(lobbies, lastLobbies))
	{
		Q_strncpyz(lastLobbies, lobbies, sizeof(lastLobbies));
		for (i = 0; i < 6; i++)
		{
			// name, host, players, max, playing, locked (tabs)  ->  "name<tab>players/max (password)"
			char line[256], field[6][64];
			int f = 0, n = 0;
			const char *p = lobbies;
			while (*p && n < i)
				if (*p++ == '\n')
					n++;
			memset(field, 0, sizeof(field));
			while (*p && *p != '\n' && f < 6)
			{
				int len = 0;
				while (*p && *p != '\t' && *p != '\n' && len < 63)
					field[f][len++] = *p++;
				while (*p && *p != '\t' && *p != '\n')
					p++;
				f++;
				if (*p == '\t')
					p++;
			}
			if (f >= 4)
				Com_sprintf(line, sizeof(line), "%s\t%s/%s%s", field[0], field[2], field[3], field[5][0] == '1' ? " (password)" : "");
			else
				line[0] = 0;
			Cvar_Set(va("online_lobby%d", i), line);
		}
	}
}

void CL_Chosen_Shutdown(void)
{
	Chosen_Shutdown();
}
