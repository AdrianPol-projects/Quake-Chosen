/*
Quake 3 Chosen: the live page's stats from the host's server (MIT license, see common/chosen/LICENSE).
In the server code because the client's and the server's headers can't be used together;
client/cl_chosen.c hands it to the lobby code.
*/

#include "server.h"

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

const char *SV_ChosenStats(void)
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

