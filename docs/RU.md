# Dialog Engine — документация

Include-only диалоговый движок для SA-MP и open.mp.

## Архитектура

Проект состоит из ядра и расширений:

- `dialog-engine.inc` — ядро. Создание диалогов, динамические ID, обработчики, совместимость с legacy-диалогами, таймауты, теги, массовые операции.
- `inline-dialogs.inc` — расширение для многошаговых диалоговых цепочек. Теперь одна цепочка занимает ровно один слот engine-диалога.
- `paged-dialogs.inc` — расширение для постраничных списков.
- `dialog-macros.inc` — high-level макросы `DIALOG()` / `DIALOG_RESPONSE()` для модульных диалогов в отдельных файлах.
- `dialog-sscanf.inc` — опциональные макросы для валидации ввода через sscanf2.
- `dialog-persist.inc` — опциональное сохранение состояния диалогов в SQLite.

## Установка

1. Скопируй файлы из папки `include/` в папку include своего проекта.
2. Подключи:

```pawn
#define BASIC_DIALOGS_COUNT (1000)
#include <dialog-engine>
```

Если используешь inline-диалоги:

```pawn
#include <inline-dialogs>
```

Если используешь постраничные списки:

```pawn
#include <paged-dialogs>
```

Если используешь декларативные макросы:

```pawn
#include <dialog-macros>
```

## Совместимость с обычными диалогами

Константа `BASIC_DIALOGS_COUNT` задаёт последний ID, который занимают обычные диалоги. Движок использует ID от `BASIC_DIALOGS_COUNT + 1` до `BASIC_DIALOGS_COUNT + MAX_ENGINE_DIALOGS`.

Если `BASIC_DIALOGS_COUNT` не задан, но в коде есть `ShowPlayerDialog` или `OnDialogResponse`, компилятор выдаёт warning.

## Модульные диалоги через dialog-macros

Можно вынести каждый диалог в отдельный файл. Настройка делается в блоке `DIALOG(Name)`, обработчик — в `DIALOG_RESPONSE(Name)`. Имя callback'а генерируется автоматически.

```pawn
// dialogs/login.pwn
#include <dialog-macros>

DIALOG(LoginDialog)
{
    g_Dlg_LoginDialog = DialogCreate("login");
    DialogSetStyle(g_Dlg_LoginDialog, DIALOG_STYLE_INPUT);
    DialogSetTitle(g_Dlg_LoginDialog, "Авторизация");
    DialogSetBody(g_Dlg_LoginDialog, "Введите пароль:");
    DialogSetButtons(g_Dlg_LoginDialog, "Войти", "Выход");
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
        SendClientMessage(playerid, 0x00FF00FF, "Успешный вход!");
    }
    else
    {
        SendClientMessage(playerid, 0xFF0000FF, "Неверный пароль.");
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

Важно: в `SHOW_DLG(playerid,LoginDialog)` имя диалога пишется без пробела после запятой — ограничение Pawn-препроцессора.

### API dialog-macros

```pawn
DIALOG(Name) { ... }
DIALOG_RESPONSE(Name) { ... }
SHOW_DLG(playerid,Name)
HIDE_DLG(playerid)
```

## Базовый диалог (low-level)

```pawn
new g_Dialog_Login;

public OnGameModeInit()
{
    g_Dialog_Login = DialogCreate("login");
    DialogSetTitle(g_Dialog_Login, "Авторизация");
    DialogSetBody(g_Dialog_Login, "Введите пароль:");
    DialogSetButtons(g_Dialog_Login, "Войти", "Выход");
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
        SendClientMessage(playerid, 0x00FF00FF, "Успешный вход!");
    }
    else
    {
        SendClientMessage(playerid, 0xFF0000FF, "Неверный пароль.");
        ShowEngineDialog(playerid, g_Dialog_Login);
    }
    return 1;
}
```

## Inline-диалоги

Многошаговые цепочки с автоматическим переходом вперёд и кнопкой «Назад». Цепочка занимает один слот engine-диалога независимо от количества шагов.

```pawn
new g_Inline_Register;

public OnGameModeInit()
{
    g_Inline_Register = InlineCreate("register");
    InlineCaption(g_Inline_Register, "Регистрация");
    InlineSetTag(g_Inline_Register, 100);
    InlineAddStep(g_Inline_Register, DIALOG_STYLE_INPUT, "Введите имя:", "Далее", "Отмена");
    InlineAddStep(g_Inline_Register, DIALOG_STYLE_INPUT, "Введите возраст:", "Далее", "Назад");
    InlineAddResult(g_Inline_Register, DIALOG_STYLE_MSGBOX, "Готово!", "OK", "", "OnRegisterFinish");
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
    SendClientMessage(playerid, 0x00FF00FF, "Регистрация завершена!");
    return 1;
}
```

### Управление навигацией

- Без обработчика: кнопка «Далее» автоматически переводит на следующий шаг.
- С обработчиком: после вызова обработчика, если шаг не изменился, происходит автопереход.
- Из обработчика можно вызвать `InlineNav(playerid, step)`, `InlineNext(playerid)` или `InlineBack(playerid)` для ручного управления.
- `InlineClose(playerid)` закрывает активную цепочку.

## Постраничные списки

```pawn
new g_Paged_Help;

public OnGameModeInit()
{
    g_Paged_Help = PagedListCreate("help", "Справка", 5);
    PagedListAddItem(g_Paged_Help, "/help — справка");
    PagedListAddItem(g_Paged_Help, "/menu — меню");
    // ... ещё пункты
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
    format(msg, sizeof(msg), "Вы выбрали: %s", itemText);
    SendClientMessage(playerid, 0x00FF00FF, msg);
    return 1;
}
```

## API ядра

### Создание и настройка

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

### Показ и состояние

```pawn
ShowEngineDialog(playerid, slot)
DialogShowForPlayer(playerid, slot)    // алиас для ShowEngineDialog
DialogHideForPlayer(playerid)          // алиас для HideEngineDialog
HideEngineDialog(playerid)
DialogShowForAll(slot)
DialogHideForAll()
IsPlayerInEngineDialog(playerid)
GetPlayerActiveDialogSlot(playerid)
DialogGetTag(slot)
```

## API inline-диалогов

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

## API постраничных списков

```pawn
PagedListCreate(const name[], const caption[], itemsPerPage = MAX_PAGED_ITEMS_PER_PAGE)
PagedListDestroy(slot)
PagedListSetHandler(slot, const handler[])
PagedListAddItem(slot, const item[])
PagedListShow(playerid, slot)
PagedListClose(playerid)
```

## Валидация ввода через sscanf2

```pawn
#include <sscanf2>
#include <dialog-sscanf>

forward OnAgeResponse(playerid, dialogid, response, listitem, inputtext[]);
public OnAgeResponse(playerid, dialogid, response, listitem, inputtext[])
{
    new age;
    if (DIALOG_SSCANF_1(inputtext, "i", age) != 1)
    {
        DialogShowSscanfError(playerid, g_Dialog_Age, "Введите число.");
        return 1;
    }
    // ...
    return 1;
}
```

## Сохранение состояния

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

## Константы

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

## Отладка

```pawn
#define DIALOG_ENGINE_DEBUG
#include <dialog-engine>
```

Включает логирование в консоль: показы, ответы, таймауты.

## Компиляция

```bash
qawno/pawncc.exe tests/dialog-engine-test.pwn -otests/dialog-engine-test.amx -i"qawno/include" -i"include"
```
