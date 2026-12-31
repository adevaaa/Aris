#pragma once
/**
 * LuaAI  -  AI / aksi karakter yang ditulis dalam Lua.
 *
 * Dipakai bila ada file  lua/class/AI/Shinobi/<NamaKarakter>.lua  atau  lua/class/AI/Kuchiyose/<NamaUnit>.lua
 * (di NarutoAris.zip atau APK), mis. lua/class/AI/Shinobi/Tsunade.lua, lua/class/AI/Kuchiyose/Karasu.lua.
 * File itu mengembalikan tabel dengan fungsi opsional:
 *
 *   perform(self)                 menggantikan Hero::perform()  (dipanggil tiap tik AI)
 *   changeAction(self)            menggantikan changeAction()   (saat buff pengubah aksi dipasang)
 *   resumeAction(self, dt)        menggantikan resumeAction(dt) (saat buff habis)
 *   createClone(self, cloneTime)  menggantikan createClone(); kembalikan unit atau nil
 *
 * Fungsi yang tidak ada di file -> dipakai versi C++ bawaan (Tsunade.hpp dll).
 * Lua error -> dicatat sekali di log, lalu versi C++ bawaan dipakai.
 * Daftar API self/target: lua/class/AI/Shinobi/README.md.
 *
 * Hanya di-include dari CharacterBase.cpp.
 */
extern "C"
{
#include "lauxlib.h"
}

#include <cctype>
#include <algorithm>
#include <cstring>
#include <functional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace
{
using LuaAIGetter = std::function<void(lua_State *, CharacterBase *)>;
using LuaAISetter = std::function<void(lua_State *, CharacterBase *, int)>;

const char *const kLuaAIMeta = "NarutoSenki.LuaAI.Char";
const char *const kLuaAIStore = "NarutoSenki.LuaAI.Store";

std::unordered_map<std::string, LuaAIGetter> &luaAIGetters()
{
	static std::unordered_map<std::string, LuaAIGetter> m;
	return m;
}
std::unordered_map<std::string, LuaAISetter> &luaAISetters()
{
	static std::unordered_map<std::string, LuaAISetter> m;
	return m;
}
std::unordered_map<std::string, lua_CFunction> &luaAIMethods()
{
	static std::unordered_map<std::string, lua_CFunction> m;
	return m;
}
// nama karakter -> referensi modul di registry (LUA_NOREF = tidak ada file)
std::unordered_map<std::string, int> &luaAIModules()
{
	static std::unordered_map<std::string, int> m;
	return m;
}
bool &luaAIMetaReady()
{
	static bool v = false;
	return v;
}
bool &luaAIStoreUsed()
{
	static bool v = false;
	return v;
}

// Proxy karakter di Lua. ptr = nullptr bila unit sudah dibuang / hook selesai (memakainya -> error Lua, bukan crash).
// retained: proxy memegang retain() sehingga memori unit aman selama proxy hidup (self tidak di-retain).
struct LuaAIProxy
{
	CharacterBase *ptr;
	bool retained;
};

// semua proxy yang masih hidup, per unit (untuk dibatalkan saat unit dibuang)
std::unordered_map<CharacterBase *, std::vector<LuaAIProxy *>> &luaAIProxies()
{
	static std::unordered_map<CharacterBase *, std::vector<LuaAIProxy *>> m;
	return m;
}

LuaAIProxy *luaAIPushProxy(lua_State *L, CharacterBase *c, bool retain)
{
	if (!c)
	{
		lua_pushnil(L);
		return nullptr;
	}
	LuaAIProxy *p = (LuaAIProxy *)lua_newuserdata(L, sizeof(LuaAIProxy));
	p->ptr = c;
	p->retained = retain;
	if (retain)
		c->retain();
	luaAIProxies()[c].push_back(p);
	luaL_getmetatable(L, kLuaAIMeta);
	lua_setmetatable(L, -2);
	return p;
}

// lepaskan proxy dari unit (dipakai __gc dan akhir hook untuk self)
void luaAIDropProxy(LuaAIProxy *p)
{
	if (!p || !p->ptr)
		return;
	auto it = luaAIProxies().find(p->ptr);
	if (it != luaAIProxies().end())
	{
		auto &v = it->second;
		v.erase(std::remove(v.begin(), v.end(), p), v.end());
		if (v.empty())
			luaAIProxies().erase(it);
	}
	if (p->retained)
		p->ptr->release();
	p->ptr = nullptr;
}

// nullptr bila bukan proxy karakter ATAU unitnya sudah tidak valid
CharacterBase *luaAIToChar(lua_State *L, int idx)
{
	if (lua_type(L, idx) != LUA_TUSERDATA || !lua_getmetatable(L, idx))
		return nullptr;
	luaL_getmetatable(L, kLuaAIMeta);
	const bool same = lua_rawequal(L, -1, -2) != 0;
	lua_pop(L, 2);
	return same ? ((LuaAIProxy *)lua_touserdata(L, idx))->ptr : nullptr;
}

// jumlah error per unit (log dibatasi 5 kali per unit)
std::unordered_map<CharacterBase *, int> &luaAIErrors()
{
	static std::unordered_map<CharacterBase *, int> m;
	return m;
}

bool luaAIEq(const char *a, const char *b)
{
	for (; *a && *b; ++a, ++b)
		if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
			return false;
	return *a == *b;
}

bool luaAIParseAttack(const char *s, ABType &out)
{
	static const struct { const char *n; ABType t; } list[] = {
		{"NAttack", NAttack}, {"SKILL1", SKILL1}, {"SKILL2", SKILL2}, {"SKILL3", SKILL3},
		{"OUGIS1", OUGIS1}, {"OUGIS2", OUGIS2}};
	for (auto &e : list)
		if (luaAIEq(s, e.n))
		{
			out = e.t;
			return true;
		}
	return false;
}

GearType luaAIParseGear(const char *s)
{
	if (s && strlen(s) == 6 && luaAIEq(std::string(s, 4).c_str(), "Gear") && isdigit((unsigned char)s[4]) && isdigit((unsigned char)s[5]))
	{
		const int n = (s[4] - '0') * 10 + (s[5] - '0');
		if (n >= 0 && n <= 8)
			return (GearType)n;
	}
	return GearType::None;
}

ActionButton *luaAISkillButton(int n)
{
	HudLayer *hud = getGameLayer()->getHudLayer();
	if (!hud)
		return nullptr;
	switch (n)
	{
	case 1: return hud->skill1Button;
	case 2: return hud->skill2Button;
	case 3: return hud->skill3Button;
	case 4: return hud->skill4Button;
	case 5: return hud->skill5Button;
	}
	return nullptr;
}

const char *const kLuaAIStates[] = {"DEAD", "IDLE", "WALK", "NATTACK", "SATTACK", "OATTACK", "O2ATTACK",
									"HURT", "KNOCKDOWN", "FLOAT", "JUMP", "AIRHURT", "SPAWN"};

// tabel per-unit untuk properti bebas yang dibuat Lua (self.originNAttackType = ...)
void luaAIPushStore(lua_State *L, CharacterBase *c, bool create)
{
	luaAIStoreUsed() = true;
	lua_getfield(L, LUA_REGISTRYINDEX, kLuaAIStore);
	if (lua_isnil(L, -1))
	{
		lua_pop(L, 1);
		lua_newtable(L);
		lua_pushvalue(L, -1);
		lua_setfield(L, LUA_REGISTRYINDEX, kLuaAIStore);
	}
	lua_pushlightuserdata(L, c);
	lua_rawget(L, -2);
	if (lua_isnil(L, -1))
	{
		lua_pop(L, 1);
		if (!create)
		{
			lua_pop(L, 1);
			lua_pushnil(L);
			return;
		}
		lua_newtable(L);
		lua_pushlightuserdata(L, c);
		lua_pushvalue(L, -2);
		lua_rawset(L, -4);
	}
	lua_remove(L, -2); // buang tabel store, sisakan tabel unit
}
// ---- helper self:setAction ----
// Indeks action di XML: 0 idle, 1 walk, 2 hurt, 3 airhurt, 4 knockdown, 5 float, 6 dead, 7 nattack, 8..12 skill1..5,
// 13/14 skill06/07, 15 spc5, 16 spc4, 17 spc1, 18 spc2, 19 spc3, 20..27 skill13..skill20.
// skillNN (01..20) = indeks XML NN + 7.
CCArray *luaAIXmlArray(CharacterBase *c, int idx)
{
	switch (idx)
	{
	case 0: return c->idleArray;
	case 1: return c->walkArray;
	case 2: return c->hurtArray;
	case 3: return c->airHurtArray;
	case 4: return c->knockDownArray;
	case 5: return c->floatArray;
	case 6: return c->deadArray;
	case 7: return c->nattackArray;
	case 8: return c->skill1Array;
	case 9: return c->skill2Array;
	case 10: return c->skill3Array;
	case 11: return c->skill4Array;
	case 12: return c->skill5Array;
	case 15: return c->skillSPC5Array;
	case 16: return c->skillSPC4Array;
	case 17: return c->skillSPC1Array;
	case 18: return c->skillSPC2Array;
	case 19: return c->skillSPC3Array;
	}
	auto it = c->_xmlExtraArrays.find(idx);
	return it != c->_xmlExtraArrays.end() ? it->second : nullptr;
}

// nama array / slot -> indeks action XML; -1 bila nama tidak dikenal.
// Dikenal: idle walk hurt airhurt knockdown float dead nattack skill1..skill5 spc1..spc5 dan skill01..skill20.
int luaAIParseXmlIndex(const char *s)
{
	static const struct { const char *n; int idx; } names[] = {
		{"idle", 0}, {"walk", 1}, {"hurt", 2}, {"airhurt", 3}, {"knockdown", 4}, {"float", 5}, {"dead", 6},
		{"nattack", 7}, {"skill1", 8}, {"skill2", 9}, {"skill3", 10}, {"skill4", 11}, {"skill5", 12},
		{"spc1", 17}, {"spc2", 18}, {"spc3", 19}, {"spc4", 16}, {"spc5", 15}};
	for (auto &e : names)
		if (luaAIEq(s, e.n))
			return e.idx;
	if (strlen(s) == 7 && luaAIEq(std::string(s, 5).c_str(), "skill") && isdigit((unsigned char)s[5]) && isdigit((unsigned char)s[6]))
	{
		const int n = (s[5] - '0') * 10 + (s[6] - '0');
		if (n >= 1 && n <= 20)
			return n + 7;
	}
	return -1;
}
} // namespace

