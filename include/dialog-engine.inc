#if defined _DIALOG_ENGINE_INCLUDED
	#endinput
#endif
#define _DIALOG_ENGINE_INCLUDED

#pragma tabsize 4

/**
 * <library name="dialog-engine" summary="Declarative dialog engine for SA-MP and open.mp.">
 *   <summary pawndoc="true">
 *     Lightweight include-only dialog engine. Allows registering dialogs by string name,
 *     dynamic ID allocation inside a reserved range, and handler chaining via public callbacks.
 *   </summary>
 * </library>
 */

#include <a_samp>

#if !defined BASIC_DIALOGS_COUNT
	#if defined ShowPlayerDialog || defined OnDialogResponse
		#warning [dialog-engine] BASIC_DIALOGS_COUNT not defined, but legacy dialog code detected. Please define it before including dialog-engine.
	#endif
	#define BASIC_DIALOGS_COUNT (1000)
#endif

#if !defined MAX_ENGINE_DIALOGS
	#define MAX_ENGINE_DIALOGS (256)
#endif

#if !defined MAX_DIALOG_NAME
	#define MAX_DIALOG_NAME (32)
#endif

#if !defined MAX_DIALOG_TITLE
	#define MAX_DIALOG_TITLE (64)
#endif

#if !defined MAX_DIALOG_BODY
	#define MAX_DIALOG_BODY (2048)
#endif

#if !defined MAX_DIALOG_BUTTON
	#define MAX_DIALOG_BUTTON (32)
#endif

#if !defined DIALOG_ENGINE_DEFAULT_TIMEOUT
	#define DIALOG_ENGINE_DEFAULT_TIMEOUT (0)
#endif

#if !defined INVALID_TIMER
	#define INVALID_TIMER (-1)
#endif

#define DIALOG_ENGINE_FIRST_ID (BASIC_DIALOGS_COUNT + 1)
#define DIALOG_ENGINE_LAST_ID  (BASIC_DIALOGS_COUNT + MAX_ENGINE_DIALOGS)

#define DIALOG_FLAG_NONE       (0)
#define DIALOG_FLAG_CREATED    (1)

enum E_DIALOG_INFO
{
	E_DIALOG_USED,
	E_DIALOG_NAME[MAX_DIALOG_NAME],
	E_DIALOG_TITLE[MAX_DIALOG_TITLE],
	E_DIALOG_BODY[MAX_DIALOG_BODY],
	E_DIALOG_BUTTON1[MAX_DIALOG_BUTTON],
	E_DIALOG_BUTTON2[MAX_DIALOG_BUTTON],
	E_DIALOG_STYLE,
	E_DIALOG_HANDLER[MAX_DIALOG_NAME],
	E_DIALOG_FLAGS,
	E_DIALOG_TIMEOUT_MS,
	E_DIALOG_TAG
};

static
	g_Dialogs[MAX_ENGINE_DIALOGS][E_DIALOG_INFO],
	g_ActiveDialog[MAX_PLAYERS],
	g_InEngineDialog[MAX_PLAYERS],
	g_DialogTimer[MAX_PLAYERS];

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static stock Dialog_FindFreeSlot()
{
	for (new i = 0; i < MAX_ENGINE_DIALOGS; i++)
	{
		if (!g_Dialogs[i][E_DIALOG_USED])
		{
			return i;
		}
	}
	return -1;
}

static stock Dialog_GetEngineId(dialogid)
{
	if (dialogid < DIALOG_ENGINE_FIRST_ID || dialogid > DIALOG_ENGINE_LAST_ID)
	{
		return -1;
	}
	return dialogid - DIALOG_ENGINE_FIRST_ID;
}

static stock Dialog_IsLegacy(dialogid)
{
	return (dialogid >= 0 && dialogid <= BASIC_DIALOGS_COUNT);
}

