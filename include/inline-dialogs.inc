#if defined _INLINE_DIALOGS_INCLUDED
	#endinput
#endif
#define _INLINE_DIALOGS_INCLUDED

#pragma tabsize 4

/**
 * <library name="inline-dialogs" summary="Declarative multi-step dialog chains for dialog-engine.">
 *   <summary pawndoc="true">
 *     Build reusable dialog chains with automatic next/previous navigation.
 *     A single engine dialog slot is shared across all steps in a chain.
 *   </summary>
 * </library>
 */

#include "dialog-engine.inc"

#if !defined MAX_INLINE_STEPS
	#define MAX_INLINE_STEPS (16)
#endif

#if !defined MAX_INLINE_HANDLER
	#define MAX_INLINE_HANDLER (32)
#endif

#if !defined MAX_INLINE_CAPTION
	#define MAX_INLINE_CAPTION (64)
#endif

enum E_INLINE_STEP
{
	E_STEP_STYLE,
	E_STEP_BODY[2048],
	E_STEP_BUTTON1[MAX_DIALOG_BUTTON],
	E_STEP_BUTTON2[MAX_DIALOG_BUTTON],
	E_STEP_HANDLER[MAX_INLINE_HANDLER],
	bool:E_STEP_HAS_PREV
};

enum E_INLINE_CHAIN
{
	E_CHAIN_USED,
	E_CHAIN_DIALOG_SLOT,
	E_CHAIN_CAPTION[MAX_INLINE_CAPTION],
	E_CHAIN_STEP_COUNT,
	E_CHAIN_TAG
};

static
	g_Chains[MAX_ENGINE_DIALOGS][E_INLINE_CHAIN],
	g_ChainSteps[MAX_ENGINE_DIALOGS][MAX_INLINE_STEPS][E_INLINE_STEP],
	g_PlayerStep[MAX_PLAYERS],
	g_PlayerChain[MAX_PLAYERS];

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static stock Inline_FindFreeSlot()
{
	for (new i = 0; i < MAX_ENGINE_DIALOGS; i++)
	{
		if (!g_Chains[i][E_CHAIN_USED])
		{
			return i;
		}
	}
	return -1;
}

