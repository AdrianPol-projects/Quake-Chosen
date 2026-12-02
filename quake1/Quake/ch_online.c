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
#define CHOSEN_VERSION "1.0"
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
		CHQ_Print, CHQ_PlayerName, CHQ_GameDir, CHQ_GamePort, CHQ_HostStart, CHQ_ConnectTo, NULL, NULL,
	};
	static const char *const commands[] = { "online_host", "online_join", "online_list", "online_say", "online_leave",
		"online_status" };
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