stock Dialog_StrLenEmpty(const str[])
{
	return (str[0] == EOS);
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

/**
 * <summary>Creates a reusable engine dialog.</summary>
 * <param name="name">Unique name used to reference this dialog.</param>
 * <returns>Engine dialog slot index, or -1 on failure.</returns>
 */
stock DialogCreate(const name[])
{
	new slot = Dialog_FindFreeSlot();
	if (slot == -1)
	{
		printf("[dialog-engine] DialogCreate failed: no free slots (max %d)", MAX_ENGINE_DIALOGS);
		return -1;
	}

	g_Dialogs[slot][E_DIALOG_USED] = 1;
	g_Dialogs[slot][E_DIALOG_FLAGS] = DIALOG_FLAG_CREATED;
	g_Dialogs[slot][E_DIALOG_STYLE] = DIALOG_STYLE_MSGBOX;
	g_Dialogs[slot][E_DIALOG_BUTTON1][0] = EOS;
	g_Dialogs[slot][E_DIALOG_BUTTON2][0] = EOS;
	g_Dialogs[slot][E_DIALOG_TITLE][0] = EOS;
	g_Dialogs[slot][E_DIALOG_BODY][0] = EOS;
	g_Dialogs[slot][E_DIALOG_HANDLER][0] = EOS;
	g_Dialogs[slot][E_DIALOG_TIMEOUT_MS] = 0;
	g_Dialogs[slot][E_DIALOG_TAG] = 0;

	strmid(g_Dialogs[slot][E_DIALOG_NAME], name, 0, MAX_DIALOG_NAME, MAX_DIALOG_NAME);
	return slot;
}

/**
 * <summary>Destroys an engine dialog.</summary>
 * <param name="slot">Slot returned by DialogCreate.</param>
 */
stock DialogDestroy(slot)
{
	if (slot < 0 || slot >= MAX_ENGINE_DIALOGS)
	{
		return 0;
	}
	g_Dialogs[slot][E_DIALOG_USED] = 0;
	return 1;
}

/**
 * <summary>Sets dialog style (MSGBOX, INPUT, LIST, etc.).</summary>
 */
stock DialogSetStyle(slot, style)
{
	if (slot < 0 || slot >= MAX_ENGINE_DIALOGS || !g_Dialogs[slot][E_DIALOG_USED])
	{
		return 0;
	}
	g_Dialogs[slot][E_DIALOG_STYLE] = style;
	return 1;
}

/**
 * <summary>Sets dialog title.</summary>
 */
stock DialogSetTitle(slot, const title[])
{
	if (slot < 0 || slot >= MAX_ENGINE_DIALOGS || !g_Dialogs[slot][E_DIALOG_USED])
	{
		return 0;
	}
	strmid(g_Dialogs[slot][E_DIALOG_TITLE], title, 0, MAX_DIALOG_TITLE, MAX_DIALOG_TITLE);
	return 1;
}

/**
 * <summary>Sets dialog body/caption text.</summary>
 */
stock DialogSetBody(slot, const body[])
{
	if (slot < 0 || slot >= MAX_ENGINE_DIALOGS || !g_Dialogs[slot][E_DIALOG_USED])
	{
		return 0;
	}
	strmid(g_Dialogs[slot][E_DIALOG_BODY], body, 0, MAX_DIALOG_BODY, MAX_DIALOG_BODY);
	return 1;
}

/**
 * <summary>Sets button labels.</summary>
 */
stock DialogSetButtons(slot, const button1[], const button2[] = "")
{
	if (slot < 0 || slot >= MAX_ENGINE_DIALOGS || !g_Dialogs[slot][E_DIALOG_USED])
	{
		return 0;
	}
	strmid(g_Dialogs[slot][E_DIALOG_BUTTON1], button1, 0, MAX_DIALOG_BUTTON, MAX_DIALOG_BUTTON);
	strmid(g_Dialogs[slot][E_DIALOG_BUTTON2], button2, 0, MAX_DIALOG_BUTTON, MAX_DIALOG_BUTTON);
	return 1;
}

/**
 * <summary>Sets the handler callback name for this dialog.</summary>
 */
stock DialogSetHandler(slot, const handler[])
{
	if (slot < 0 || slot >= MAX_ENGINE_DIALOGS || !g_Dialogs[slot][E_DIALOG_USED])
	{
		return 0;
	}
	strmid(g_Dialogs[slot][E_DIALOG_HANDLER], handler, 0, MAX_DIALOG_NAME, MAX_DIALOG_NAME);
	return 1;
}

/**
 * <summary>Sets a timeout in milliseconds for this dialog.</summary>
 * <remarks>0 means no timeout.</remarks>
 */
stock DialogSetTimeout(slot, milliseconds)
{
	if (slot < 0 || slot >= MAX_ENGINE_DIALOGS || !g_Dialogs[slot][E_DIALOG_USED])
	{
		return 0;
	}
	g_Dialogs[slot][E_DIALOG_TIMEOUT_MS] = milliseconds;
	return 1;
}

/**
 * <summary>Sets an arbitrary integer tag/context value for the dialog.</summary>
 */
stock DialogSetTag(slot, tag)
{
	if (slot < 0 || slot >= MAX_ENGINE_DIALOGS || !g_Dialogs[slot][E_DIALOG_USED])
	{
		return 0;
	}
	g_Dialogs[slot][E_DIALOG_TAG] = tag;
	return 1;
}

/**
 * <summary>Returns the dialog tag/context value.</summary>
 */
stock DialogGetTag(slot)
{
	if (slot < 0 || slot >= MAX_ENGINE_DIALOGS || !g_Dialogs[slot][E_DIALOG_USED])
	{
		return 0;
	}
	return g_Dialogs[slot][E_DIALOG_TAG];
}

/**
 * <summary>Shows an engine dialog to a player.</summary>
 * <returns>1 on success, 0 on failure.</returns>
 */
stock ShowEngineDialog(playerid, slot)
{
	if (playerid < 0 || playerid >= MAX_PLAYERS)
	{
		return 0;
	}
	if (slot < 0 || slot >= MAX_ENGINE_DIALOGS || !g_Dialogs[slot][E_DIALOG_USED])
	{
		return 0;
	}

	new dialogid = DIALOG_ENGINE_FIRST_ID + slot;
	new bool:result = ShowPlayerDialog(
		playerid,
		dialogid,
		DIALOG_STYLE:g_Dialogs[slot][E_DIALOG_STYLE],
		g_Dialogs[slot][E_DIALOG_TITLE],
		g_Dialogs[slot][E_DIALOG_BODY],
		g_Dialogs[slot][E_DIALOG_BUTTON1],
		g_Dialogs[slot][E_DIALOG_BUTTON2]
	);

	if (result)
	{
		g_ActiveDialog[playerid] = slot;
		g_InEngineDialog[playerid] = 1;

		if (g_DialogTimer[playerid] != INVALID_TIMER)
		{
			KillTimer(g_DialogTimer[playerid]);
			g_DialogTimer[playerid] = INVALID_TIMER;
		}

		new timeout = g_Dialogs[slot][E_DIALOG_TIMEOUT_MS];
		if (timeout <= 0)
		{
			timeout = DIALOG_ENGINE_DEFAULT_TIMEOUT;
		}
		if (timeout > 0)
		{
			g_DialogTimer[playerid] = SetTimerEx("Dialog_OnTimeout", timeout, false, "ii", playerid, slot);
		}

		#if defined DIALOG_ENGINE_DEBUG
			printf("[dialog-engine] ShowEngineDialog playerid=%d slot=%d dialogid=%d timeout=%d", playerid, slot, dialogid, timeout);
		#endif
	}

	return _:result;
}

/**
 * <summary>Hides the currently shown dialog from the player.</summary>
 */
stock HideEngineDialog(playerid)
{
	if (playerid < 0 || playerid >= MAX_PLAYERS)
	{
		return 0;
	}

	if (g_DialogTimer[playerid] != INVALID_TIMER)
	{
		KillTimer(g_DialogTimer[playerid]);
		g_DialogTimer[playerid] = INVALID_TIMER;
	}

	g_ActiveDialog[playerid] = -1;
	g_InEngineDialog[playerid] = 0;
	return _:ShowPlayerDialog(playerid, -1, DIALOG_STYLE_MSGBOX, "", "", "", "");
}

/**
 * <summary>Returns true if the player currently has an engine dialog open.</summary>
 */
stock IsPlayerInEngineDialog(playerid)
{
	if (playerid < 0 || playerid >= MAX_PLAYERS)
	{
		return 0;
	}
	return g_InEngineDialog[playerid];
}

/**
 * <summary>Returns the active engine dialog slot for a player, or -1.</summary>
 */
stock GetPlayerActiveDialogSlot(playerid)
{
	if (playerid < 0 || playerid >= MAX_PLAYERS)
	{
		return -1;
	}
	return g_ActiveDialog[playerid];
}

/**
 * <summary>Alias for ShowEngineDialog for naming consistency.</summary>
 */
stock DialogShowForPlayer(playerid, slot)
{
	return ShowEngineDialog(playerid, slot);
}

/**
 * <summary>Alias for HideEngineDialog for naming consistency.</summary>
 */
stock DialogHideForPlayer(playerid)
{
	return HideEngineDialog(playerid);
}

/**
 * <summary>Shows an engine dialog to all connected players.</summary>
 */
stock DialogShowForAll(slot)
{
	if (slot < 0 || slot >= MAX_ENGINE_DIALOGS || !g_Dialogs[slot][E_DIALOG_USED])
	{
		return 0;
	}

	new count = 0;
	for (new i = 0; i < MAX_PLAYERS; i++)
	{
		if (IsPlayerConnected(i))
		{
			if (ShowEngineDialog(i, slot))
			{
				count++;
			}
		}
	}
	return count;
}

/**
 * <summary>Hides the active engine dialog from all players.</summary>
 */
stock DialogHideForAll()
{
	new count = 0;
	for (new i = 0; i < MAX_PLAYERS; i++)
	{
		if (IsPlayerConnected(i) && IsPlayerInEngineDialog(i))
		{
			if (HideEngineDialog(i))
			{
				count++;
			}
		}
	}
	return count;
}

// ---------------------------------------------------------------------------
// Hook for OnDialogResponse (ALS pattern)
// ---------------------------------------------------------------------------

#if defined _ALS_OnDialogResponse
	#error dialog-engine: OnDialogResponse hook conflict. Include dialog-engine before other ALS hooks.
#endif

#define _ALS_OnDialogResponse
#define OnDialogResponse DE_OnDialogResponse

forward DE_OnDialogResponse(playerid, dialogid, response, listitem, inputtext[]);

#undef OnDialogResponse
public OnDialogResponse(playerid, dialogid, response, listitem, inputtext[])
{
	if (Dialog_IsLegacy(dialogid))
	{
		return DE_OnDialogResponse(playerid, dialogid, response, listitem, inputtext);
	}

	new slot = Dialog_GetEngineId(dialogid);
	if (slot < 0 || slot >= MAX_ENGINE_DIALOGS || !g_Dialogs[slot][E_DIALOG_USED])
	{
		return DE_OnDialogResponse(playerid, dialogid, response, listitem, inputtext);
	}

	g_InEngineDialog[playerid] = 0;
	g_ActiveDialog[playerid] = -1;

	if (g_DialogTimer[playerid] != INVALID_TIMER)
	{
		KillTimer(g_DialogTimer[playerid]);
		g_DialogTimer[playerid] = INVALID_TIMER;
	}

	#if defined DIALOG_ENGINE_DEBUG
		printf("[dialog-engine] OnDialogResponse playerid=%d dialogid=%d response=%d listitem=%d inputtext='%s'", playerid, dialogid, response, listitem, inputtext);
	#endif

	if (!Dialog_StrLenEmpty(g_Dialogs[slot][E_DIALOG_HANDLER]))
	{
		CallLocalFunction(
			g_Dialogs[slot][E_DIALOG_HANDLER],
			"iiiis",
			playerid,
			dialogid,
			response,
			listitem,
			inputtext
		);
	}

	return 1;
}
#define OnDialogResponse DE_OnDialogResponse

// ---------------------------------------------------------------------------
// Timeout handler
// ---------------------------------------------------------------------------

#if defined _ALS_OnGameModeInit
	#error dialog-engine: OnGameModeInit hook conflict. Include dialog-engine before other ALS hooks.
#endif

#define _ALS_OnGameModeInit
#define OnGameModeInit DE_OnGameModeInit

forward DE_OnGameModeInit();

#undef OnGameModeInit
public OnGameModeInit()
{
	for (new i = 0; i < MAX_PLAYERS; i++)
	{
		g_ActiveDialog[i] = -1;
		g_InEngineDialog[i] = 0;
		g_DialogTimer[i] = INVALID_TIMER;
	}

	#if defined _INLINE_DIALOGS_INCLUDED
		Inline_OnGameModeInit();
	#endif

	#if defined _PAGED_DIALOGS_INCLUDED
		Paged_OnGameModeInit();
	#endif

	return DE_OnGameModeInit();
}
#define OnGameModeInit DE_OnGameModeInit

#if defined _INLINE_DIALOGS_INCLUDED
	forward Inline_OnGameModeInit();
	forward Inline_OnPlayerDisconnect(playerid, reason);
#endif

#if defined _PAGED_DIALOGS_INCLUDED
	forward Paged_OnGameModeInit();
	forward Paged_OnPlayerDisconnect(playerid, reason);
#endif

#if defined _ALS_OnPlayerDisconnect
	#error dialog-engine: OnPlayerDisconnect hook conflict. Include dialog-engine before other ALS hooks.
#endif

#define _ALS_OnPlayerDisconnect
#define OnPlayerDisconnect DE_OnPlayerDisconnect

forward DE_OnPlayerDisconnect(playerid, reason);

#undef OnPlayerDisconnect
public OnPlayerDisconnect(playerid, reason)
{
	if (playerid < 0 || playerid >= MAX_PLAYERS)
	{
		return 0;
	}

	if (g_DialogTimer[playerid] != INVALID_TIMER)
	{
		KillTimer(g_DialogTimer[playerid]);
		g_DialogTimer[playerid] = INVALID_TIMER;
	}

	g_ActiveDialog[playerid] = -1;
	g_InEngineDialog[playerid] = 0;

	#if defined _INLINE_DIALOGS_INCLUDED
		Inline_OnPlayerDisconnect(playerid, reason);
	#endif

	#if defined _PAGED_DIALOGS_INCLUDED
		Paged_OnPlayerDisconnect(playerid, reason);
	#endif

	return DE_OnPlayerDisconnect(playerid, reason);
}
#define OnPlayerDisconnect DE_OnPlayerDisconnect

forward Dialog_OnTimeout(playerid, slot);
public Dialog_OnTimeout(playerid, slot)
{
	if (playerid < 0 || playerid >= MAX_PLAYERS)
	{
		return 0;
	}
	if (g_ActiveDialog[playerid] != slot)
	{
		return 0;
	}

	g_DialogTimer[playerid] = INVALID_TIMER;
	HideEngineDialog(playerid);

	#if defined DIALOG_ENGINE_DEBUG
		printf("[dialog-engine] Dialog_OnTimeout playerid=%d slot=%d", playerid, slot);
	#endif

	if (!Dialog_StrLenEmpty(g_Dialogs[slot][E_DIALOG_HANDLER]))
	{
		CallLocalFunction(
			g_Dialogs[slot][E_DIALOG_HANDLER],
			"iiiis",
			playerid,
			DIALOG_ENGINE_FIRST_ID + slot,
			0,
			0,
			""
		);
	}

	return 1;
}