static stock Inline_ResetPlayerState(playerid)
{
	g_PlayerChain[playerid] = -1;
	g_PlayerStep[playerid] = -1;
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

/**
 * <summary>Creates a new inline dialog chain.</summary>
 */
stock InlineCreate(const name[])
{
	new slot = Inline_FindFreeSlot();
	if (slot == -1)
	{
		printf("[inline-dialogs] InlineCreate failed: no free slots.");
		return -1;
	}

	new dialogSlot = DialogCreate(name);
	if (dialogSlot == -1)
	{
		printf("[inline-dialogs] InlineCreate failed: could not create engine dialog.");
		return -1;
	}

	g_Chains[slot][E_CHAIN_USED] = 1;
	g_Chains[slot][E_CHAIN_DIALOG_SLOT] = dialogSlot;
	g_Chains[slot][E_CHAIN_STEP_COUNT] = 0;
	g_Chains[slot][E_CHAIN_CAPTION][0] = EOS;
	g_Chains[slot][E_CHAIN_TAG] = 0;

	return slot;
}

/**
 * <summary>Destroys an inline chain and its underlying engine dialog.</summary>
 */
stock InlineDestroy(slot)
{
	if (slot < 0 || slot >= MAX_ENGINE_DIALOGS || !g_Chains[slot][E_CHAIN_USED])
	{
		return 0;
	}

	DialogDestroy(g_Chains[slot][E_CHAIN_DIALOG_SLOT]);
	g_Chains[slot][E_CHAIN_USED] = 0;
	g_Chains[slot][E_CHAIN_DIALOG_SLOT] = -1;
	g_Chains[slot][E_CHAIN_STEP_COUNT] = 0;
	return 1;
}

/**
 * <summary>Sets the caption used for all steps in the chain.</summary>
 */
stock InlineCaption(slot, const caption[])
{
	if (slot < 0 || slot >= MAX_ENGINE_DIALOGS || !g_Chains[slot][E_CHAIN_USED])
	{
		return 0;
	}
	strmid(g_Chains[slot][E_CHAIN_CAPTION], caption, 0, MAX_INLINE_CAPTION, MAX_INLINE_CAPTION);
	return 1;
}

/**
 * <summary>Adds a step to the chain.</summary>
 */
stock InlineAddStep(slot, style, const body[], const button1[], const button2[] = "", const handler[] = "")
{
	if (slot < 0 || slot >= MAX_ENGINE_DIALOGS || !g_Chains[slot][E_CHAIN_USED])
	{
		return 0;
	}

	new step = g_Chains[slot][E_CHAIN_STEP_COUNT];
	if (step >= MAX_INLINE_STEPS)
	{
		printf("[inline-dialogs] InlineAddStep failed: max steps reached.");
		return 0;
	}

	g_ChainSteps[slot][step][E_STEP_STYLE] = style;
	g_ChainSteps[slot][step][E_STEP_BODY][0] = EOS;
	g_ChainSteps[slot][step][E_STEP_BUTTON1][0] = EOS;
	g_ChainSteps[slot][step][E_STEP_BUTTON2][0] = EOS;
	g_ChainSteps[slot][step][E_STEP_HANDLER][0] = EOS;
	g_ChainSteps[slot][step][E_STEP_HAS_PREV] = (step > 0);

	strmid(g_ChainSteps[slot][step][E_STEP_BODY], body, 0, 2048, 2048);
	strmid(g_ChainSteps[slot][step][E_STEP_BUTTON1], button1, 0, MAX_DIALOG_BUTTON, MAX_DIALOG_BUTTON);
	strmid(g_ChainSteps[slot][step][E_STEP_BUTTON2], button2, 0, MAX_DIALOG_BUTTON, MAX_DIALOG_BUTTON);
	strmid(g_ChainSteps[slot][step][E_STEP_HANDLER], handler, 0, MAX_INLINE_HANDLER, MAX_INLINE_HANDLER);

	g_Chains[slot][E_CHAIN_STEP_COUNT]++;
	return 1;
}

/**
 * <summary>Adds a final result step (no next step).</summary>
 */
stock InlineAddResult(slot, style, const body[], const button1[], const button2[] = "", const handler[] = "")
{
	return InlineAddStep(slot, style, body, button1, button2, handler);
}

/**
 * <summary>Shows the first step of the chain to the player.</summary>
 */
stock InlineShow(playerid, slot)
{
	if (playerid < 0 || playerid >= MAX_PLAYERS)
	{
		return 0;
	}
	if (slot < 0 || slot >= MAX_ENGINE_DIALOGS || !g_Chains[slot][E_CHAIN_USED])
	{
		return 0;
	}
	if (g_Chains[slot][E_CHAIN_STEP_COUNT] <= 0)
	{
		return 0;
	}

	g_PlayerChain[playerid] = slot;
	g_PlayerStep[playerid] = 0;
	return Inline_ShowStep(playerid, slot, 0);
}

/**
 * <summary>Navigates to a specific step in the player's active chain.</summary>
 */
stock InlineNav(playerid, step)
{
	if (playerid < 0 || playerid >= MAX_PLAYERS)
	{
		return 0;
	}
	new slot = g_PlayerChain[playerid];
	if (slot < 0 || slot >= MAX_ENGINE_DIALOGS || !g_Chains[slot][E_CHAIN_USED])
	{
		return 0;
	}
	if (step < 0 || step >= g_Chains[slot][E_CHAIN_STEP_COUNT])
	{
		return 0;
	}

	g_PlayerStep[playerid] = step;
	return Inline_ShowStep(playerid, slot, step);
}

/**
 * <summary>Navigates forward one step in the chain.</summary>
 */
stock InlineNext(playerid)
{
	return InlineNav(playerid, g_PlayerStep[playerid] + 1);
}

/**
 * <summary>Navigates back one step in the chain.</summary>
 */
stock InlineBack(playerid)
{
	return InlineNav(playerid, g_PlayerStep[playerid] - 1);
}

/**
 * <summary>Returns the player's current step index.</summary>
 */
stock InlineGetStep(playerid)
{
	if (playerid < 0 || playerid >= MAX_PLAYERS)
	{
		return -1;
	}
	return g_PlayerStep[playerid];
}

/**
 * <summary>Returns the player's active inline chain slot.</summary>
 */
stock InlineGetChain(playerid)
{
	if (playerid < 0 || playerid >= MAX_PLAYERS)
	{
		return -1;
	}
	return g_PlayerChain[playerid];
}

/**
 * <summary>Sets an arbitrary integer tag/context value for the chain.</summary>
 */
stock InlineSetTag(slot, tag)
{
	if (slot < 0 || slot >= MAX_ENGINE_DIALOGS || !g_Chains[slot][E_CHAIN_USED])
	{
		return 0;
	}
	g_Chains[slot][E_CHAIN_TAG] = tag;
	return 1;
}

/**
 * <summary>Returns the chain tag/context value.</summary>
 */
stock InlineGetTag(slot)
{
	if (slot < 0 || slot >= MAX_ENGINE_DIALOGS || !g_Chains[slot][E_CHAIN_USED])
	{
		return 0;
	}
	return g_Chains[slot][E_CHAIN_TAG];
}

/**
 * <summary>Closes the active inline chain for the player.</summary>
 */
stock InlineClose(playerid)
{
	if (playerid < 0 || playerid >= MAX_PLAYERS)
	{
		return 0;
	}
	Inline_ResetPlayerState(playerid);
	return HideEngineDialog(playerid);
}

// ---------------------------------------------------------------------------
// Internal
// ---------------------------------------------------------------------------

static stock Inline_ShowStep(playerid, chainSlot, step)
{
	new dialogSlot = g_Chains[chainSlot][E_CHAIN_DIALOG_SLOT];
	if (dialogSlot < 0 || dialogSlot >= MAX_ENGINE_DIALOGS)
	{
		printf("[inline-dialogs] Inline_ShowStep failed: invalid dialog slot.");
		return 0;
	}

	DialogSetStyle(dialogSlot, g_ChainSteps[chainSlot][step][E_STEP_STYLE]);
	DialogSetTitle(dialogSlot, g_Chains[chainSlot][E_CHAIN_CAPTION]);
	DialogSetBody(dialogSlot, g_ChainSteps[chainSlot][step][E_STEP_BODY]);
	DialogSetButtons(dialogSlot,
		g_ChainSteps[chainSlot][step][E_STEP_BUTTON1],
		g_ChainSteps[chainSlot][step][E_STEP_BUTTON2]);
	DialogSetHandler(dialogSlot, "Inline_InternalHandler");

	return ShowEngineDialog(playerid, dialogSlot);
}

forward Inline_InternalHandler(playerid, dialogid, response, listitem, inputtext[]);
public Inline_InternalHandler(playerid, dialogid, response, listitem, inputtext[])
{
	#pragma unused dialogid, listitem

	new slot = g_PlayerChain[playerid];
	new step = g_PlayerStep[playerid];

	if (slot < 0 || slot >= MAX_ENGINE_DIALOGS || !g_Chains[slot][E_CHAIN_USED])
	{
		return 1;
	}
	if (step < 0 || step >= g_Chains[slot][E_CHAIN_STEP_COUNT])
	{
		Inline_ResetPlayerState(playerid);
		return 1;
	}

	if (!response && g_ChainSteps[slot][step][E_STEP_HAS_PREV])
	{
		InlineBack(playerid);
		return 1;
	}

	if (!response && !g_ChainSteps[slot][step][E_STEP_HAS_PREV])
	{
		Inline_ResetPlayerState(playerid);
		return 1;
	}

	if (!Dialog_StrLenEmpty(g_ChainSteps[slot][step][E_STEP_HANDLER]))
	{
		CallLocalFunction(
			g_ChainSteps[slot][step][E_STEP_HANDLER],
			"iiiis",
			playerid,
			dialogid,
			response,
			listitem,
			inputtext
		);
	}

	if (g_PlayerStep[playerid] == step && response)
	{
		new nextStep = step + 1;
		if (nextStep < g_Chains[slot][E_CHAIN_STEP_COUNT])
		{
			InlineNav(playerid, nextStep);
		}
		else
		{
			Inline_ResetPlayerState(playerid);
		}
	}

	return 1;
}

// ---------------------------------------------------------------------------
// Initialisation (called by dialog-engine hooks)
// ---------------------------------------------------------------------------

forward Inline_OnGameModeInit();
public Inline_OnGameModeInit()
{
	for (new i = 0; i < MAX_PLAYERS; i++)
	{
		Inline_ResetPlayerState(i);
	}
	return 1;
}

forward Inline_OnPlayerDisconnect(playerid, reason);
public Inline_OnPlayerDisconnect(playerid, reason)
{
	#pragma unused reason
	if (playerid >= 0 && playerid < MAX_PLAYERS)
	{
		Inline_ResetPlayerState(playerid);
	}
	return 1;
}
