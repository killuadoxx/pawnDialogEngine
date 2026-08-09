#if defined _PAGED_DIALOGS_INCLUDED
	#endinput
#endif
#define _PAGED_DIALOGS_INCLUDED

#pragma tabsize 4

/**
 * <library name="paged-dialogs" summary="Paginated list dialogs for dialog-engine.">
 *   <summary pawndoc="true">
 *     Automatically splits long item lists into multiple DIALOG_STYLE_LIST pages.
 *   </summary>
 * </library>
 */

#include "dialog-engine.inc"

#if !defined MAX_PAGED_DIALOGS
	#define MAX_PAGED_DIALOGS (64)
#endif

#if !defined MAX_PAGED_ITEMS
	#define MAX_PAGED_ITEMS (256)
#endif

#if !defined MAX_PAGED_ITEM_LEN
	#define MAX_PAGED_ITEM_LEN (64)
#endif

#if !defined MAX_PAGED_ITEMS_PER_PAGE
	#define MAX_PAGED_ITEMS_PER_PAGE (10)
#endif

#if !defined MAX_PAGED_CAPTION
	#define MAX_PAGED_CAPTION (64)
#endif

#define PAGED_NAV_BACK (0)
#define PAGED_NAV_NEXT (1)

enum E_PAGED_DIALOG
{
	E_PAGED_USED,
	E_PAGED_DIALOG_SLOT,
	E_PAGED_CAPTION[MAX_PAGED_CAPTION],
	E_PAGED_ITEMS_PER_PAGE,
	E_PAGED_ITEM_COUNT,
	E_PAGED_HANDLER[MAX_DIALOG_NAME]
};

static
	g_Paged[MAX_PAGED_DIALOGS][E_PAGED_DIALOG],
	g_PagedItems[MAX_PAGED_DIALOGS][MAX_PAGED_ITEMS][MAX_PAGED_ITEM_LEN],
	g_PlayerPage[MAX_PLAYERS],
	g_PlayerPaged[MAX_PLAYERS];

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static stock Paged_FindFreeSlot()
{
	for (new i = 0; i < MAX_PAGED_DIALOGS; i++)
	{
		if (!g_Paged[i][E_PAGED_USED])
		{
			return i;
		}
	}
	return -1;
}

static stock Paged_ResetPlayerState(playerid)
{
	g_PlayerPaged[playerid] = -1;
	g_PlayerPage[playerid] = 0;
}