// ---- pemuatan modul ----

void LuaAI::reload()
{
	auto engine = LuaEngine::defaultEngine();
	if (!engine)
		return;
	lua_State *L = engine->getLuaStack()->getLuaState();
	for (auto &kv : luaAIModules())
		if (kv.second != LUA_NOREF)
			luaL_unref(L, LUA_REGISTRYINDEX, kv.second);
	luaAIModules().clear();
	lua_pushnil(L);
	lua_setfield(L, LUA_REGISTRYINDEX, kLuaAIStore);
}

void LuaAI::forget(CharacterBase *self)
{
	// batalkan semua proxy unit ini; retain milik proxy dilepas lewat autorelease (aman di tengah dealloc)
	auto pit = luaAIProxies().find(self);
	if (pit != luaAIProxies().end())
	{
		for (LuaAIProxy *p : pit->second)
		{
			if (p->retained)
				self->autorelease();
			p->ptr = nullptr;
		}
		luaAIProxies().erase(pit);
	}
	luaAIErrors().erase(self);

	if (!luaAIStoreUsed())
		return;
	auto engine = LuaEngine::defaultEngine();
	if (!engine)
		return;
	lua_State *L = engine->getLuaStack()->getLuaState();
	lua_getfield(L, LUA_REGISTRYINDEX, kLuaAIStore);
	if (lua_istable(L, -1))
	{
		lua_pushlightuserdata(L, self);
		lua_pushnil(L);
		lua_rawset(L, -3);
	}
	lua_pop(L, 1);
}

// setara bagian klon di Naruto::createClone_SageNaruto
static void luaAISetupSpcSkill1(CharacterBase *owner, CharacterBase *clone)
{
	clone->setSkill1Action(clone->createAnimation(clone->skillSPC1Array, 10, false, true));
	clone->setSAttackValue1(owner->getSAttackValue1());
	clone->setSAttackType1(owner->getSpcAttack1Type());
	clone->_sAttackCD1 = owner->_spcAttackCD1;
}

// Section #LuaAI di lua/class/AiCompat.lua:  NamaUnit = NamaScript
// Hanya menentukan file Lua yang dibuka; class C++ dan klon unit tidak berubah.
static std::string luaAIScriptFromText(const std::string &text, const std::string &name)
{
	auto trim = [](const std::string &s) -> std::string {
		const auto a = s.find_first_not_of(" \t\r");
		if (a == std::string::npos)
			return std::string();
		return s.substr(a, s.find_last_not_of(" \t\r") - a + 1);
	};
	bool inside = false;
	for (size_t pos = 0; pos < text.size();)
	{
		auto eol = text.find('\n', pos);
		if (eol == std::string::npos)
			eol = text.size();
		const std::string line = trim(text.substr(pos, eol - pos));
		pos = eol + 1;
		if (line.empty() || line.rfind("--", 0) == 0)
			continue;
		if (line[0] == '#')
		{
			inside = line.substr(0, line.find_first_of(" \t")) == "#LuaAI";
			continue;
		}
		const auto eq = line.find('=');
		if (inside && eq != std::string::npos && trim(line.substr(0, eq)) == name)
			return trim(line.substr(eq + 1, line.find("--", eq) - eq - 1));
	}
	return std::string();
}

static std::string luaAIBoundScript(const std::string &name)
{
	unsigned long size = 0;
	unsigned char *data = FileUtils::sharedFileUtils()->getFileData("lua/class/AiCompat.lua", "r", &size);
	if (!data)
		return std::string();
	const std::string text((const char *)data, size);
	delete[] data;
	return luaAIScriptFromText(text, name);
}

