/*
Quake 2 Chosen: the live page's stats from the host's server (MIT license, see common/chosen/LICENSE).
In the server code because the client's and the server's headers can't be used together;
client/cl_chosen.c hands it to the lobby code. The format is NotBlood Chosen's (online.cpp).
*/

#include <stdio.h>

#include "header/server.h"

static int JsonString(char *p, int size, const char *text)
{
	int n = 0;

	if (size < 4)
		return 0;
	p[n++] = '"';
	for (; *text && n < size - 3; text++)
	{
		unsigned char c = (unsigned char)*text & 127;
		if (c == '"' || c == '\\')
			p[n++] = '\\';
		if (c >= 32 && c < 127)
			p[n++] = c;
	}
	p[n++] = '"';
	p[n] = 0;
	return n;
}

const char *
SV_ChosenStats(void)
{
	static char buf[4096];
	char *p = buf, *end = buf + sizeof(buf) - 64;
	int i, first = 1;

	if (sv.state != ss_game || !ge)
		return NULL;
	p += snprintf(p, end - p, "{\"v\":1,\"mode\":\"%s\",\"level\":", Cvar_VariableValue("coop") ? "Co-op" : "Deathmatch");
	p += JsonString(p, end - p, sv.name);
	p += snprintf(p, end - p, ",\"diff\":\"\",\"players\":[");
	for (i = 0; i < (int)maxclients->value && p < end - 300; i++)
	{
		client_t *cl = &svs.clients[i];
		edict_t *e = EDICT_NUM(i + 1);
		player_state_t *ps;

		if (cl->state != cs_spawned || !e->client)
			continue;
		ps = &e->client->ps;
		p += snprintf(p, end - p, "%s{\"id\":%d,\"name\":", first ? "" : ",", i + 1);
		first = 0;
		p += JsonString(p, end - p, cl->name);
		p += snprintf(p, end - p,
			",\"alive\":%d,\"health\":%d,\"armor\":[0,0,0],\"weapon\":\"\",\"wid\":0,\"ammo\":0,\"weapons\":[],\"keys\":[],"
			"\"items\":[],\"powerups\":[],\"frags\":%d,\"deaths\":0,\"ping\":%d,\"x\":%d,\"y\":%d,\"z\":%d,\"ang\":%d}",
			ps->stats[STAT_HEALTH] > 0, ps->stats[STAT_HEALTH], ps->stats[STAT_FRAGS], cl->ping, ps->pmove.origin[0] / 8,
			ps->pmove.origin[1] / 8, ps->pmove.origin[2] / 8, ((int)(ps->viewangles[YAW] * 2048 / 360)) & 2047);
	}
	snprintf(p, end + 60 - p, "],\"enemies\":[]}");
	return buf;
}
