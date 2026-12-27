#pragma once
// Tabel Lua `GameOver` di state Lua utama, diisi lua/hook/GameOver.lua. Semua nilai opsional.
#include "Defines.h"
#include "CCLuaEngine.h"
extern "C"
{
#include "lua.h"
#include "lauxlib.h"
}
#include <string>

class GameOverConfig
{
public:
	GameOverConfig()
	{
		L = LuaEngine::defaultEngine()->getLuaStack()->getLuaState();
		base = lua_gettop(L);
	}
	// Panggil sekali sebelum main.lua dijalankan
	static void install()
	{
		static const char *kApi = R"LUA(
GameOver = { flipX = {}, file = {}, half = {}, scale = {}, record = {} }
local G = GameOver
function G.setAll(config) for k, v in pairs(config) do G[k] = v end end
function G.isFlipX(name)
    for _, v in ipairs(G.flipX) do if v == name then return true end end
    return false
end
function G.setFlipX(name, on)
    for i = #G.flipX, 1, -1 do
        if G.flipX[i] == name then table.remove(G.flipX, i) end
    end
    if on ~= false then table.insert(G.flipX, name) end
end
function G.setPath(path) G.path = path end
function G.setFile(name, path) G.file[name] = path end
function G.setHalf(name, source) G.half[name] = source end
function G.setScale(name, value) G.scale[name] = value end
function G.setDefaultScale(value) G.defaultScale = value end
function G.setRecord(name, record) G.record[name] = record end
function G.resolveRecord(name) return G.record[name] or name end
function G.resolvePath(name)
    if G.file[name] then return G.file[name] end
    local path = G.path or 'Img/Half/{}_half.png'
    return (path:gsub('{}', G.half[name] or name))
end
)LUA";
		lua_State *state = LuaEngine::defaultEngine()->getLuaStack()->getLuaState();
		if (luaL_dostring(state, kApi))
		{
			CCLOG("[GameOver] %s", lua_tostring(state, -1));
			lua_pop(state, 1);
		}
	}
	GameOverConfig(const GameOverConfig &) = delete;

	float num(const char *section, const char *key, float def) const
	{
		if (!push(section, key))
			return def;
		float v = lua_isnumber(L, -1) ? (float)lua_tonumber(L, -1) : def;
		lua_settop(L, base);
		return v;
	}
	// "" jika tidak diisi
	std::string str(const char *section, const std::string &key) const
	{
		if (!push(section, key.c_str()))
			return "";
		std::string v = lua_isstring(L, -1) ? lua_tostring(L, -1) : "";
		lua_settop(L, base);
		return v;
	}
	// flipX[nama] = true/false; def dipakai kalau tidak ditulis
	bool flag(const char *section, const std::string &key, bool def) const
	{
		if (!push(section, key.c_str()))
			return def;
		bool v = lua_isboolean(L, -1) ? lua_toboolean(L, -1) != 0 : def;
		lua_settop(L, base);
		return v;
	}
	// nilai langsung di GameOver (path, defaultScale)
	std::string rootStr(const char *key) const
	{
		std::string v;
		if (root(key) && lua_isstring(L, -1))
			v = lua_tostring(L, -1);
		if (L)
			lua_settop(L, base);
		return v;
	}
	float rootNum(const char *key, float def) const
	{
		if (root(key) && lua_isnumber(L, -1))
			def = (float)lua_tonumber(L, -1);
		if (L)
			lua_settop(L, base);
		return def;
	}
	// cari name di array GameOver[key]; def dipakai kalau array tidak ada
	bool inList(const char *key, const std::string &name, bool def) const
	{
		if (root(key) && lua_istable(L, -1))
		{
			def = false;
			for (int i = 1; !def; i++)
			{
				lua_rawgeti(L, -1, i);
				const bool end = !lua_isstring(L, -1);
				if (!end)
					def = name == lua_tostring(L, -1);
				lua_pop(L, 1);
				if (end)
					break;
			}
		}
		if (L)
			lua_settop(L, base);
		return def;
	}
	Vec2 offset(const char *section) const { return Vec2(num(section, "x", 0), num(section, "y", 0)); }

private:
	lua_State *L = nullptr;
	int base = 0;

	bool root(const char *key) const
	{
		if (!L)
			return false;
		lua_settop(L, base);
		lua_getglobal(L, "GameOver");
		if (!lua_istable(L, -1))
			return false;
		lua_getfield(L, -1, key);
		return true;
	}

	bool push(const char *section, const char *key) const
	{
		if (!L)
			return false;
		lua_settop(L, base);
		lua_getglobal(L, "GameOver");
		if (lua_istable(L, -1))
		{
			lua_getfield(L, -1, section);
			if (lua_istable(L, -1))
			{
				lua_getfield(L, -1, key);
				return true;
			}
		}
		lua_settop(L, base);
		return false;
	}
};
