#pragma once
#include "MyUtils/KTools.h"

extern "C"
{
#include "lauxlib.h"
#include "lua.h"
}

/**
 * WinLoseRecord
 *
 * Jumlah menang / kalah per karakter (1 per pertandingan), terpisah dari "bonds".
 * Disimpan di tabel sendiri pada sql.db yang sama.
 */
class WinLoseRecord
{
public:
	static void add(const char *name, bool isWin)
	{
		sqlite3 *db = open();
		if (!db)
			return;
		run(db, "insert or ignore into WinLose values(?1, 0, 0)", name);
		run(db, isWin ? "update WinLose set win = win + 1 where name = ?1"
					  : "update WinLose set lose = lose + 1 where name = ?1",
			name);
		sqlite3_close(db);
	}

	// Fungsi global Lua: win, lose = winLose(nama)
	static void registerLua(lua_State *L) { lua_register(L, "winLose", luaGet); }

private:
	static sqlite3 *open()
	{
		sqlite3 *db = KTools::prepareTableInDB();
		if (db)
			sqlite3_exec(db, "create table if not exists WinLose (name text primary key, win integer, lose integer)",
						 nullptr, nullptr, nullptr);
		return db;
	}

	static void run(sqlite3 *db, const char *sql, const char *name)
	{
		sqlite3_stmt *stmt = nullptr;
		if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK)
		{
			sqlite3_bind_text(stmt, 1, name, -1, SQLITE_TRANSIENT);
			sqlite3_step(stmt);
		}
		sqlite3_finalize(stmt);
	}

	static int luaGet(lua_State *L)
	{
		const char *name = luaL_checkstring(L, 1);
		int win = 0, lose = 0;
		if (sqlite3 *db = open())
		{
			sqlite3_stmt *stmt = nullptr;
			if (sqlite3_prepare_v2(db, "select win, lose from WinLose where name = ?1", -1, &stmt, nullptr) == SQLITE_OK)
			{
				sqlite3_bind_text(stmt, 1, name, -1, SQLITE_TRANSIENT);
				if (sqlite3_step(stmt) == SQLITE_ROW)
				{
					win = sqlite3_column_int(stmt, 0);
					lose = sqlite3_column_int(stmt, 1);
				}
			}
			sqlite3_finalize(stmt);
			sqlite3_close(db);
		}
		lua_pushinteger(L, win);
		lua_pushinteger(L, lose);
		return 2;
	}
};
