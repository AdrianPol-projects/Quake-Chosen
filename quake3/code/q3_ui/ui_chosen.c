/*
Quake 3 Chosen: the ONLINE page (MIT license, see common/chosen/LICENSE).

It only runs the engine's online_* commands (code/client/cl_chosen.c) and shows the cvars the engine
fills in: online_state (the last message) and online_lobby0..5 (name, players/max, locked).
*/

#include "ui_local.h"

#define CHOSEN_BACK0	"menu/art/back_0"
#define CHOSEN_BACK1	"menu/art/back_1"
#define CHOSEN_LOBBIES	6

enum { ID_BACK = 10, ID_HOST, ID_FIND, ID_LEAVE, ID_LOBBY0 };

typedef struct
{
	menuframework_s	menu;
	menutext_s		banner;
	menufield_s		name;
	menufield_s		map;
	menufield_s		players;
	menufield_s		bots;
	menufield_s		password;
	menufield_s		server;
	menutext_s		host;
	menutext_s		find;
	menutext_s		leave;
	menutext_s		lobby[CHOSEN_LOBBIES];
	char			lobbyText[CHOSEN_LOBBIES][64];
	char			lobbyName[CHOSEN_LOBBIES][32];
	menubitmap_s	back;
} chosenmenu_t;

static chosenmenu_t s_chosen;

static void Chosen_Settings( void )
{
	trap_Cvar_Set( "online_password", s_chosen.password.field.buffer );
	trap_Cvar_Set( "online_server", s_chosen.server.field.buffer );
}

static void Chosen_Event( void *ptr, int event )
{
	int id = ( (menucommon_s *)ptr )->id;

	if ( event != QM_ACTIVATED )
		return;
	switch ( id )
	{
	case ID_BACK:
		UI_PopMenu();
		break;
	case ID_HOST:
		Chosen_Settings();
		trap_Cmd_ExecuteText( EXEC_APPEND, va( "online_host \"%s\" \"%s\" %s %s\n",
			s_chosen.name.field.buffer[0] ? s_chosen.name.field.buffer : UI_Cvar_VariableString( "name" ),
			s_chosen.map.field.buffer[0] ? s_chosen.map.field.buffer : "q3dm17",
			s_chosen.players.field.buffer[0] ? s_chosen.players.field.buffer : "8",
			s_chosen.bots.field.buffer[0] ? s_chosen.bots.field.buffer : "0" ) );
		break;
	case ID_FIND:
		Chosen_Settings();
		trap_Cmd_ExecuteText( EXEC_APPEND, "online_list\n" );
		break;
	case ID_LEAVE:
		trap_Cmd_ExecuteText( EXEC_APPEND, "online_leave\n" );
		break;
	default:
		if ( id >= ID_LOBBY0 && id < ID_LOBBY0 + CHOSEN_LOBBIES && s_chosen.lobbyName[id - ID_LOBBY0][0] )
		{
			Chosen_Settings();
			trap_Cmd_ExecuteText( EXEC_APPEND, va( "online_join \"%s\"\n", s_chosen.lobbyName[id - ID_LOBBY0] ) );
		}
		break;
	}
}

// the lobby lines and the status from the engine's cvars
static void Chosen_Draw( void )
{
	char state[256];
	int i;

	for ( i = 0; i < CHOSEN_LOBBIES; i++ )
	{
		char line[256], *tab;
		trap_Cvar_VariableStringBuffer( va( "online_lobby%d", i ), line, sizeof( line ) );
		tab = strchr( line, '\t' );
		if ( tab )
		{
			*tab = 0;
			Q_strncpyz( s_chosen.lobbyName[i], line, sizeof( s_chosen.lobbyName[i] ) );
			Com_sprintf( s_chosen.lobbyText[i], sizeof( s_chosen.lobbyText[i] ), "%s  %s", line, tab + 1 );
			s_chosen.lobby[i].generic.flags &= ~( QMF_HIDDEN | QMF_INACTIVE );
		}
		else
		{
			s_chosen.lobbyName[i][0] = 0;
			s_chosen.lobbyText[i][0] = 0;
			s_chosen.lobby[i].generic.flags |= QMF_HIDDEN | QMF_INACTIVE;
		}
	}
	Menu_Draw( &s_chosen.menu );
	trap_Cvar_VariableStringBuffer( "online_state", state, sizeof( state ) );
	UI_DrawProportionalString( 320, 440, state, UI_CENTER | UI_SMALLFONT, color_white );
}

