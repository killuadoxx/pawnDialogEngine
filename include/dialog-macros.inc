#if defined _DIALOG_MACROS_INCLUDED
	#endinput
#endif
#define _DIALOG_MACROS_INCLUDED

#pragma tabsize 4

/**
 * <library name="dialog-macros" summary="High-level declarative macros over dialog-engine.">
 *   <summary pawndoc="true">
 *     Simplified macros that let you declare single dialogs in separate files
 *     with auto-generated callback names. Use DIALOG(name) for the setup block
 *     and DIALOG_RESPONSE(name) for the handler. Call Dlg_Init_name() once
 *     from OnGameModeInit.
 *   </summary>
 * </library>
 */

#include "dialog-engine.inc"

// ---------------------------------------------------------------------------
// Dialog control constants
// ---------------------------------------------------------------------------

#define DIALOG_HANDLED  (1)

// ---------------------------------------------------------------------------
// Single dialog macros
// ---------------------------------------------------------------------------

/**
 * <summary>Starts a dialog module. Creates a global slot variable g_Dlg_Name
 * and a setup function Dlg_Init_Name().</summary>
 * <remarks>Inside the block configure the dialog using g_Dlg_Name and the
 * standard DialogSet* API. Call Dlg_Init_Name() once from OnGameModeInit.</remarks>
 */
#define DIALOG(%0) \
	new g_Dlg_%0 = -1; \
	stock Dlg_Init_%0()

/**
 * <summary>Declares the response callback for a dialog declared with DIALOG().</summary>
 */
#define DIALOG_RESPONSE(%0) \
	forward Dlg_%0_Response(playerid, dialogid, response, listitem, inputtext[]); \
	public Dlg_%0_Response(playerid, dialogid, response, listitem, inputtext[])

/**
 * <summary>Shows a lazily-initialised dialog to a player.</summary>
 * <remarks>Write the name without a space after the comma, e.g. SHOW_DLG(playerid,MenuDialog).</remarks>
 */
#define SHOW_DLG(%0,%1) \
	if (g_Dlg_%1 == -1) Dlg_Init_%1(); \
	ShowEngineDialog(%0, g_Dlg_%1)

/**
 * <summary>Hides the active dialog from a player.</summary>
 */
#define HIDE_DLG(%0) HideEngineDialog(%0)