int LuaAI::moduleRef(lua_State *L, const std::string &name)
{
	auto &mods = luaAIModules();
	auto it = mods.find(name);
	if (it != mods.end())
		return it->second;

	int ref = LUA_NOREF;
	// Folder script, dicari berurutan (cermin folder C++ di Classes/Core): Shinobi/<Nama>.lua, Kuchiyose/<Nama>.lua
	// (Kuchiyose = summon / kugutsu / kuchiyose seperti Karasu, Kurama, Slug). Tambah folder baru di sini.
	static const char *const kFolders[] = {"Shinobi", "Shinobi/Bunshin", "Kuchiyose"};
	auto findScript = [](const std::string &n) -> std::string {
		for (const char *folder : kFolders)
		{
			const std::string f = std::string("lua/class/AI/") + folder + "/" + n + ".lua";
			if (FileUtils::sharedFileUtils()->isFileExist(f.c_str()))
				return f;
		}
		return std::string();
	};
	// Prioritas: file bernama unit sendiri, lalu script milik alias di AiCompat.lua ("Madara = Kakashi",
	// "WhiteZetsu = Karasu"); sama dengan cara Provider::create memilih kelas AI.
	// Daftar #LuaAI di AiCompat.lua menang atas nama file.
	std::string path;
	const std::string bound = luaAIBoundScript(name);
	if (!bound.empty())
		path = findScript(bound);
	if (path.empty())
		path = findScript(name);
	if (path.empty())
	{
		const std::string alias = AiCompat::summonKind(name) != SummonKind::None ? AiCompat::resolveSummonAI(name)
																				 : AiCompat::resolveChar(name);
		if (!alias.empty() && alias != name)
			path = findScript(alias);
	}
	if (path.empty())
		path = "lua/class/AI/Shinobi/" + name + ".lua"; // tidak ada; dipakai hanya untuk pesan/cek di bawah
	if (FileUtils::sharedFileUtils()->isFileExist(path.c_str()))
	{
		unsigned long size = 0;
		unsigned char *data = FileUtils::sharedFileUtils()->getFileData(path.c_str(), "r", &size);
		if (data)
		{
			const std::string chunk = "@" + path;
			if (luaL_loadbuffer(L, (const char *)data, size, chunk.c_str()) == 0 && lua_pcall(L, 0, 1, 0) == 0)
			{
				if (lua_istable(L, -1))
				{
					ref = luaL_ref(L, LUA_REGISTRYINDEX);
					CCLOG("[LuaAI] %s dimuat", path.c_str());
				}
				else
				{
					CCLOG("[LuaAI] %s harus mengembalikan tabel (return Nama)", path.c_str());
					lua_pop(L, 1);
				}
			}
			else
			{
				CCLOG("[LuaAI] %s gagal dimuat: %s", path.c_str(), lua_tostring(L, -1));
				lua_pop(L, 1);
			}
			delete[] data;
		}
	}
	mods[name] = ref;
	return ref;
}

// Script untuk satu unit. Klon mencari <Nama>Clone.lua dulu (alias #Characters: <Induk>Clone.lua).
// Tanpa file itu perilakunya seperti biasa: klon bertanda _noLuaAI memakai AI C++.
int LuaAI::unitRef(lua_State *L, CharacterBase *self)
{
	const std::string name = self->getName();
	if (self->isClone())
	{
		int ref = moduleRef(L, name + "Clone");
		if (ref == LUA_NOREF)
		{
			const std::string alias = AiCompat::resolveChar(name);
			if (!alias.empty() && alias != name)
				ref = moduleRef(L, alias + "Clone");
		}
		if (ref != LUA_NOREF)
			return ref;
	}
	return self->_noLuaAI ? LUA_NOREF : moduleRef(L, name);
}

// true bila fungsi ada dan berhasil dijalankan. retChar: hasil (proxy/nil) dibaca bila tidak null.
// self hanya valid selama satu pemanggilan; error dicatat (maks 5 kali per unit) lengkap dengan traceback.
bool LuaAI::callModule(CharacterBase *self, const char *fn, bool hasArg, double arg, CharacterBase **retChar,
					   bool *retBool)
{
	auto engine = LuaEngine::defaultEngine();
	if (!engine)
		return false;
	lua_State *L = engine->getLuaStack()->getLuaState();

	const int ref = unitRef(L, self);
	if (ref == LUA_NOREF)
		return false;

	const int top = lua_gettop(L);
	lua_getglobal(L, "debug");
	lua_getfield(L, -1, "traceback");
	lua_remove(L, -2);
	const int handler = lua_gettop(L);

	ensureMeta(L);
	LuaAIProxy *keeper = luaAIPushProxy(L, self, false); // tetap di stack sampai selesai (aman dari GC)

	lua_rawgeti(L, LUA_REGISTRYINDEX, ref);
	lua_getfield(L, -1, fn);
	if (!lua_isfunction(L, -1))
	{
		luaAIDropProxy(keeper);
		lua_settop(L, top);
		return false;
	}
	lua_remove(L, -2);
	lua_pushvalue(L, handler + 1);
	int nargs = 1;
	if (hasArg)
	{
		lua_pushnumber(L, arg);
		nargs = 2;
	}

	const int rc = lua_pcall(L, nargs, (retChar || retBool) ? 1 : 0, handler);
	bool ok = rc == 0;
	if (!ok)
	{
		int &count = luaAIErrors()[self];
		if (count < 5)
		{
			++count;
			CCLOG("[LuaAI] %s.%s (unit %s) error [%d/5]: %s", self->getName().c_str(), fn, self->getName().c_str(), count,
				  lua_tostring(L, -1));
		}
	}
	else if (retChar)
		*retChar = luaAIToChar(L, -1);
	else if (retBool)
		*retBool = lua_toboolean(L, -1) != 0;

	luaAIDropProxy(keeper);
	lua_settop(L, top);
	return ok;
}

// ---- titik masuk dari C++ ----

bool LuaAI::perform(Hero *hero)
{
	return callModule(hero, "perform", false, 0, nullptr);
}

bool LuaAI::changeAction(CharacterBase *self)
{
	return callModule(self, "changeAction", false, 0, nullptr);
}

bool LuaAI::resumeAction(CharacterBase *self, float dt)
{
	return callModule(self, "resumeAction", true, dt, nullptr);
}

bool LuaAI::setActionResume(CharacterBase *self)
{
	return callModule(self, "setActionResume", false, 0, nullptr);
}

bool LuaAI::call(CharacterBase *self, const char *fn)
{
	return callModule(self, fn, false, 0, nullptr);
}

bool LuaAI::query(CharacterBase *self, const char *fn, bool hasArg, double arg, bool &out)
{
	return callModule(self, fn, hasArg, arg, nullptr, &out);
}

bool LuaAI::has(CharacterBase *self, const char *fn)
{
	auto engine = LuaEngine::defaultEngine();
	if (!engine)
		return false;
	lua_State *L = engine->getLuaStack()->getLuaState();
	const int ref = unitRef(L, self);
	if (ref == LUA_NOREF)
		return false;
	const int top = lua_gettop(L);
	lua_rawgeti(L, LUA_REGISTRYINDEX, ref);
	lua_getfield(L, -1, fn);
	const bool ok = lua_isfunction(L, -1) != 0;
	lua_settop(L, top);
	return ok;
}

bool LuaAI::createClone(CharacterBase *self, int cloneTime, Hero *&out)
{
	CharacterBase *ret = nullptr;
	if (!callModule(self, "createClone", true, cloneTime, &ret))
		return false;
	out = static_cast<Hero *>(ret);
	return true;
}

// ---- binding: metatable proxy karakter ----

