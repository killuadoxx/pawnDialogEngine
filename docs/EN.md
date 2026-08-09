# Dialog Engine — documentation

Include-only dialog engine for SA-MP and open.mp.

## Architecture

The project consists of a core and extensions:

- `dialog-engine.inc` — core. Dialog creation, dynamic IDs, handlers, legacy dialog compatibility, timeouts, tags, bulk operations.
- `inline-dialogs.inc` — extension for multi-step dialog chains. A single chain now uses exactly one engine dialog slot.
- `paged-dialogs.inc` — extension for paginated list dialogs.
- `dialog-macros.inc` — high-level `DIALOG()` / `DIALOG_RESPONSE()` macros for modular single dialogs in separate files.
- `dialog-sscanf.inc` — optional macros for input validation via sscanf2.
- `dialog-persist.inc` — optional SQLite persistence for dialog state.

## Installation

1. Copy files from the `include/` folder into your project's include folder.
2. Include the modules you need.

```pawn
#define BASIC_DIALOGS_COUNT (1000)
#include <dialog-engine>
```

For inline dialogs:

```pawn
#include <inline-dialogs>
```

For paginated lists:

```pawn
#include <paged-dialogs>
```

For declarative macros:

```pawn
#include <dialog-macros>
```

## Compatibility with legacy dialogs

The `BASIC_DIALOGS_COUNT` constant defines the last ID used by legacy dialogs. The engine uses IDs from `BASIC_DIALOGS_COUNT + 1` to `BASIC_DIALOGS_COUNT + MAX_ENGINE_DIALOGS`.

If `BASIC_DIALOGS_COUNT` is not defined but `ShowPlayerDialog` or `OnDialogResponse` is used, the compiler will show a warning.

## Modular dialogs via dialog-macros

You can put each dialog in its own file. Configuration goes inside `DIALOG(Name)`, the handler inside `DIALOG_RESPONSE(Name)`. Callback names are generated automatically.

```pawn
// dialogs/login.pwn
#include <dialog-macros>

DIALOG(LoginDialog)
{
    g_Dlg_LoginDialog = DialogCreate("login");
    DialogSetStyle(g_Dlg_LoginDialog, DIALOG_STYLE_INPUT);
    DialogSetTitle(g_Dlg_LoginDialog, "Login");
    DialogSetBody(g_Dlg_LoginDialog, "Enter password:");
    DialogSetButtons(g_Dlg_LoginDialog, "Login", "Exit");
    DialogSetHandler(g_Dlg_LoginDialog, "Dlg_LoginDialog_Response");
}

DIALOG_RESPONSE(LoginDialog)
{
    if (!response)
    {
        Kick(playerid);
        return 1;
    }

    if (strcmp(inputtext, "12345") == 0)
    {
        SendClientMessage(playerid, 0x00FF00FF, "Login successful!");
    }
    else
    {
        SendClientMessage(playerid, 0xFF0000FF, "Wrong password.");
        SHOW_DLG(playerid,LoginDialog);
    }
    return 1;
}
```

```pawn
// gamemode.pwn
#include "dialogs/login.pwn"

public OnGameModeInit()
{
    Dlg_Init_LoginDialog();
    return 1;
}

public OnPlayerCommandText(playerid, cmdtext[])
{
    if (!strcmp(cmdtext, "/login", true))
    {
        SHOW_DLG(playerid,LoginDialog);
        return 1;
    }
    return 0;
}
```

Important: in `SHOW_DLG(playerid,LoginDialog)` the dialog name must be written without a space after the comma — a limitation of the Pawn preprocessor.

### dialog-macros API

```pawn
DIALOG(Name) { ... }
DIALOG_RESPONSE(Name) { ... }
SHOW_DLG(playerid,Name)
HIDE_DLG(playerid)
```

## Basic dialog (low-level)

