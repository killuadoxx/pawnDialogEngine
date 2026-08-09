#define BASIC_DIALOGS_COUNT (1000)

#include "../include/dialog-engine.inc"
#include "../include/inline-dialogs.inc"
#include "../include/paged-dialogs.inc"
#include "../include/dialog-macros.inc"

new g_PlayerName[MAX_PLAYERS][MAX_PLAYER_NAME];
new g_PlayerAge[MAX_PLAYERS];

// ---------------------------------------------------------------------------
// Modular dialog declarations (setup functions)
// ---------------------------------------------------------------------------

DIALOG(MenuDialog)
{
    g_Dlg_MenuDialog = DialogCreate("menu");
    DialogSetStyle(g_Dlg_MenuDialog, DIALOG_STYLE_LIST);
    DialogSetTitle(g_Dlg_MenuDialog, "Dialog Engine Test");
    DialogSetBody(g_Dlg_MenuDialog, "1. Пройти опрос\n2. О сервере\n3. Закрыть");
    DialogSetButtons(g_Dlg_MenuDialog, "Выбрать", "Закрыть");
    DialogSetHandler(g_Dlg_MenuDialog, "Dlg_MenuDialog_Response");
    DialogSetTag(g_Dlg_MenuDialog, 42);
}

DIALOG(AgeDialog)
{
    g_Dlg_AgeDialog = DialogCreate("age");
    DialogSetStyle(g_Dlg_AgeDialog, DIALOG_STYLE_INPUT);
    DialogSetTitle(g_Dlg_AgeDialog, "Ваш возраст");
    DialogSetBody(g_Dlg_AgeDialog, "Введите ваш возраст цифрами:");
    DialogSetButtons(g_Dlg_AgeDialog, "Далее", "Назад");
    DialogSetHandler(g_Dlg_AgeDialog, "Dlg_AgeDialog_Response");
}

DIALOG(ConfirmDialog)
{
    g_Dlg_ConfirmDialog = DialogCreate("confirm");
    DialogSetStyle(g_Dlg_ConfirmDialog, DIALOG_STYLE_MSGBOX);
    DialogSetTitle(g_Dlg_ConfirmDialog, "Подтверждение");
    DialogSetButtons(g_Dlg_ConfirmDialog, "Да", "Нет");
    DialogSetHandler(g_Dlg_ConfirmDialog, "Dlg_ConfirmDialog_Response");
}

// ---------------------------------------------------------------------------
// Modular dialog response handlers
// ---------------------------------------------------------------------------

DIALOG_RESPONSE(MenuDialog)
{
    if (!response)
    {
        SendClientMessage(playerid, 0xAAAAAAFF, "Меню закрыто.");
        return 1;
    }

    new msg[128];
    format(msg, sizeof(msg), "Тег активного диалога: %d", DialogGetTag(g_Dlg_MenuDialog));
    SendClientMessage(playerid, 0xFFFFFFFF, msg);

    switch (listitem)
    {
        case 0:
        {
            DialogSetBody(g_Dlg_AgeDialog, "Привет, введите ваш возраст цифрами:");
            ShowEngineDialog(playerid, g_Dlg_AgeDialog);
        }
        case 1:
        {
            DialogSetBody(g_Dlg_ConfirmDialog, "Это тестовый сервер для dialog-engine.\nПродолжить?");
            ShowEngineDialog(playerid, g_Dlg_ConfirmDialog);
        }
        case 2:
        {
            SendClientMessage(playerid, 0xAAAAAAFF, "Меню закрыто.");
        }
    }
    return 1;
}

DIALOG_RESPONSE(AgeDialog)
{
    if (!response)
    {
        SHOW_DLG(playerid,MenuDialog);
        return 1;
    }

    new age = strval(inputtext);
    if (age < 1 || age > 120)
    {
        SendClientMessage(playerid, 0xFF0000FF, "Некорректный возраст. Попробуйте снова.");
        ShowEngineDialog(playerid, g_Dlg_AgeDialog);
        return 1;
    }

    g_PlayerAge[playerid] = age;

    new msg[128];
    format(msg, sizeof(msg), "Ваш возраст: %d. Спасибо!", age);
    SendClientMessage(playerid, 0x00FF00FF, msg);
    return 1;
}

DIALOG_RESPONSE(ConfirmDialog)
{
    if (response)
    {
        SendClientMessage(playerid, 0x00FF00FF, "Отлично, продолжаем!");
        SHOW_DLG(playerid,MenuDialog);
    }
    else
    {
        SendClientMessage(playerid, 0xFF0000FF, "Вы отказались.");
    }
    return 1;
}

// ---------------------------------------------------------------------------
// Legacy engine-style dialogs (still supported)
// ---------------------------------------------------------------------------

new g_Inline_Register;
new g_Paged_Help;