void LuaAI::ensureMeta(lua_State *L)
{
	if (luaAIMetaReady())
		return;
	luaAIMetaReady() = true;

	auto &M = luaAIMethods();
	auto &G = luaAIGetters();
	auto &S = luaAISetters();

	// ---------- method: self:nama(...) ----------
#define LUAAI_SELF(c)                                  \
	CharacterBase *c = luaAIToChar(L, 1);              \
	if (!c)                                            \
		return luaL_error(L, "unit sudah tidak valid (dibuang) atau bukan karakter");

	M["clearTarget"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		c->_mainTarget = nullptr;
		return 0;
	};
	M["target"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		luaAIPushProxy(L, c->_mainTarget.get(), true);
		return 1;
	};
	M["distance"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		if (!c->_mainTarget)
			return 0;
		Vec2 sp = c->getDistanceToTarget();
		lua_pushnumber(L, sp.x);
		lua_pushnumber(L, sp.y);
		return 2;
	};
	M["walk"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		Vec2 sp((float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3));
		c->walk(sp.getNormalized());
		return 0;
	};
	M["changeSide"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		Vec2 sp((float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3));
		c->changeSide(sp);
		return 0;
	};
	M["attack"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		ABType t;
		if (!luaAIParseAttack(luaL_checkstring(L, 2), t))
			return luaL_error(L, "attack: tipe tidak dikenal (NAttack, SKILL1-3, OUGIS1-2)");
		c->attack(t);
		return 0;
	};
	M["idle"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		c->idle();
		return 0;
	};
	M["stepBack2"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		lua_pushboolean(L, c->stepBack2());
		return 1;
	};
	M["useGear"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		c->useGear(luaAIParseGear(luaL_checkstring(L, 2)));
		return 0;
	};
	M["tryBuyGear"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		c->tryBuyGear(luaAIParseGear(luaL_optstring(L, 2, "")), luaAIParseGear(luaL_optstring(L, 3, "")),
					  luaAIParseGear(luaL_optstring(L, 4, "")));
		return 0;
	};
	M["findHeroHalf"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		lua_pushboolean(L, c->findHeroHalf());
		return 1;
	};
	M["findTowerHalf"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		lua_pushboolean(L, c->findTowerHalf());
		return 1;
	};
	M["notFindFlogHalf"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		lua_pushboolean(L, c->notFindFlogHalf());
		return 1;
	};
	M["needBackToTowerToRestoreHP"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		lua_pushboolean(L, c->needBackToTowerToRestoreHP(lua_isnoneornil(L, 2) ? true : lua_toboolean(L, 2) != 0));
		return 1;
	};
	M["needBackToDefendTower"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		lua_pushboolean(L, c->needBackToDefendTower(lua_isnoneornil(L, 2) ? true : lua_toboolean(L, 2) != 0));
		return 1;
	};
	M["checkHealingState"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		c->checkHealingState();
		return 0;
	};
	M["lockOugisButtons"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		c->lockOugisButtons();
		return 0;
	};
	M["unlockOugisButtons"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		c->unlockOugisButtons();
		return 0;
	};
	// self:startHealBuff(nilai, interval)  ==  _healBuffValue = nilai; schedule(healBuff, interval)
	M["startHealBuff"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		c->_healBuffValue = (uint32_t)luaL_checknumber(L, 2);
		c->schedule(schedule_selector(CharacterBase::healBuff), (float)luaL_optnumber(L, 3, 1));
		return 0;
	};
	// self:stopHealBuff(): hentikan heal buff (kebalikan startHealBuff), efek hBuff dilepas
	M["stopHealBuff"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		c->unschedule(schedule_selector(CharacterBase::healBuff));
		c->removeBuffEffect("hBuff");
		c->_healBuffValue = 0;
		c->_buffStartTime = 0;
		return 0;
	};
	// CharacterBase::changeAction() tanpa lewat versi Lua / override
	M["baseChangeAction"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		c->CharacterBase::changeAction();
		return 0;
	};
	// self:data() -> tabel Lua milik unit ini (sama dengan field bebas self.xxx); dibuang bersama unit
	M["data"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		luaAIPushStore(L, c, true);
		return 1;
	};
	// self:setAction(slot, array, fps, loop, kembaliIdle)
	//   slot : idle walk hurt airhurt knockdown float dead nattack skill1..skill5 (juga skill01..skill05)
	//   array: slot yang sama + spc1..spc5 atau nama action XML skill01..skill20 (huruf besar/kecil bebas)
	//   tanpa argumen ke-3 dst: kembalikan ke animasi bawaan slot itu
	M["setAction"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		const char *slot = luaL_checkstring(L, 2);
		const int slotIdx = luaAIParseXmlIndex(slot);
		if (slotIdx < 0 || slotIdx > 12) // slot hanya idle..skill5 (indeks XML 0..12)
			return luaL_error(L, "setAction: slot harus idle / walk / hurt / airhurt / knockdown / float / dead / nattack / skill1..skill5");

		int arrIdx = slotIdx;
		if (!lua_isnoneornil(L, 3))
		{
			arrIdx = luaAIParseXmlIndex(luaL_checkstring(L, 3));
			if (arrIdx < 0)
				return luaL_error(L, "setAction: array tidak dikenal (idle..dead, nattack, skill1..skill5, spc1..spc5, skill01..skill20)");
		}
		CCArray *arr = luaAIXmlArray(c, arrIdx);
		if (!arr)
			return 0; // unit ini tidak punya array itu

		const bool isIdle = slotIdx == 0, isWalk = slotIdx == 1;
		const bool isKnock = slotIdx == 4, isAtk = slotIdx == 7, isSkill = slotIdx >= 8 && slotIdx <= 12;
		const int fps = (int)luaL_optnumber(L, 4, isIdle ? 5 : 10);
		// bawaan sama dengan Hero::initAction
		const bool loop = lua_isnoneornil(L, 5) ? (isIdle || isWalk) : lua_toboolean(L, 5) != 0;
		const bool ret = lua_isnoneornil(L, 6) ? (isKnock || isAtk || isSkill) : lua_toboolean(L, 6) != 0;
		FiniteTimeAction *act = c->createAnimation(arr, (uint8_t)fps, loop, ret);
		switch (slotIdx)
		{
		case 0: c->setIdleAction(act); break;
		case 1: c->setWalkAction(act); break;
		case 2: c->setHurtAction(act); break;
		case 3: c->setAirHurtAction(act); break;
		case 4: c->setKnockDownAction(act); break;
		case 5: c->setFloatAction(act); break;
		case 6: c->setDeadAction(act); break;
		case 7: c->setNAttackAction(act); break;
		case 8: c->setSkill1Action(act); break;
		case 9: c->setSkill2Action(act); break;
		case 10: c->setSkill3Action(act); break;
		case 11: c->setSkill4Action(act); break;
		case 12: c->setSkill5Action(act); break;
		}
		return 0;
	};
	// CharacterBase::resumeAction(dt) tanpa lewat versi Lua / override
	M["baseResumeAction"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		c->CharacterBase::resumeAction((float)luaL_optnumber(L, 2, 0));
		return 0;
	};
	// self:createSummon('Slug')  ->  unit baru / nil
	M["createSummon"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		const char *name = luaL_checkstring(L, 2);
		if (luaAIEq(name, "Slug"))
		{
			Hero *h = static_cast<Hero *>(c)->createSummonHero<Slug>(SummonEnum::Slug);
			luaAIPushProxy(L, h, true);
			return 1;
		}
		if (luaAIEq(name, "DogWall") || luaAIEq(name, "Kurama"))
		{
			Hero *owner = static_cast<Hero *>(c);
			Hero *h = luaAIEq(name, "DogWall") ? static_cast<Hero *>(owner->createSummonHero<DogWall>(SummonEnum::DogWall))
											   : static_cast<Hero *>(owner->createCloneHero<Kurama>(SummonEnum::Kurama));
			luaAIPushProxy(L, h, true);
			return 1;
		}
		// nama bebas (mis. WhiteZetsu): dibuat lewat Provider dengan peran Summon (Kuchiyose)
		Hero *h = Provider::create(name, Role::Summon, c->getGroup());
		if (h && !h->_idleAction)
		{
			CCLOG("[LuaAI] createSummon: data unit %s tidak bisa dimuat (XML tidak ditemukan / animasi idle kosong)", name);
			h = nullptr;
		}
		luaAIPushProxy(L, h, true);
		return 1;
	};

	// ---------- tambahan untuk Kankuro.lua ----------
	M["tryUseGear6"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		c->tryUseGear6();
		return 0;
	};
	// self:hasMonster('Karasu') -> true bila ada kugutsu / unit bernama itu (atau alias-nya) di _monsterArray
	M["hasMonster"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		const char *name = luaL_checkstring(L, 2);
		bool found = false;
		for (auto mo : c->_monsterArray)
			if (mo && AiCompat::behaviorIs(mo->getName(), name))
			{
				found = true;
				break;
			}
		lua_pushboolean(L, found);
		return 1;
	};
	M["addMonster"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		CharacterBase *m = luaAIToChar(L, 2);
		if (m)
			c->_monsterArray.push_back(m);
		return 0;
	};
	// self:createKugutsu('Karasu'|'Sanshouuo'|'Saso') -> unit baru / nil
	M["createKugutsu"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		const char *name = luaL_checkstring(L, 2);
		Hero *owner = static_cast<Hero *>(c);
		Hero *h = nullptr;
		if (luaAIEq(name, "Karasu"))
			h = owner->createKugutsuHero<Karasu>(KugutsuEnum::Karasu);
		else if (luaAIEq(name, "Sanshouuo"))
			h = owner->createKugutsuHero<Sanshouuo>(KugutsuEnum::Sanshouuo);
		else if (luaAIEq(name, "Parents"))
			h = owner->createKugutsuHero<Parents>(KugutsuEnum::Parents);
		else if (luaAIEq(name, "Saso"))
			h = owner->createKugutsuHero<Saso>(KugutsuEnum::Saso);
		else
		{
			// nama bebas (mis. EdoTensei1): dibuat lewat Provider; AI-nya = lua/class/AI/Shinobi/<nama>.lua bila ada
			h = Provider::create(name, Role::Kugutsu, c->getGroup());
			if (h && !h->_idleAction)
			{
				CCLOG("[LuaAI] createKugutsu: data unit %s tidak bisa dimuat (XML tidak ditemukan / animasi idle kosong)", name);
				h = nullptr;
			}
		}
		luaAIPushProxy(L, h, true);
		return 1;
	};
	M["lockSkill4Button"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		c->lockSkill4Button();
		return 0;
	};
	M["unlockSkill4Button"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		c->unlockSkill4Button();
		return 0;
	};
	M["lockSkill5Button"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		c->lockSkill5Button();
		return 0;
	};
	M["unlockSkill5Button"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		c->unlockSkill5Button();
		return 0;
	};
	// self:lockSkillButton(1..5) / unlockSkillButton(1..5): hanya berpengaruh untuk pemain
	M["lockSkillButton"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		if (c->isPlayer())
			if (ActionButton *b = luaAISkillButton(luaL_checkint(L, 2)))
				b->setLock();
		return 0;
	};
	M["unlockSkillButton"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		if (c->isPlayer())
			if (ActionButton *b = luaAISkillButton(luaL_checkint(L, 2)))
				b->unLock();
		return 0;
	};
	// self:setSkill1Double(true): tombol skill1 mode "double" (klik tanpa cooldown, seperti Minato); false = skill biasa
	M["setSkill1Double"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		const bool on = lua_toboolean(L, 2) != 0;
		c->_sAttack1isDouble = on;
		if (c->isPlayer())
			if (ActionButton *b = luaAISkillButton(1))
			{
				b->setDoubleSkill(on);
				b->_clickNum = 0;
			}
		return 0;
	};
	M["setCanSkill1"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		c->_isCanSkill1 = lua_toboolean(L, 2) != 0;
		return 0;
	};
	// self:setSkillButtonFrame(1, 'Kankuro_skill1_1.png'): ganti gambar tombol (hanya pemain)
	M["setSkillButtonFrame"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		const int n = luaL_checkint(L, 2);
		const char *frameName = luaL_checkstring(L, 3);
		if (c->isPlayer())
			if (ActionButton *b = luaAISkillButton(n))
			{
				// lewat HudLayer::setButtonFrame: PNG lepas harus keluar dari batch UI.png,
				// kalau tidak tombol menampilkan potongan UI.png
				std::string name(frameName);
				auto cache = SpriteFrameCache::sharedSpriteFrameCache();
				SpriteFrame *frame = nullptr;
				if (name.size() > 4 && name.compare(name.size() - 4, 4, ".png") == 0)
					frame = cache->spriteFrameByName(AiCompat::assetFrame(name.substr(0, name.size() - 4)).c_str());
				if (!frame)
					frame = cache->spriteFrameByName(name.c_str());
				if (frame)
					getGameLayer()->getHudLayer()->setButtonFrame(b, frame);
				else
					CCLOG("[LuaAI] setSkillButtonFrame: frame '%s' tidak ditemukan", frameName);
			}
		return 0;
	};

	// ---------- pencarian target & utilitas ----------
	M["isValid"] = [](lua_State *L) -> int {
		lua_pushboolean(L, luaAIToChar(L, 1) != nullptr);
		return 1;
	};
	M["hasTarget"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		lua_pushboolean(L, c->_mainTarget.get() != nullptr);
		return 1;
	};
	M["setTarget"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		CharacterBase *t = luaAIToChar(L, 2);
		c->_mainTarget = t;
		return 0;
	};
#define LUAAI_FIND(name, expr)                                                    \
	M[name] = [](lua_State *L) -> int {                                           \
		LUAAI_SELF(c);                                                            \
		const int range = (int)luaL_checknumber(L, 2);                            \
		const bool master = !lua_isnoneornil(L, 3) && lua_toboolean(L, 3) != 0;   \
		lua_pushboolean(L, expr);                                                 \
		return 1;                                                                 \
	};
	LUAAI_FIND("findHero", c->findHero(range, master))
	LUAAI_FIND("findFlog", c->findFlog(range, master))
	LUAAI_FIND("findTower", c->findTower(range, master))
	LUAAI_FIND("notFindHero", c->notFindHero(range, master))
	LUAAI_FIND("notFindFlog", c->notFindFlog(range, master))
	LUAAI_FIND("notFindTower", c->notFindTower(range, master))
#undef LUAAI_FIND
#define LUAAI_FIND_HALF(name, call)                  \
	M[name] = [](lua_State *L) -> int {              \
		LUAAI_SELF(c);                               \
		lua_pushboolean(L, c->call());               \
		return 1;                                    \
	};
	LUAAI_FIND_HALF("findFlogHalf", findFlogHalf)
	LUAAI_FIND_HALF("notFindHeroHalf", notFindHeroHalf)
	LUAAI_FIND_HALF("notFindTowerHalf", notFindTowerHalf)
	LUAAI_FIND_HALF("stepBack", stepBack)
#undef LUAAI_FIND_HALF
	M["stepOn"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		c->stepOn();
		return 0;
	};
	M["distanceIgnoreOriginY"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		if (!c->_mainTarget.get())
			return 0;
		Vec2 sp = c->getDistanceToTargetAndIgnoreOriginY();
		lua_pushnumber(L, sp.x);
		lua_pushnumber(L, sp.y);
		return 2;
	};
	// self:distanceTo(unit) -> dx, dy
	M["distanceTo"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		CharacterBase *t = luaAIToChar(L, 2);
		if (!t)
			return luaL_error(L, "distanceTo: unit tujuan tidak valid");
		Vec2 sp = t->getPosition() - c->getPosition();
		lua_pushnumber(L, sp.x);
		lua_pushnumber(L, sp.y);
		return 2;
	};
	// jarak spawn clone/kugutsu dari pemilik (px, bawaan 32); dikembalikan ke 32 setelah satu kali setClone
	M["setCloneOffset"] = [](lua_State *L) -> int {
		LUAAI_SELF(c);
		c->_cloneOffset = (int)luaL_checknumber(L, 2);
		return 0;
	};

	// ---------- tambahan untuk script AI lengkap ----------
#define LUAAI_M(name, ...)                 \
	M[name] = [](lua_State *L) -> int {    \
		LUAAI_SELF(c);                     \
		__VA_ARGS__                        \
	};
	LUAAI_M("cancelResumeAction",
		c->unschedule(schedule_selector(CharacterBase::resumeAction));
		c->unschedule(schedule_selector(CharacterBase::resumeActionLua));
		return 0;)
	LUAAI_M("resetDefenseValue", c->resetDefenseValue((int)luaL_checknumber(L, 2)); return 0;)
	LUAAI_M("knockDown", c->knockDown(); return 0;)
	LUAAI_M("setHpBarY",
		const float y = (float)luaL_checknumber(L, 2);
		if (c->_hpBar) c->_hpBar->setPositionY(y);
		return 0;)
	LUAAI_M("setPosition", c->setPosition(Vec2((float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3))); return 0;)
	LUAAI_M("setAnchorPoint", c->setAnchorPoint(Vec2((float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3))); return 0;)
	LUAAI_M("setItem",
		const char *item = luaL_checkstring(L, 2);
		if (!luaAIEq(item, "Item1")) return luaL_error(L, "setItem: hanya 'Item1'");
		c->setItem(Item1);
		return 0;)
	LUAAI_M("scheduleEnableSkill1",
		c->scheduleOnce(schedule_selector(CharacterBase::enableSkill1), (float)luaL_optnumber(L, 2, c->_sAttackCD1));
		return 0;)
	LUAAI_M("scheduleEnableSkill2",
		c->scheduleOnce(schedule_selector(CharacterBase::enableSkill2), c->_sAttackCD2);
		return 0;)
	// self:countAllies(jarak, 'Chiyo'): kawan hero hidup dalam jarak (dx <= jarak), selain bentuk yang disebut
	LUAAI_M("countAllies",
		const float range = (float)luaL_checknumber(L, 2);
		const std::string skip = luaL_optstring(L, 3, "");
		int count = 0;
		for (auto hero : getGameLayer()->_CharacterArray)
			if (c->getGroup() == hero->getGroup() && hero->isPlayerOrCom() && hero->getState() != State::DEAD &&
				hero->formName() != skip && (hero->getPosition() - c->getPosition()).x <= range)
				++count;
		lua_pushnumber(L, count);
		return 1;)
	LUAAI_M("masterAttack",
		ABType t;
		if (!luaAIParseAttack(luaL_checkstring(L, 2), t)) return luaL_error(L, "masterAttack: tipe tidak dikenal");
		if (c->getMaster()) c->getMaster()->attack(t);
		return 0;)
	// sama dengan bagian akhir Kakashi: musuh yang invisible dalam jangkauan terlihat lagi
	LUAAI_M("revealEnemies",
		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (c->getGroup() == hero->getGroup() || !hero->isPlayerOrCom() || hero->getState() == State::HURT || hero->getState() == State::DEAD)
				continue;
			if ((hero->getPosition() - c->getPosition()).x >= kAttackRange || hero->_isVisable)
				continue;
			if (hero->formName() == HeroEnum::Konan || hero->formName() == HeroEnum::Deidara)
				hero->unschedule(schedule_selector(CharacterBase::disableBuff));
			hero->setOpacity(255);
			hero->setVisible(true);
			if (hero->_hpBar) hero->_hpBar->setVisible(true);
			if (hero->_shadow) hero->_shadow->setVisible(true);
			hero->_isVisable = true;
		}
		return 0;)
	// Ino::releaseControlled(), hanya korban milik unit ini. Mengembalikan jumlah yang dilepas.
	LUAAI_M("releaseControlledHeroes",
		const bool idleAfter = lua_toboolean(L, 2) != 0;
		auto gameLayer = getGameLayer();
		const bool selfIsPlayer = c->isPlayer();
		int released = 0;
		for (auto hero : gameLayer->_CharacterArray)
		{
			if (!hero->_isControlled || hero->_controller != c)
				continue;
			++released;
			hero->_isControlled = false;
			hero->setController(nullptr);
			if (selfIsPlayer)
			{
				gameLayer->controlChar = nullptr;
				gameLayer->currentPlayer = static_cast<Hero *>(c);
			}
			hero->changeGroup();
			if (hero->isPlayer())
			{
				hero->unschedule(schedule_selector(Ino::setAI));
				hero->_isAI = false;
				gameLayer->getHudLayer()->_isAllButtonLocked = false;
			}
			else if (selfIsPlayer && hero->getState() != State::DEAD)
			{
				hero->unschedule(schedule_selector(Ino::setAI));
				hero->doAI();
			}
		}
		if (selfIsPlayer && released > 0)
		{
			gameLayer->currentPlayer = static_cast<Hero *>(c);
			gameLayer->getHudLayer()->updateSkillButtons();
			gameLayer->getHudLayer()->syncSkillCooldowns();
		}
		if (idleAfter && (released > 0 || c->_isArmored) && c->getState() != State::DEAD)
			c->idle();
		lua_pushnumber(L, released);
		return 1;)
	// klon memakai class C++ (tidak menjalankan script Lua pemiliknya)
	LUAAI_M("createClone",
		const std::string name = luaL_checkstring(L, 2);
		Hero *owner = static_cast<Hero *>(c);
		Hero *h = nullptr;
		if (AiCompat::formName(name) == HeroEnum::Naruto)
			h = owner->createCloneHero<NarutoClone>(name);
		else if (AiCompat::formName(name) == HeroEnum::SageNaruto)
			h = owner->createCloneHero<SageNarutoClone>(name);
		else if (AiCompat::formName(name) == HeroEnum::RikudoNaruto)
			h = owner->createCloneHero<RikudoNarutoClone>(name);
		else // nama lain (mis. Yagura): data milik `name`, AI klon yang memakai skill1
			h = owner->createCloneHero<SageNarutoClone>(name);
		if (h) h->_noLuaAI = true;
		luaAIPushProxy(L, h, true);
		return 1;)
	LUAAI_M("setupSpcSkill1Clone",
		CharacterBase *clone = luaAIToChar(L, 2);
		if (clone) luaAISetupSpcSkill1(c, clone);
		return 0;)
	LUAAI_M("createSageNarutoClone",
		Hero *h = static_cast<Hero *>(c)->createCloneHero<SageNarutoClone>(c->getName());
		if (h)
		{
			h->_noLuaAI = true;
			luaAISetupSpcSkill1(c, h);
		}
		luaAIPushProxy(L, h, true);
		return 1;)