```pawn
new g_Dialog_Login;

public OnGameModeInit()
{
    g_Dialog_Login = DialogCreate("login");
    DialogSetTitle(g_Dialog_Login, "Login");
    DialogSetBody(g_Dialog_Login, "Enter password:");
    DialogSetButtons(g_Dialog_Login, "Login", "Exit");
    DialogSetStyle(g_Dialog_Login, DIALOG_STYLE_INPUT);
    DialogSetHandler(g_Dialog_Login, "OnLoginResponse");
    DialogSetTimeout(g_Dialog_Login, 30000);
    DialogSetTag(g_Dialog_Login, 1);
    return 1;
}

forward OnLoginResponse(playerid, dialogid, response, listitem, inputtext[]);
public OnLoginResponse(playerid, dialogid, response, listitem, inputtext[])
{
    if (!response)
    {
        Kick(playerid);
        return 1;
    }

    if (strcmp(inputtext, "12345") == 0)
    {
        SendClientMessage(playerid, 0x00FF00FF, "Login successful!");
    }
    else
    {
        SendClientMessage(playerid, 0xFF0000FF, "Wrong password.");
        ShowEngineDialog(playerid, g_Dialog_Login);
    }
    return 1;
}
```

## Inline dialogs

Multi-step chains with automatic next/previous navigation. A chain now uses one engine dialog slot regardless of the number of steps.

```pawn
new g_Inline_Register;

public OnGameModeInit()
{
    g_Inline_Register = InlineCreate("register");
    InlineCaption(g_Inline_Register, "Registration");
    InlineSetTag(g_Inline_Register, 100);
    InlineAddStep(g_Inline_Register, DIALOG_STYLE_INPUT, "Enter your name:", "Next", "Cancel");
    InlineAddStep(g_Inline_Register, DIALOG_STYLE_INPUT, "Enter your age:", "Next", "Back");
    InlineAddResult(g_Inline_Register, DIALOG_STYLE_MSGBOX, "Done!", "OK", "", "OnRegisterFinish");
    return 1;
}

public OnPlayerCommandText(playerid, cmdtext[])
{
    if (!strcmp(cmdtext, "/register", true))
    {
        InlineShow(playerid, g_Inline_Register);
        return 1;
    }
    return 0;
}

forward OnRegisterFinish(playerid, dialogid, response, listitem, inputtext[]);
public OnRegisterFinish(playerid, dialogid, response, listitem, inputtext[])
{
    SendClientMessage(playerid, 0x00FF00FF, "Registration complete!");
    return 1;
}
```

### Navigation control

- Without a handler: the "Next" button automatically advances to the next step.
- With a handler: after the handler runs, if the step hasn't changed, auto-advance happens.
- From the handler you can call `InlineNav(playerid, step)`, `InlineNext(playerid)`, or `InlineBack(playerid)` for manual control.
- `InlineClose(playerid)` closes the active chain.

## Paginated lists

```pawn
new g_Paged_Help;

public OnGameModeInit()
{
    g_Paged_Help = PagedListCreate("help", "Help", 5);
    PagedListAddItem(g_Paged_Help, "/help — help");
    PagedListAddItem(g_Paged_Help, "/menu — menu");
    // ... more items
    PagedListSetHandler(g_Paged_Help, "OnHelpSelect");
    return 1;
}

forward OnHelpSelect(playerid, dialogid, response, listitem, itemIndex, itemText[]);
public OnHelpSelect(playerid, dialogid, response, listitem, itemIndex, itemText[])
{
    if (!response)
    {
        return 1;
    }

    new msg[128];
    format(msg, sizeof(msg), "You selected: %s", itemText);
    SendClientMessage(playerid, 0x00FF00FF, msg);
    return 1;
}
```

## Core API

### Creation and configuration

