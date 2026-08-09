#if defined _DIALOG_SSCANF_INCLUDED
	#endinput
#endif
#define _DIALOG_SSCANF_INCLUDED

#pragma tabsize 4

/**
 * <library name="dialog-sscanf" summary="Optional sscanf2 helpers for dialog-engine.">
 *   <summary pawndoc="true">
 *     Convenience macros and error-reporting helpers when validating dialog
 *     input with sscanf2. Requires sscanf2 to be included separately.
 *   </summary>
 * </library>
 */

#include <dialog-engine>

#if !defined sscanf
	#error dialog-sscanf: sscanf2 must be included before dialog-sscanf.inc. Use #include <sscanf2> first.
#endif

#if !defined MAX_SSCANF_ERROR_LEN
	#define MAX_SSCANF_ERROR_LEN (144)
#endif

/**
 * <summary>Reshows a dialog with an error message appended to the body.</summary>
 */
stock DialogShowSscanfError(playerid, slot, const msg[])
{
	if (playerid < 0 || playerid >= MAX_PLAYERS)
	{
		return 0;
	}
	if (slot < 0 || slot >= MAX_ENGINE_DIALOGS || !g_Dialogs[slot][E_DIALOG_USED])
	{
		return 0;
	}

	new body[MAX_DIALOG_BODY + MAX_SSCANF_ERROR_LEN + 32];
	format(body, sizeof(body), "%s\n\n{FF0000}Ошибка: {FFFFFF}%s", g_Dialogs[slot][E_DIALOG_BODY], msg);
	DialogSetBody(slot, body);
	return ShowEngineDialog(playerid, slot);
}

// ---------------------------------------------------------------------------
// Convenience macros. They forward directly to sscanf so the compiler sees
// the real format string and argument types.
// ---------------------------------------------------------------------------

#define DIALOG_SSCANF_1(%0,%1,%2)      sscanf((%0), (%1), (%2))
#define DIALOG_SSCANF_2(%0,%1,%2,%3)   sscanf((%0), (%1), (%2), (%3))
#define DIALOG_SSCANF_3(%0,%1,%2,%3,%4) sscanf((%0), (%1), (%2), (%3), (%4))
#define DIALOG_SSCANF_4(%0,%1,%2,%3,%4,%5) sscanf((%0), (%1), (%2), (%3), (%4), (%5))
