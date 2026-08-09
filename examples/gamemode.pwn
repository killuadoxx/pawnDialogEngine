#define BASIC_DIALOGS_COUNT (1000)

#include "../include/dialog-engine.inc"
#include "../include/inline-dialogs.inc"
#include "../include/paged-dialogs.inc"
#include "examples/dialogs/login.pwn"

main()
{
    print("dialog-engine example gamemode loaded");
}

public OnGameModeInit()
{
    SetGameModeText("Dialog Engine Example");
    AddPlayerClass(0, 1958.0, 1343.0, 15.0, 269.0, WEAPON_FIST, 0, WEAPON_FIST, 0, WEAPON_FIST, 0);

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

public OnDialogResponse(playerid, dialogid, response, listitem, inputtext[])
{
    return 1;
}

public OnPlayerDisconnect(playerid, reason)
{
    #pragma unused reason
    return 1;
}
