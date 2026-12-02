/*
Quake 1 Chosen: the ONLINE LOBBIES page of the Multiplayer menu (MIT license, see common/chosen/LICENSE).
It runs the online_* commands (ch_online.c) and shows the lobbies and the last message.
*/

#include "quakedef.h"
#include "../../common/chosen/chosen_online.h"

#define CH_LOBBIES 8

static int ch_cursor;
static int ch_bots = 3;
static int ch_players = 8;
static int ch_map;
static const char *const ch_maps[] = { "dm1", "dm2", "dm3", "dm4", "dm5", "dm6", "e1m1", "e1m2", "e1m6", "start" };
static char ch_names[CH_LOBBIES][32];
static int ch_count;

enum { CH_MAP, CH_PLAYERS, CH_BOTS, CH_HOST, CH_FIND, CH_LEAVE, CH_FIRSTLOBBY };

void M_Menu_Chosen_f (void)
{
	IN_Deactivate (modestate == MS_WINDOWED);
	key_dest = key_menu;
	m_state = m_chosen;
	m_entersound = true;
	if (!ch_map)
		ch_map = 3;	// dm4
	Cbuf_AddText ("online_list\n");
}

static void Chosen_ReadLobbies (void)
{
	const char *p = Chosen_Lobbies ();
	ch_count = 0;
	while (*p && ch_count < CH_LOBBIES)
	{
		int len = 0;
		while (p[len] && p[len] != '\t' && p[len] != '\n' && len < 31)
			len++;
		memcpy (ch_names[ch_count], p, len);
		ch_names[ch_count][len] = 0;
		ch_count++;
		p = strchr (p, '\n');
		if (!p)
			break;
		p++;
	}
}

void M_Chosen_Draw (void)
{
	int y = 32, i;
	const char *p;
	qpic_t *pic = Draw_CachePic ("gfx/p_multi.lmp");

	Chosen_ReadLobbies ();
	M_DrawTransPic (16, 4, Draw_CachePic ("gfx/qplaque.lmp"));
	M_DrawPic ((320 - pic->width) / 2, 4, pic);
	M_PrintWhite (64, y, "ONLINE LOBBIES (no port forwarding)");
	y += 16;
	M_Print (64, y, va ("Map        %s", ch_maps[ch_map])); y += 8;
	M_Print (64, y, va ("Players    %d", ch_players)); y += 8;
	M_Print (64, y, va ("Bots       %d", ch_bots)); y += 8;
	M_Print (64, y, "Host a lobby"); y += 8;
	M_Print (64, y, "Find lobbies"); y += 8;
	M_Print (64, y, "Leave the lobby"); y += 12;

	// the lobbies of the last list: name, players/max
	p = Chosen_Lobbies ();
	for (i = 0; i < ch_count; i++)
	{
		char line[64], name[32], players[8], max[8];
		int f;
		const char *q = p;
		q_strlcpy (name, ch_names[i], sizeof (name));
		players[0] = max[0] = 0;
		for (f = 0; f < 4 && q; f++)
		{
			q = strchr (q, '\t');
			if (q)
				q++;
			if (q && f == 1)
				sscanf (q, "%7[^\t]", players);
			if (q && f == 2)
				sscanf (q, "%7[^\t]", max);
		}
		q_snprintf (line, sizeof (line), "%-22s %s/%s", name, players, max);
		M_PrintWhite (64, y + i * 8, line);
		p = strchr (p, '\n');
		p = p ? p + 1 : "";
	}
	if (!ch_count)
		M_Print (64, y, "(no lobbies: Find lobbies)");

	// the cursor
	i = ch_cursor < CH_FIRSTLOBBY ? 48 + ch_cursor * 8 : y + (ch_cursor - CH_FIRSTLOBBY) * 8;
	M_DrawCharacter (52, i, 12 + ((int)(realtime * 4) & 1));

	M_PrintWhite (8, 180, Chosen_State ());
}

void M_Chosen_Key (int key)
{
	int items = CH_FIRSTLOBBY + ch_count;

	switch (key)
	{
	case K_ESCAPE:
	case K_BBUTTON:
		M_Menu_MultiPlayer_f ();
		break;
	case K_DOWNARROW:
		S_LocalSound ("misc/menu1.wav");
		if (++ch_cursor >= items)
			ch_cursor = 0;
		break;
	case K_UPARROW:
		S_LocalSound ("misc/menu1.wav");
		if (--ch_cursor < 0)
			ch_cursor = items - 1;
		break;
	case K_LEFTARROW:
	case K_RIGHTARROW:
		S_LocalSound ("misc/menu3.wav");
		if (ch_cursor == CH_MAP)
			ch_map = (ch_map + (key == K_LEFTARROW ? Q_COUNTOF (ch_maps) - 1 : 1)) % Q_COUNTOF (ch_maps);
		else if (ch_cursor == CH_PLAYERS)
			ch_players = CLAMP (2, ch_players + (key == K_LEFTARROW ? -1 : 1), 16);
		else if (ch_cursor == CH_BOTS)
			ch_bots = CLAMP (0, ch_bots + (key == K_LEFTARROW ? -1 : 1), 15);
		break;
	case K_ENTER:
	case K_KP_ENTER:
	case K_ABUTTON:
		m_entersound = true;
		if (ch_cursor == CH_HOST)
		{
			key_dest = key_game;
			m_state = m_none;
			Cbuf_AddText (va ("online_host \"%s\" %s %d %d\n", cl_name.string, ch_maps[ch_map], ch_players, ch_bots));
		}
		else if (ch_cursor == CH_FIND)
			Cbuf_AddText ("online_list\n");
		else if (ch_cursor == CH_LEAVE)
			Cbuf_AddText ("online_leave\n");
		else if (ch_cursor >= CH_FIRSTLOBBY && ch_cursor - CH_FIRSTLOBBY < ch_count)
		{
			key_dest = key_game;
			m_state = m_none;
			Cbuf_AddText (va ("online_join \"%s\"\n", ch_names[ch_cursor - CH_FIRSTLOBBY]));
		}
		break;
	}
}
