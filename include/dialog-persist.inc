#if defined _DIALOG_PERSIST_INCLUDED
	#endinput
#endif
#define _DIALOG_PERSIST_INCLUDED

#pragma tabsize 4

/**
 * <library name="dialog-persist" summary="Optional persistent dialog state for dialog-engine.">
 *   <summary pawndoc="true">
 *     Saves and restores player dialog progress across reconnects using SQLite.
 *     Requires the SQLite plugin (a_db / db_* natives) to be available.
 *   </summary>
 * </library>
 */

#include <dialog-engine>

#if !defined DIALOG_PERSIST_DB_PATH
	#define DIALOG_PERSIST_DB_PATH ("dialog_state.db")
#endif

#if !defined MAX_PERSIST_KEY
	#define MAX_PERSIST_KEY (32)
#endif

#if !defined MAX_PERSIST_VALUE
	#define MAX_PERSIST_VALUE (128)
#endif

static
	DB:g_DialogDB = DB:0,
	bool:g_DialogDB_Opened = false;

// ---------------------------------------------------------------------------
// Internal
// ---------------------------------------------------------------------------

static stock DialogPersist_EnsureDB()
{
	if (g_DialogDB_Opened)
	{
		return 1;
	}

	g_DialogDB = db_open(DIALOG_PERSIST_DB_PATH);
	if (!g_DialogDB)
	{
		printf("[dialog-persist] Failed to open database: %s", DIALOG_PERSIST_DB_PATH);
		return 0;
	}

	g_DialogDB_Opened = true;
	db_query(g_DialogDB, "CREATE TABLE IF NOT EXISTS dialog_state ("
		"player_name TEXT NOT NULL, "
		"dialog_key TEXT NOT NULL, "
		"dialog_value TEXT NOT NULL, "
		"updated_at INTEGER NOT NULL, "
		"PRIMARY KEY (player_name, dialog_key)"
		")");
	return 1;
}

static stock DialogPersist_Escape(const src[], dest[], maxLen)
{
	new j = 0;
	for (new i = 0; src[i] != EOS && j < maxLen - 1; i++)
	{
		if (src[i] == '\'')
		{
			if (j + 2 >= maxLen)
			{
				break;
			}
			dest[j++] = '\'';
		}
		dest[j++] = src[i];
	}
	dest[j] = EOS;
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

/**
 * <summary>Saves a string value associated with a player and key.</summary>
 */
stock DialogPersistSetString(playerid, const key[], const value[])
{
	if (!DialogPersist_EnsureDB())
	{
		return 0;
	}
	if (playerid < 0 || playerid >= MAX_PLAYERS)
	{
		return 0;
	}

	new name[MAX_PLAYER_NAME];
	GetPlayerName(playerid, name, sizeof(name));

	new escapedKey[MAX_PERSIST_KEY * 2 + 1];
	new escapedValue[MAX_PERSIST_VALUE * 2 + 1];
	DialogPersist_Escape(key, escapedKey, sizeof(escapedKey));
	DialogPersist_Escape(value, escapedValue, sizeof(escapedValue));

	new query[512];
	format(query, sizeof(query),
		"INSERT OR REPLACE INTO dialog_state (player_name, dialog_key, dialog_value, updated_at) "
		"VALUES ('%s', '%s', '%s', %d)",
		name, escapedKey, escapedValue, gettime());

	db_query(g_DialogDB, query);
	return 1;
}

/**
 * <summary>Saves an integer value associated with a player and key.</summary>
 */
stock DialogPersistSetInt(playerid, const key[], value)
{
	new str[16];
	format(str, sizeof(str), "%d", value);
	return DialogPersistSetString(playerid, key, str);
}

/**
 * <summary>Loads a string value associated with a player and key.</summary>
 * <returns>1 if found, 0 otherwise.</returns>
 */
stock DialogPersistGetString(playerid, const key[], dest[], maxLen)
{
	dest[0] = EOS;
	if (!DialogPersist_EnsureDB())
	{
		return 0;
	}
	if (playerid < 0 || playerid >= MAX_PLAYERS)
	{
		return 0;
	}

	new name[MAX_PLAYER_NAME];
	GetPlayerName(playerid, name, sizeof(name));

	new escapedKey[MAX_PERSIST_KEY * 2 + 1];
	DialogPersist_Escape(key, escapedKey, sizeof(escapedKey));

	new query[256];
	format(query, sizeof(query),
		"SELECT dialog_value FROM dialog_state WHERE player_name = '%s' AND dialog_key = '%s'",
		name, escapedKey);

	new DBResult:result = db_query(g_DialogDB, query);
	if (!result)
	{
		return 0;
	}

	new found = db_num_rows(result);
	if (found > 0)
	{
		db_get_field_assoc(result, "dialog_value", dest, maxLen);
	}

	db_free_result(result);
	return found > 0 ? 1 : 0;
}

/**
 * <summary>Loads an integer value associated with a player and key.</summary>
 * <returns>The integer value, or defaultValue if not found.</returns>
 */
stock DialogPersistGetInt(playerid, const key[], defaultValue = 0)
{
	new str[16];
	if (DialogPersistGetString(playerid, key, str, sizeof(str)))
	{
		return strval(str);
	}
	return defaultValue;
}

/**
 * <summary>Deletes all saved state for a player.</summary>
 */
stock DialogPersistClearPlayer(playerid)
{
	if (!DialogPersist_EnsureDB())
	{
		return 0;
	}
	if (playerid < 0 || playerid >= MAX_PLAYERS)
	{
		return 0;
	}

	new name[MAX_PLAYER_NAME];
	GetPlayerName(playerid, name, sizeof(name));

	new query[128];
	format(query, sizeof(query),
		"DELETE FROM dialog_state WHERE player_name = '%s'", name);

	db_query(g_DialogDB, query);
	return 1;
}
