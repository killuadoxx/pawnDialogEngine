#include "../../include/dialog-macros.inc"

DIALOG(LoginDialog)
{
    g_Dlg_LoginDialog = DialogCreate("login");
    DialogSetStyle(g_Dlg_LoginDialog, DIALOG_STYLE_INPUT);
    DialogSetTitle(g_Dlg_LoginDialog, "Login");
    DialogSetBody(g_Dlg_LoginDialog, "Enter your password:");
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