static void Chosen_Field( menufield_s *f, const char *label, int y, int chars, int flags )
{
	f->generic.type = MTYPE_FIELD;
	f->generic.name = label;
	f->generic.flags = QMF_PULSEIFFOCUS | QMF_SMALLFONT | flags;
	f->generic.x = 200;
	f->generic.y = y;
	f->field.widthInChars = chars;
	f->field.maxchars = chars;
	Menu_AddItem( &s_chosen.menu, f );
}

static void Chosen_Button( menutext_s *t, const char *label, int id, int x, int y )
{
	t->generic.type = MTYPE_PTEXT;
	t->generic.flags = QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	t->generic.x = x;
	t->generic.y = y;
	t->generic.id = id;
	t->generic.callback = Chosen_Event;
	t->string = (char *)label;
	t->color = color_red;
	t->style = UI_LEFT | UI_SMALLFONT;
	Menu_AddItem( &s_chosen.menu, t );
}

void UI_ChosenMenu( void )
{
	int i;

	memset( &s_chosen, 0, sizeof( s_chosen ) );
	trap_R_RegisterShaderNoMip( CHOSEN_BACK0 );
	trap_R_RegisterShaderNoMip( CHOSEN_BACK1 );
	s_chosen.menu.wrapAround = qtrue;
	s_chosen.menu.fullscreen = qtrue;
	s_chosen.menu.draw = Chosen_Draw;

	s_chosen.banner.generic.type = MTYPE_BTEXT;
	s_chosen.banner.generic.x = 320;
	s_chosen.banner.generic.y = 16;
	s_chosen.banner.string = "ONLINE";
	s_chosen.banner.color = color_white;
	s_chosen.banner.style = UI_CENTER;
	Menu_AddItem( &s_chosen.menu, &s_chosen.banner );

	Chosen_Field( &s_chosen.name, "Lobby:", 70, 20, 0 );
	Chosen_Field( &s_chosen.map, "Map:", 90, 16, 0 );
	Chosen_Field( &s_chosen.players, "Players:", 110, 2, QMF_NUMBERSONLY );
	Chosen_Field( &s_chosen.bots, "Bots:", 130, 2, QMF_NUMBERSONLY );
	Chosen_Field( &s_chosen.password, "Password:", 150, 20, 0 );
	Chosen_Field( &s_chosen.server, "Server:", 170, 30, 0 );
	Q_strncpyz( s_chosen.map.field.buffer, "q3dm17", sizeof( s_chosen.map.field.buffer ) );
	Q_strncpyz( s_chosen.players.field.buffer, "8", sizeof( s_chosen.players.field.buffer ) );
	Q_strncpyz( s_chosen.bots.field.buffer, "3", sizeof( s_chosen.bots.field.buffer ) );
	trap_Cvar_VariableStringBuffer( "online_password", s_chosen.password.field.buffer, sizeof( s_chosen.password.field.buffer ) );
	trap_Cvar_VariableStringBuffer( "online_server", s_chosen.server.field.buffer, sizeof( s_chosen.server.field.buffer ) );

	Chosen_Button( &s_chosen.host, "HOST A LOBBY", ID_HOST, 80, 200 );
	Chosen_Button( &s_chosen.find, "FIND LOBBIES", ID_FIND, 260, 200 );
	Chosen_Button( &s_chosen.leave, "LEAVE", ID_LEAVE, 440, 200 );
	for ( i = 0; i < CHOSEN_LOBBIES; i++ )
	{
		Chosen_Button( &s_chosen.lobby[i], s_chosen.lobbyText[i], ID_LOBBY0 + i, 80, 240 + i * 26 );
		s_chosen.lobby[i].color = color_white;
	}

	s_chosen.back.generic.type = MTYPE_BITMAP;
	s_chosen.back.generic.name = CHOSEN_BACK0;
	s_chosen.back.generic.flags = QMF_LEFT_JUSTIFY | QMF_PULSEIFFOCUS;
	s_chosen.back.generic.callback = Chosen_Event;
	s_chosen.back.generic.id = ID_BACK;
	s_chosen.back.generic.x = 0;
	s_chosen.back.generic.y = 480 - 64;
	s_chosen.back.width = 128;
	s_chosen.back.height = 64;
	s_chosen.back.focuspic = CHOSEN_BACK1;
	Menu_AddItem( &s_chosen.menu, &s_chosen.back );

	trap_Cmd_ExecuteText( EXEC_APPEND, "online_list\n" );
	UI_PushMenu( &s_chosen.menu );
}
