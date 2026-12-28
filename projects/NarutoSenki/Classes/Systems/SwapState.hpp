#pragma once
#include "Systems/AiCompat.hpp"

extern "C"
{
#include "lauxlib.h"
#include "lua.h"
}

#include <string>
#include <unordered_map>
#include <vector>

/**
 * SwapState
 *
 * Hasil tombol SWAP di layar pilih karakter (pasangan dari section #Swap di AiCompat.lua).
 * Hanya disimpan di memori: tetap berlaku selama game terbuka, hilang saat game ditutup.
 *
 * Nama "asal" adalah nama di daftar karakter (mis. Tobi), "sekarang" adalah hasil swap (mis. Obito).
 */
class SwapState
{
public:
	// Nama yang sedang dipakai untuk `base`; belum di-swap = `base` sendiri.
	static const std::string &current(const std::string &base)
	{
		auto it = selected().find(base);
		return it == selected().end() ? base : it->second;
	}

	// Nama berikutnya kalau SWAP ditekan; kosong = tidak bisa di-swap.
	static std::string next(const std::string &base)
	{
		auto it = AiCompat::swapChains().find(base);
		if (it == AiCompat::swapChains().end())
			return std::string();

		std::vector<std::string> chain(1, base);
		chain.insert(chain.end(), it->second.begin(), it->second.end());

		const std::string &now = current(base);
		for (size_t i = 0; i + 1 < chain.size(); i++)
		{
			if (chain[i] != now)
				continue;
			// tanpa data XML, battle akan gagal memuat karakter ini
			if (!AiCompat::heroXmlExists(chain[i + 1]))
			{
				CCLOG("[Swap] %s tidak punya Unit/Ninja/%s/%s.xml", chain[i + 1].c_str(), chain[i + 1].c_str(), chain[i + 1].c_str());
				return std::string();
			}
			return chain[i + 1];
		}
		return std::string();
	}

	static void apply(const std::string &base)
	{
		const std::string name = next(base);
		if (name.empty())
			return;
		if (name == base)
			selected().erase(base);
		else
			selected()[base] = name;
	}

	// true jika `name` disebut di #Swap (dipakai untuk catatan menang/kalah sendiri).
	static bool contains(const std::string &name)
	{
		for (const auto &kv : AiCompat::swapChains())
		{
			if (kv.first == name)
				return true;
			for (const auto &n : kv.second)
				if (n == name)
					return true;
		}
		return false;
	}

	// Fungsi global Lua: swapCurrent(nama), swapNext(nama), swapApply(nama)
	static void registerLua(lua_State *L)
	{
		lua_register(L, "swapCurrent", luaCurrent);
		lua_register(L, "swapNext", luaNext);
		lua_register(L, "swapApply", luaApply);
		lua_register(L, "assetFrame", luaAssetFrame); // dipakai SkillLayer.lua
		lua_register(L, "gameString", luaGameString);
	}

private:
	static std::unordered_map<std::string, std::string> &selected()
	{
		static std::unordered_map<std::string, std::string> map;
		return map;
	}

	static int luaCurrent(lua_State *L)
	{
		const std::string base = luaL_checkstring(L, 1);
		lua_pushstring(L, current(base).c_str());
		return 1;
	}

	static int luaNext(lua_State *L)
	{
		const std::string name = next(luaL_checkstring(L, 1));
		if (name.empty())
			lua_pushnil(L);
		else
			lua_pushstring(L, name.c_str());
		return 1;
	}

	// assetFrame("Fukasaku_skill1") -> "A_skill1.png" (alias #Assets); "" jika ditandai Null
	static int luaAssetFrame(lua_State *L)
	{
		const std::string key = luaL_checkstring(L, 1);
		const std::string frame = AiCompat::isNullAsset(key) ? std::string() : AiCompat::assetFrame(key);
		lua_pushstring(L, frame.c_str());
		return 1;
	}

	// gameString("Asuma_1") -> teks dari Config/strings.xml; "" jika tidak ada
	static int luaGameString(lua_State *L)
	{
		const char *key = luaL_checkstring(L, 1);
		auto strings = CCDictionary::createWithContentsOfFile("Config/strings.xml");
		lua_pushstring(L, strings ? strings->valueForKey(key)->getCString() : "");
		return 1;
	}

	static int luaApply(lua_State *L)
	{
		apply(luaL_checkstring(L, 1));
		return 0;
	}
};