main()
{
    print("dialog-engine test gamemode loaded");
}

public OnGameModeInit()
{
    SetGameModeText("Dialog Engine Test");
    AddPlayerClass(0, 1958.0, 1343.0, 15.0, 269.0, WEAPON_FIST, 0, WEAPON_FIST, 0, WEAPON_FIST, 0);

    Dlg_Init_MenuDialog();
    Dlg_Init_AgeDialog();
    Dlg_Init_ConfirmDialog();

    g_Inline_Register = InlineCreate("register");
    InlineCaption(g_Inline_Register, "Регистрация");
    InlineSetTag(g_Inline_Register, 100);
    InlineAddStep(g_Inline_Register, DIALOG_STYLE_INPUT, "Введите ваше имя:", "Далее", "Отмена");
    InlineAddStep(g_Inline_Register, DIALOG_STYLE_INPUT, "Введите ваш возраст:", "Далее", "Назад");
    InlineAddResult(g_Inline_Register, DIALOG_STYLE_MSGBOX, "Регистрация завершена!", "OK", "", "OnRegisterFinish");

    g_Paged_Help = PagedListCreate("help", "Справка по командам", 5);
    PagedListAddItem(g_Paged_Help, "/test — показать тестовое меню");
    PagedListAddItem(g_Paged_Help, "/menu — то же меню");
    PagedListAddItem(g_Paged_Help, "/register — многошаговая регистрация");
    PagedListAddItem(g_Paged_Help, "/list — пагинированный список команд");
    PagedListAddItem(g_Paged_Help, "/hide — скрыть активный диалог");
    PagedListAddItem(g_Paged_Help, "/tag — показать тег диалога");
    PagedListAddItem(g_Paged_Help, "/help — список команд");
    PagedListSetHandler(g_Paged_Help, "OnPagedHelpSelect");

    return 1;
}

public OnPlayerConnect(playerid)
{
    GetPlayerName(playerid, g_PlayerName[playerid], MAX_PLAYER_NAME);
    SendClientMessage(playerid, 0x00FF00FF, "Добро пожаловать! Введите /test для проверки диалогового движка.");
    return 1;
}

public OnPlayerDisconnect(playerid, reason)
{
    #pragma unused reason
    return 1;
}

public OnPlayerSpawn(playerid)
{
    SetPlayerPos(playerid, 1958.0, 1343.0, 15.0);
    SetPlayerCameraPos(playerid, 1958.0, 1343.0, 20.0);
    SetPlayerCameraLookAt(playerid, 1958.0, 1343.0, 15.0);
    return 1;
}

public OnPlayerCommandText(playerid, cmdtext[])
{
    if (!strcmp(cmdtext, "/test", true))
    {
        SHOW_DLG(playerid,MenuDialog);
        return 1;
    }

    if (!strcmp(cmdtext, "/menu", true))
    {
        SHOW_DLG(playerid,MenuDialog);
        return 1;
    }

    if (!strcmp(cmdtext, "/register", true))
    {
        InlineShow(playerid, g_Inline_Register);
        return 1;
    }

    if (!strcmp(cmdtext, "/list", true))
    {
        PagedListShow(playerid, g_Paged_Help);
        return 1;
    }

    if (!strcmp(cmdtext, "/hide", true))
    {
        HIDE_DLG(playerid);
        return 1;
    }

    if (!strcmp(cmdtext, "/tag", true))
    {
        new msg[128];
        format(msg, sizeof(msg), "Тег меню: %d, тег регистрации: %d",
            DialogGetTag(g_Dlg_MenuDialog), InlineGetTag(g_Inline_Register));
        SendClientMessage(playerid, 0xFFFFFFFF, msg);
        return 1;
    }

    if (!strcmp(cmdtext, "/help", true))
    {
        PagedListShow(playerid, g_Paged_Help);
        return 1;
    }

    return 0;
}

forward OnRegisterFinish(playerid, dialogid, response, listitem, inputtext[]);
public OnRegisterFinish(playerid, dialogid, response, listitem, inputtext[])
{
    #pragma unused dialogid, listitem, inputtext
    if (response)
    {
        SendClientMessage(playerid, 0x00FF00FF, "Спасибо за регистрацию!");
    }
    return 1;
}

forward OnPagedHelpSelect(playerid, dialogid, response, listitem, itemIndex, itemText[]);
public OnPagedHelpSelect(playerid, dialogid, response, listitem, itemIndex, itemText[])
{
    #pragma unused dialogid, listitem, itemIndex

    if (!response)
    {
        return 1;
    }

    new msg[144];
    format(msg, sizeof(msg), "Вы выбрали: %s", itemText);
    SendClientMessage(playerid, 0x00FF00FF, msg);
    return 1;
}

public OnDialogResponse(playerid, dialogid, response, listitem, inputtext[])
{
    return 1;
}