#undef LUAAI_M

	// ---------- properti baca ----------
#define LUAAI_GET_BOOL(key, expr) \
	G[key] = [](lua_State *L, CharacterBase *c) { lua_pushboolean(L, (expr) ? 1 : 0); };
#define LUAAI_GET_NUM(key, expr) \
	G[key] = [](lua_State *L, CharacterBase *c) { lua_pushnumber(L, (double)(expr)); };
#define LUAAI_GET_STR(key, expr) \
	G[key] = [](lua_State *L, CharacterBase *c) { lua_pushstring(L, (expr).c_str()); };

	LUAAI_GET_BOOL("isPlayer", c->isPlayer())
	LUAAI_GET_BOOL("isCom", c->isCom())
	LUAAI_GET_BOOL("isPlayerOrCom", c->isPlayerOrCom())
	LUAAI_GET_BOOL("isTower", c->isTower())
	LUAAI_GET_BOOL("isClone", c->isClone())
	LUAAI_GET_BOOL("isKugutsu", c->isKugutsu())
	LUAAI_GET_BOOL("isSummon", c->isSummon())
	LUAAI_GET_BOOL("isMon", c->isMon())
	LUAAI_GET_NUM("hp", c->getHP())
	LUAAI_GET_NUM("maxHp", c->getMaxHP())
	LUAAI_GET_NUM("level", c->_level)
	LUAAI_GET_NUM("exp", c->_exp)
	LUAAI_GET_NUM("x", c->getPositionX())
	LUAAI_GET_NUM("y", c->getPositionY())
	LUAAI_GET_NUM("walkSpeed", c->_walkSpeed)
	LUAAI_GET_NUM("cloneOffset", c->_cloneOffset)
	G["role"] = [](lua_State *L, CharacterBase *c) {
		static const char *const names[] = {"Com", "Player", "Hero", "Flog", "Tower", "Bullet", "Clone", "Kugutsu", "Mon", "Summon"};
		const size_t i = (size_t)c->_role;
		lua_pushstring(L, i < sizeof(names) / sizeof(names[0]) ? names[i] : "");
	};
	G["group"] = [](lua_State *L, CharacterBase *c) { lua_pushstring(L, c->getGroup() == Group::Konoha ? "Konoha" : "Akatsuki"); };
	LUAAI_GET_NUM("skillChangeBuffValue", c->_skillChangeBuffValue)
	LUAAI_GET_BOOL("isFreeState", c->isFreeState())
	LUAAI_GET_BOOL("isControlled", c->_isControlled)
	LUAAI_GET_BOOL("isArmored", c->_isArmored)
	LUAAI_GET_BOOL("isHealing", c->_isHealing)
	LUAAI_GET_BOOL("isBaseDanger", c->isBaseDanger)
	LUAAI_GET_BOOL("isFlog", c->isFlog())
	LUAAI_GET_BOOL("isNotFlog", c->isNotFlog())
	LUAAI_GET_BOOL("isNotTower", c->isNotTower())
	LUAAI_GET_BOOL("isOnlySkillLocked", c->_isOnlySkillLocked)
	LUAAI_GET_BOOL("isOugis2Game", getGameLayer()->_isOugis2Game)
	LUAAI_GET_BOOL("hasBuff", c->_luaBuff != nullptr)	// buff #Buff sedang aktif
	LUAAI_GET_BOOL("canSkill1", c->_isCanSkill1)
	LUAAI_GET_BOOL("canSkill2", c->_isCanSkill2)
	LUAAI_GET_BOOL("canSkill3", c->_isCanSkill3)
	LUAAI_GET_BOOL("canOugis1", c->_isCanOugis1)
	LUAAI_GET_BOOL("canOugis2", c->_isCanOugis2)
	LUAAI_GET_BOOL("canGear00", c->_isCanGear00)
	LUAAI_GET_BOOL("canGear03", c->_isCanGear03)
	LUAAI_GET_BOOL("canGear06", c->_isCanGear06)
	LUAAI_GET_NUM("def", c->getDEF())
	LUAAI_GET_NUM("enemyCombatPoint", c->enemyCombatPoint)
	LUAAI_GET_NUM("friendCombatPoint", c->friendCombatPoint)
	LUAAI_GET_NUM("nAttackValue", c->getNAttackValue())
	LUAAI_GET_NUM("nAttackRangeX", c->_nAttackRangeX)
	LUAAI_GET_NUM("nAttackRangeY", c->_nAttackRangeY)
	LUAAI_GET_NUM("hpPercent", c->getHpPercent())
	// self.master: pemilik summon/kugutsu/clone (nil bila tidak ada). Bisa dipakai seperti unit lain:
	// self.master.state, self.master:attack('SKILL2'), self:distanceTo(self.master)
	G["master"] = [](lua_State *L, CharacterBase *c) { luaAIPushProxy(L, c->getMaster(), true); };
	LUAAI_GET_BOOL("isAI", c->_isAI)
	LUAAI_GET_NUM("ckr", c->getCKR())
	LUAAI_GET_NUM("ckr2", c->getCKR2())
	LUAAI_GET_NUM("coin", c->getCoin())
	LUAAI_GET_NUM("height", c->getHeight())
	LUAAI_GET_BOOL("isBullet", c->isBullet())
	LUAAI_GET_BOOL("isGuardian", c->isGuardian())
	LUAAI_GET_BOOL("isInvincible", c->_isInvincible)
	LUAAI_GET_NUM("gearCount", c->getGearArray().size())
	LUAAI_GET_NUM("healBuffValue", c->_healBuffValue)
	LUAAI_GET_STR("name", c->getName())
	LUAAI_GET_STR("form", c->formName())
	LUAAI_GET_STR("nAttackType", c->_nAttackType)
	LUAAI_GET_STR("spcAttackType1", c->_spcAttackType1)
	LUAAI_GET_STR("spcAttackType2", c->_spcAttackType2)
	LUAAI_GET_STR("spcAttackType3", c->_spcAttackType3)
	G["state"] = [](lua_State *L, CharacterBase *c) {
		const size_t i = (size_t)c->_state;
		lua_pushstring(L, i < sizeof(kLuaAIStates) / sizeof(kLuaAIStates[0]) ? kLuaAIStates[i] : "IDLE");
	};

	LUAAI_GET_BOOL("isSticking", c->_isSticking)
	LUAAI_GET_BOOL("isVisable", c->_isVisable)
	LUAAI_GET_BOOL("isFlipped", c->_isFlipped)
	LUAAI_GET_BOOL("canItem1", c->_isCanItem1)
	LUAAI_GET_BOOL("hasArmorBroken", c->hasArmorBroken)
	LUAAI_GET_BOOL("isAllAttackLocked", c->_isAllAttackLocked)
	LUAAI_GET_NUM("skillUPBuffValue", c->_skillUPBuffValue)
	LUAAI_GET_NUM("battleCondiction", c->battleCondiction)
	LUAAI_GET_NUM("buffStartTime", c->_buffStartTime)
	LUAAI_GET_NUM("originY", c->_originY)
	LUAAI_GET_NUM("originSpeed", c->_originSpeed)
	LUAAI_GET_NUM("sAttackValue1", c->getSAttackValue1())
	LUAAI_GET_NUM("tempAttackValue1", c->getTempAttackValue1())
	LUAAI_GET_NUM("spcAttackValue1", c->getSpcAttackValue1())
	LUAAI_GET_NUM("spcAttackValue2", c->getSpcAttackValue2())
	LUAAI_GET_NUM("spcAttackRangeX2", c->_spcAttackRangeX2)
	LUAAI_GET_NUM("spcAttackRangeY2", c->_spcAttackRangeY2)
	LUAAI_GET_NUM("spcAttackRangeX3", c->_spcAttackRangeX3)
	LUAAI_GET_NUM("spcAttackRangeY3", c->_spcAttackRangeY3)
	LUAAI_GET_NUM("attackRangeX", c->_attackRangeX)
	LUAAI_GET_NUM("attackRangeY", c->_attackRangeY)
	LUAAI_GET_NUM("attackValue", c->_attackValue)
	LUAAI_GET_STR("attackType", c->getAttackType())

	// ---------- properti tulis ----------
	S["def"] = [](lua_State *L, CharacterBase *c, int i) { c->setDEF((int)lua_tonumber(L, i)); };
	S["originSpeed"] = [](lua_State *L, CharacterBase *c, int i) { c->_originSpeed = (int)lua_tonumber(L, i); };
	S["hasArmorBroken"] = [](lua_State *L, CharacterBase *c, int i) { c->hasArmorBroken = lua_toboolean(L, i) != 0; };
	S["isAllAttackLocked"] = [](lua_State *L, CharacterBase *c, int i) { c->_isAllAttackLocked = lua_toboolean(L, i) != 0; };
	S["sAttackValue1"] = [](lua_State *L, CharacterBase *c, int i) { c->setSAttackValue1((uint32_t)lua_tonumber(L, i)); };
	S["tempAttackValue1"] = [](lua_State *L, CharacterBase *c, int i) { c->setTempAttackValue1((uint32_t)lua_tonumber(L, i)); };
	S["attackRangeX"] = [](lua_State *L, CharacterBase *c, int i) { c->_attackRangeX = (int)lua_tonumber(L, i); };
	S["attackRangeY"] = [](lua_State *L, CharacterBase *c, int i) { c->_attackRangeY = (int)lua_tonumber(L, i); };
	S["attackValue"] = [](lua_State *L, CharacterBase *c, int i) { c->_attackValue = (uint32_t)lua_tonumber(L, i); };
	S["attackType"] = [](lua_State *L, CharacterBase *c, int i) {
		if (const char *s = lua_tostring(L, i))
			c->setAttackType(s);
	};
	S["skillChangeBuffValue"] = [](lua_State *L, CharacterBase *c, int i) { c->_skillChangeBuffValue = (uint32_t)lua_tonumber(L, i); };
	S["canSkill1"] = [](lua_State *L, CharacterBase *c, int i) { c->_isCanSkill1 = lua_toboolean(L, i) != 0; };
	S["walkSpeed"] = [](lua_State *L, CharacterBase *c, int i) { c->_walkSpeed = (int)lua_tonumber(L, i); };
	S["cloneOffset"] = [](lua_State *L, CharacterBase *c, int i) { c->_cloneOffset = (int)lua_tonumber(L, i); };
	S["healBuffValue"] = [](lua_State *L, CharacterBase *c, int i) { c->_healBuffValue = (uint32_t)lua_tonumber(L, i); };
	S["isArmored"] = [](lua_State *L, CharacterBase *c, int i) { c->_isArmored = lua_toboolean(L, i) != 0; };
	S["isOnlySkillLocked"] = [](lua_State *L, CharacterBase *c, int i) { c->_isOnlySkillLocked = lua_toboolean(L, i) != 0; };
	S["nAttackValue"] = [](lua_State *L, CharacterBase *c, int i) { c->setNAttackValue((uint32_t)lua_tonumber(L, i)); };
	S["nAttackRangeX"] = [](lua_State *L, CharacterBase *c, int i) { c->_nAttackRangeX = (int)lua_tonumber(L, i); };
	S["nAttackRangeY"] = [](lua_State *L, CharacterBase *c, int i) { c->_nAttackRangeY = (int)lua_tonumber(L, i); };
	S["nAttackType"] = [](lua_State *L, CharacterBase *c, int i) {
		const char *s = lua_tostring(L, i);
		if (s)
			c->_nAttackType = s;
	};
	S["state"] = [](lua_State *L, CharacterBase *c, int i) {
		const char *s = lua_tostring(L, i);
		if (!s)
			return;
		for (size_t k = 0; k < sizeof(kLuaAIStates) / sizeof(kLuaAIStates[0]); ++k)
			if (luaAIEq(s, kLuaAIStates[k]))
			{
				c->_state = (State)k;
				return;
			}
	};

	// ---------- metatable ----------
	luaL_newmetatable(L, kLuaAIMeta);

	// __index(self, key): method -> properti -> properti bebas buatan Lua
	lua_CFunction indexFn = [](lua_State *L) -> int {
		CharacterBase *c = luaAIToChar(L, 1);
		const char *key = lua_tostring(L, 2);
		if (!key)
		{
			lua_pushnil(L);
			return 1;
		}
		auto m = luaAIMethods().find(key);
		if (m != luaAIMethods().end())
		{
			lua_pushcfunction(L, m->second);
			return 1;
		}
		if (!c)
			return luaL_error(L, "unit sudah tidak valid (dibuang): properti '%s'", key);
		auto g = luaAIGetters().find(key);
		if (g != luaAIGetters().end())
		{
			g->second(L, c);
			return 1;
		}
		luaAIPushStore(L, c, false);
		if (lua_istable(L, -1))
		{
			lua_pushvalue(L, 2);
			lua_rawget(L, -2);
			return 1;
		}
		lua_pushnil(L);
		return 1;
	};
	lua_pushcfunction(L, indexFn);
	lua_setfield(L, -2, "__index");

	// __newindex(self, key, value)
	lua_CFunction newIndexFn = [](lua_State *L) -> int {
		CharacterBase *c = luaAIToChar(L, 1);
		const char *key = lua_tostring(L, 2);
		if (!key)
			return 0;
		if (!c)
			return luaL_error(L, "unit sudah tidak valid (dibuang): menulis '%s'", key);
		auto s = luaAISetters().find(key);
		if (s != luaAISetters().end())
		{
			s->second(L, c, 3);
			return 0;
		}
		if (luaAIGetters().count(key))
			return luaL_error(L, "properti '%s' hanya bisa dibaca", key);
		luaAIPushStore(L, c, true);
		lua_pushvalue(L, 2);
		lua_pushvalue(L, 3);
		lua_rawset(L, -3);
		return 0;
	};
	lua_pushcfunction(L, newIndexFn);
	lua_setfield(L, -2, "__newindex");

	// __gc: lepaskan retain proxy
	lua_CFunction gcFn = [](lua_State *L) -> int {
		if (lua_type(L, 1) == LUA_TUSERDATA)
			luaAIDropProxy((LuaAIProxy *)lua_touserdata(L, 1));
		return 0;
	};
	lua_pushcfunction(L, gcFn);
	lua_setfield(L, -2, "__gc");

	// self == target
	lua_CFunction eqFn = [](lua_State *L) -> int {
		CharacterBase *a = luaAIToChar(L, 1);
		CharacterBase *b = luaAIToChar(L, 2);
		lua_pushboolean(L, a && a == b);
		return 1;
	};
	lua_pushcfunction(L, eqFn);
	lua_setfield(L, -2, "__eq");

	lua_pop(L, 1);

#undef LUAAI_SELF
#undef LUAAI_GET_BOOL
#undef LUAAI_GET_NUM
#undef LUAAI_GET_STR
}