static stock Paged_BuildPage(slot, page, output[], maxLen)
{
	new itemsPerPage = g_Paged[slot][E_PAGED_ITEMS_PER_PAGE];
	new start = page * itemsPerPage;
	new end = start + itemsPerPage;
	if (end > g_Paged[slot][E_PAGED_ITEM_COUNT])
	{
		end = g_Paged[slot][E_PAGED_ITEM_COUNT];
	}

	output[0] = EOS;
	new len = 0;
	for (new i = start; i < end; i++)
	{
		new itemLen = strlen(g_PagedItems[slot][i]);
		if (len + itemLen + 2 >= maxLen)
		{
			break;
		}

		if (len > 0)
		{
			output[len++] = '\n';
		}

		strmid(output[len], g_PagedItems[slot][i], 0, itemLen, maxLen - len);
		len += itemLen;
		output[len] = EOS;
	}

	new bool:hasPrev = (page > 0);
	new bool:hasNext = (page + 1 < ((g_Paged[slot][E_PAGED_ITEM_COUNT] + itemsPerPage - 1) / itemsPerPage));

	if (hasNext)
	{
		if (len > 0) output[len++] = '\n';
		strmid(output[len], "{00FF00}>>> Далее", 0, 32, maxLen - len);
		len += strlen("{00FF00}>>> Далее");
		output[len] = EOS;
	}

	if (hasPrev)
	{
		if (len > 0) output[len++] = '\n';
		strmid(output[len], "{FF0000}<<< Назад", 0, 32, maxLen - len);
		len += strlen("{FF0000}<<< Назад");
		output[len] = EOS;
	}
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

/**
 * <summary>Creates a new paginated list dialog.</summary>
 */
stock PagedListCreate(const name[], const caption[], itemsPerPage = MAX_PAGED_ITEMS_PER_PAGE)
{
	new slot = Paged_FindFreeSlot();
	if (slot == -1)
	{
		printf("[paged-dialogs] PagedListCreate failed: no free slots.");
		return -1;
	}

	new dialogSlot = DialogCreate(name);
	if (dialogSlot == -1)
	{
		printf("[paged-dialogs] PagedListCreate failed: could not create engine dialog.");
		return -1;
	}

	g_Paged[slot][E_PAGED_USED] = 1;
	g_Paged[slot][E_PAGED_DIALOG_SLOT] = dialogSlot;
	g_Paged[slot][E_PAGED_ITEMS_PER_PAGE] = itemsPerPage;
	g_Paged[slot][E_PAGED_ITEM_COUNT] = 0;
	g_Paged[slot][E_PAGED_HANDLER][0] = EOS;

	strmid(g_Paged[slot][E_PAGED_CAPTION], caption, 0, MAX_PAGED_CAPTION, MAX_PAGED_CAPTION);

	return slot;
}

/**
 * <summary>Destroys a paginated list dialog.</summary>
 */
stock PagedListDestroy(slot)
{
	if (slot < 0 || slot >= MAX_PAGED_DIALOGS || !g_Paged[slot][E_PAGED_USED])
	{
		return 0;
	}

	DialogDestroy(g_Paged[slot][E_PAGED_DIALOG_SLOT]);
	g_Paged[slot][E_PAGED_USED] = 0;
	return 1;
}

/**
 * <summary>Sets the handler called when an item is selected.</summary>
 */
stock PagedListSetHandler(slot, const handler[])
{
	if (slot < 0 || slot >= MAX_PAGED_DIALOGS || !g_Paged[slot][E_PAGED_USED])
	{
		return 0;
	}
	strmid(g_Paged[slot][E_PAGED_HANDLER], handler, 0, MAX_DIALOG_NAME, MAX_DIALOG_NAME);
	return 1;
}

/**
 * <summary>Adds an item to the paginated list.</summary>
 */
stock PagedListAddItem(slot, const item[])
{
	if (slot < 0 || slot >= MAX_PAGED_DIALOGS || !g_Paged[slot][E_PAGED_USED])
	{
		return 0;
	}

	new index = g_Paged[slot][E_PAGED_ITEM_COUNT];
	if (index >= MAX_PAGED_ITEMS)
	{
		printf("[paged-dialogs] PagedListAddItem failed: max items reached.");
		return 0;
	}

	strmid(g_PagedItems[slot][index], item, 0, MAX_PAGED_ITEM_LEN, MAX_PAGED_ITEM_LEN);
	g_Paged[slot][E_PAGED_ITEM_COUNT]++;
	return 1;
}

/**
 * <summary>Shows the paginated list to a player.</summary>
 */
stock PagedListShow(playerid, slot)
{
	if (playerid < 0 || playerid >= MAX_PLAYERS)
	{
		return 0;
	}
	if (slot < 0 || slot >= MAX_PAGED_DIALOGS || !g_Paged[slot][E_PAGED_USED])
	{
		return 0;
	}

	g_PlayerPaged[playerid] = slot;
	g_PlayerPage[playerid] = 0;
	return Paged_ShowPage(playerid, slot, 0);
}

/**
 * <summary>Closes the paginated list for a player.</summary>
 */
stock PagedListClose(playerid)
{
	if (playerid < 0 || playerid >= MAX_PLAYERS)
	{
		return 0;
	}
	Paged_ResetPlayerState(playerid);
	return HideEngineDialog(playerid);
}

// ---------------------------------------------------------------------------
// Internal
// ---------------------------------------------------------------------------

static stock Paged_ShowPage(playerid, slot, page)
{
	new dialogSlot = g_Paged[slot][E_PAGED_DIALOG_SLOT];
	new itemsPerPage = g_Paged[slot][E_PAGED_ITEMS_PER_PAGE];
	new totalPages = (g_Paged[slot][E_PAGED_ITEM_COUNT] + itemsPerPage - 1) / itemsPerPage;

	if (page < 0)
	{
		page = 0;
	}
	if (page >= totalPages && totalPages > 0)
	{
		page = totalPages - 1;
	}

	g_PlayerPage[playerid] = page;

	new body[4096];
	Paged_BuildPage(slot, page, body, sizeof(body));

	DialogSetStyle(dialogSlot, DIALOG_STYLE_LIST);
	DialogSetTitle(dialogSlot, g_Paged[slot][E_PAGED_CAPTION]);
	DialogSetBody(dialogSlot, body);
	DialogSetHandler(dialogSlot, "Paged_InternalHandler");
	DialogSetButtons(dialogSlot, "Выбрать", "Закрыть");

	return ShowEngineDialog(playerid, dialogSlot);
}

forward Paged_InternalHandler(playerid, dialogid, response, listitem, inputtext[]);
public Paged_InternalHandler(playerid, dialogid, response, listitem, inputtext[])
{
	#pragma unused dialogid, inputtext

	new slot = g_PlayerPaged[playerid];
	new page = g_PlayerPage[playerid];

	if (slot < 0 || slot >= MAX_PAGED_DIALOGS || !g_Paged[slot][E_PAGED_USED])
	{
		return 1;
	}

	if (!response)
	{
		Paged_ResetPlayerState(playerid);
		return 1;
	}

	new itemsPerPage = g_Paged[slot][E_PAGED_ITEMS_PER_PAGE];
	new totalPages = (g_Paged[slot][E_PAGED_ITEM_COUNT] + itemsPerPage - 1) / itemsPerPage;
	new visibleItems = g_Paged[slot][E_PAGED_ITEM_COUNT] - page * itemsPerPage;
	if (visibleItems > itemsPerPage)
	{
		visibleItems = itemsPerPage;
	}

	// Navigation items are appended after the real items.
	if (listitem >= visibleItems)
	{
		new navIndex = listitem - visibleItems;
		new bool:hasNext = (page + 1 < totalPages);

		// navIndex 0 is "Next" if present, otherwise "Back".
		if (navIndex == 0 && hasNext)
		{
			Paged_ShowPage(playerid, slot, page + 1);
		}
		else
		{
			Paged_ShowPage(playerid, slot, page - 1);
		}
		return 1;
	}

	new itemIndex = page * itemsPerPage + listitem;

	if (itemIndex < 0 || itemIndex >= g_Paged[slot][E_PAGED_ITEM_COUNT])
	{
		return 1;
	}

	if (!Dialog_StrLenEmpty(g_Paged[slot][E_PAGED_HANDLER]))
	{
		CallLocalFunction(
			g_Paged[slot][E_PAGED_HANDLER],
			"iiiiis",
			playerid,
			dialogid,
			response,
			listitem,
			itemIndex,
			g_PagedItems[slot][itemIndex]
		);
	}

	return 1;
}

// ---------------------------------------------------------------------------
// Initialisation (called by dialog-engine hooks)
// ---------------------------------------------------------------------------

forward Paged_OnGameModeInit();
public Paged_OnGameModeInit()
{
	for (new i = 0; i < MAX_PLAYERS; i++)
	{
		Paged_ResetPlayerState(i);
	}
	return 1;
}

forward Paged_OnPlayerDisconnect(playerid, reason);
public Paged_OnPlayerDisconnect(playerid, reason)
{
	#pragma unused reason
	if (playerid >= 0 && playerid < MAX_PLAYERS)
	{
		Paged_ResetPlayerState(playerid);
	}
	return 1;
}