```pawn
DialogCreate(const name[])
DialogSetStyle(slot, style)
DialogSetTitle(slot, const title[])
DialogSetBody(slot, const body[])
DialogSetButtons(slot, const button1[], const button2[] = "")
DialogSetHandler(slot, const handler[])
DialogSetTimeout(slot, milliseconds)
DialogSetTag(slot, tag)
DialogDestroy(slot)
```

### Display and state

```pawn
ShowEngineDialog(playerid, slot)
DialogShowForPlayer(playerid, slot)    // alias for ShowEngineDialog
DialogHideForPlayer(playerid)          // alias for HideEngineDialog
HideEngineDialog(playerid)
DialogShowForAll(slot)
DialogHideForAll()
IsPlayerInEngineDialog(playerid)
GetPlayerActiveDialogSlot(playerid)
DialogGetTag(slot)
```

## Inline dialog API

```pawn
InlineCreate(const name[])
InlineDestroy(slot)
InlineCaption(slot, const caption[])
InlineSetTag(slot, tag)
InlineAddStep(slot, style, const body[], const button1[], const button2[] = "", const handler[] = "")
InlineAddResult(slot, style, const body[], const button1[], const button2[] = "", const handler[] = "")
InlineShow(playerid, slot)
InlineNav(playerid, step)
InlineNext(playerid)
InlineBack(playerid)
InlineGetStep(playerid)
InlineGetChain(playerid)
InlineGetTag(slot)
InlineClose(playerid)
```

## Paginated list API

```pawn
PagedListCreate(const name[], const caption[], itemsPerPage = MAX_PAGED_ITEMS_PER_PAGE)
PagedListDestroy(slot)
PagedListSetHandler(slot, const handler[])
PagedListAddItem(slot, const item[])
PagedListShow(playerid, slot)
PagedListClose(playerid)
```

## Input validation via sscanf2

```pawn
#include <sscanf2>
#include <dialog-sscanf>

forward OnAgeResponse(playerid, dialogid, response, listitem, inputtext[]);
public OnAgeResponse(playerid, dialogid, response, listitem, inputtext[])
{
    new age;
    if (DIALOG_SSCANF_1(inputtext, "i", age) != 1)
    {
        DialogShowSscanfError(playerid, g_Dialog_Age, "Enter a number.");
        return 1;
    }
    // ...
    return 1;
}
```

## Persistence

```pawn
#include <dialog-persist>

public OnPlayerDisconnect(playerid, reason)
{
    DialogPersistSetInt(playerid, "age", g_PlayerAge[playerid]);
    return 1;
}

public OnPlayerConnect(playerid)
{
    g_PlayerAge[playerid] = DialogPersistGetInt(playerid, "age", 0);
    return 1;
}
```

## Constants

```pawn
#define BASIC_DIALOGS_COUNT             (1000)
#define MAX_ENGINE_DIALOGS              (256)
#define MAX_DIALOG_NAME                 (32)
#define MAX_DIALOG_TITLE                (64)
#define MAX_DIALOG_BODY                 (2048)
#define MAX_DIALOG_BUTTON               (32)
#define DIALOG_ENGINE_DEFAULT_TIMEOUT   (0)

#define MAX_INLINE_STEPS                (16)
#define MAX_INLINE_HANDLER              (32)
#define MAX_INLINE_CAPTION              (64)

#define MAX_PAGED_DIALOGS               (64)
#define MAX_PAGED_ITEMS                 (256)
#define MAX_PAGED_ITEM_LEN              (64)
#define MAX_PAGED_ITEMS_PER_PAGE        (10)
#define MAX_PAGED_CAPTION               (64)

#define DIALOG_PERSIST_DB_PATH          ("dialog_state.db")
```

## Debug mode

```pawn
#define DIALOG_ENGINE_DEBUG
#include <dialog-engine>
```

Enables console logging: shows, responses, timeouts.

## Compilation

```bash
qawno/pawncc.exe tests/dialog-engine-test.pwn -otests/dialog-engine-test.amx -i"qawno/include" -i"include"
```
