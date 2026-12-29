#pragma once
#include "HudLayer.h"
#include "GameLayer.h"
#include "CharacterBase.h"
#include "Core/Hero.hpp"
#include "CCLuaEngine.h"
extern "C"
{
#include "lauxlib.h"
#include "lua.h"
}

// Pengaturan dari lua/ui/ModMenu.lua. Kalau file hilang / salah, dipakai nilai bawaan di bawah.
struct ModMenuConfig
{
	bool enabled = true;
	std::string buttonImage = "Img/ModMenu/ModMenu.png";
	float buttonScale = 0.10f;
	bool buttonSpin = true;
	std::string background = "Img/ModMenu/ModeMenu_bg.png";
	std::string leftButton = "Img/ModMenu/left_btn.png";
	std::string rightButton = "Img/ModMenu/right_btn.png";
	std::string closeButton = "Img/ModMenu/close_btn.png";
	std::string headerFont = "Fonts/BarberChop.ttf";
	std::string optionFont = "Fonts/ReggaeOne.ttf";
	float panelScale = 0.60f, headerSize = 13.0f, optionSize = 10.0f, closeSize = 26.0f;
	ccColor3B headerColor = ccc3(255, 160, 50), onColor = ccc3(255, 255, 255), offColor = ccc3(128, 128, 128);
	std::string titleCoins = "Coins", titleAI = "AI", titleHp = "HP", titleCD = "Cooldown";
	std::string titleTd = "True Damage";
	std::string titleTdTeam = "TD Team", titleTdEnemy = "TD Enemy";
	std::string titleAITeam = "AI Team", titleAIEnemy = "AI Enemy";
	std::string titleCoinsTeam = "Coins Team", titleHpTeam = "HP Team", titleCDTeam = "CD Team";
	std::string titleHpEnemy = "HP Enemy";
	std::string titlePlayer = "Player", titleTeam = "Team", titleEnemy = "Enemy";
	std::vector<std::pair<std::string, int>> coins = {{" 1k ", 1000}, {" 2k ", 2000}, {" 3k ", 3000}, {" 4k ", 4000}, {" 5k ", 5000}};
	std::vector<int> aiDelays = {0, 3, 5, 10, 15, 20};
	std::vector<int> hpValues = {10000, 50000, 100000, -1}; // -1 = GodMode
	bool hpLock = false;
};

// 100000 -> "100k"
inline std::string modMenuNumber(int v)
{
	return (v >= 1000 && v % 1000 == 0) ? std::to_string(v / 1000) + "k" : std::to_string(v);
}

inline ModMenuConfig loadModMenuConfig()
{
	ModMenuConfig c;
	auto engine = LuaEngine::defaultEngine();
	unsigned long len = 0;
	unsigned char *data = FileUtils::sharedFileUtils()->getFileData("lua/ui/ModMenu.lua", "r", &len);
	if (!engine || !data)
	{
		delete[] data;
		return c;
	}
	lua_State *L = engine->getLuaStack()->getLuaState();
	const int top = lua_gettop(L);
	if (luaL_loadbuffer(L, (const char *)data, len, "@lua/ui/ModMenu.lua") == 0 && lua_pcall(L, 0, 1, 0) == 0 && lua_istable(L, -1))
	{
		const int t = lua_gettop(L);
		lua_getfield(L, t, "enabled");
		if (lua_isboolean(L, -1))
			c.enabled = lua_toboolean(L, -1) != 0;
		lua_getfield(L, t, "buttonImage");
		if (lua_isstring(L, -1))
			c.buttonImage = lua_tostring(L, -1);
		lua_getfield(L, t, "buttonScale");
		if (lua_isnumber(L, -1) && lua_tonumber(L, -1) > 0)
			c.buttonScale = (float)lua_tonumber(L, -1);
		lua_getfield(L, t, "buttonSpin");
		if (lua_isboolean(L, -1))
			c.buttonSpin = lua_toboolean(L, -1) != 0;

		// Teks / angka / warna: kunci yang tidak ditulis tetap memakai nilai bawaan.
		auto readStr = [L, t](const char *key, std::string &out) {
			lua_getfield(L, t, key);
			if (lua_isstring(L, -1))
				out = lua_tostring(L, -1);
			lua_pop(L, 1);
		};
		auto readNum = [L, t](const char *key, float &out) {
			lua_getfield(L, t, key);
			if (lua_isnumber(L, -1) && lua_tonumber(L, -1) > 0)
				out = (float)lua_tonumber(L, -1);
			lua_pop(L, 1);
		};
		auto readColor = [L, t](const char *key, ccColor3B &out) {
			lua_getfield(L, t, key);
			if (lua_istable(L, -1))
			{
				int v[3] = {out.r, out.g, out.b};
				for (int i = 0; i < 3; ++i)
				{
					lua_rawgeti(L, -1, i + 1);
					if (lua_isnumber(L, -1))
						v[i] = std::max(0, std::min(255, (int)lua_tonumber(L, -1)));
					lua_pop(L, 1);
				}
				out = ccc3(v[0], v[1], v[2]);
			}
			lua_pop(L, 1);
		};
		readStr("background", c.background);
		readStr("leftButton", c.leftButton);
		readStr("rightButton", c.rightButton);
		readStr("closeButton", c.closeButton);
		readStr("headerFont", c.headerFont);
		readStr("optionFont", c.optionFont);
		readStr("titleCoins", c.titleCoins);
		readStr("titleAI", c.titleAI);
		readStr("titleAITeam", c.titleAITeam);
		readStr("titleAIEnemy", c.titleAIEnemy);
		readStr("titleCoinsTeam", c.titleCoinsTeam);
		readStr("titleHpTeam", c.titleHpTeam);
		readStr("titleCDTeam", c.titleCDTeam);
		readStr("titleHpEnemy", c.titleHpEnemy);
		readStr("titlePlayer", c.titlePlayer);
		readStr("titleTeam", c.titleTeam);
		readStr("titleEnemy", c.titleEnemy);
		readStr("titleHp", c.titleHp);
		lua_getfield(L, t, "hpLock");
		if (lua_isboolean(L, -1))
			c.hpLock = lua_toboolean(L, -1) != 0;
		lua_pop(L, 1);
		readStr("titleCD", c.titleCD);
		readStr("titleTd", c.titleTd);
		readStr("titleTdTeam", c.titleTdTeam);
		readStr("titleTdEnemy", c.titleTdEnemy);
		readNum("panelScale", c.panelScale);
		readNum("headerSize", c.headerSize);
		readNum("optionSize", c.optionSize);
		readNum("closeSize", c.closeSize);
		readColor("headerColor", c.headerColor);
		readColor("onColor", c.onColor);
		readColor("offColor", c.offColor);

		auto readList = [L, t](const char *key) {
			std::vector<int> out;
			lua_getfield(L, t, key);
			if (lua_istable(L, -1))
			{
				const int n = (int)lua_objlen(L, -1);
				for (int i = 1; i <= n; ++i)
				{
					lua_rawgeti(L, -1, i);
					if (lua_type(L, -1) == LUA_TSTRING && std::string(lua_tostring(L, -1)) == "GodMode")
						out.push_back(-1);
					else if (lua_isnumber(L, -1) && lua_tonumber(L, -1) >= 0)
						out.push_back((int)lua_tonumber(L, -1));
					lua_pop(L, 1);
				}
			}
			lua_pop(L, 1);
			return out;
		};
		std::vector<int> coins = readList("coins");
		coins.erase(std::remove(coins.begin(), coins.end(), -1), coins.end());
		if (!coins.empty())
		{
			c.coins.clear();
			for (int v : coins)
				c.coins.push_back({" " + modMenuNumber(v) + " ", v});
		}
		std::vector<int> delays = readList("aiDelays");
		delays.erase(std::remove(delays.begin(), delays.end(), -1), delays.end());
		if (!delays.empty())
			c.aiDelays = delays;
		const std::vector<int> hps = readList("hpValues");
		if (!hps.empty())
			c.hpValues = hps;
	}
	else
		CCLOG("[ModMenu] lua/ui/ModMenu.lua gagal dimuat, dipakai nilai bawaan");
	lua_settop(L, top);
	delete[] data;
	return c;
}

inline const ModMenuConfig &modMenuConfig()
{
	static const ModMenuConfig config = loadModMenuConfig();
	return config;
}

// Cari file gambar Mode Menu: coba beberapa nama/lokasi (Img/ModeMenu.png, Img/ModMenu.png, dst.).
// Return nullptr kalau tidak ada satupun.
inline const char *modeMenuFindFile(const char *const *candidates, int count)
{
	for (int i = 0; i < count; ++i)
	{
		if (FileUtils::sharedFileUtils()->isFileExist(candidates[i]))
			return candidates[i];
	}
	return nullptr;
}

// Tombol Mode Menu di HUD yang bisa digeser ke mana saja di layar.
//  - Tap singkat (tanpa geser)  -> menjalankan onTap (buka/tutup Mode Menu).
//  - Tahan lalu geser            -> tombol ikut jari, dibatasi supaya tidak keluar layar.
//  - Posisi terakhir disimpan (UserDefault) dan dipakai lagi pada pertandingan berikutnya.
// Header-only supaya tidak perlu mengubah file build.
class ModeMenuDragButton : public Node, public CCTouchDelegate
{
public:
	static ModeMenuDragButton *create(Node *content, float scale, const std::function<void()> &onTap)
	{
		auto btn = new ModeMenuDragButton();
		if (btn && btn->init(content, scale, onTap))
		{
			btn->autorelease();
			return btn;
		}
		delete btn;
		return nullptr;
	}

	bool init(Node *content, float scale, const std::function<void()> &onTap)
	{
		if (!Node::init())
			return false;
		_onTap = onTap;
		const Size sz = content->getContentSize();
		setContentSize(sz);
		setAnchorPoint(Vec2(0.5f, 0.5f));
		setScale(scale);
		content->setPosition(Vec2(sz.width / 2, sz.height / 2));
		addChild(content);
		return true;
	}

	// Pakai posisi tersimpan (kalau ada), kalau belum ada pakai posisi bawaan.
	void restoreOr(const Vec2 &defaultPos)
	{
		auto ud = UserDefault::sharedUserDefault();
		if (ud->getBoolForKey("modeBtnSaved"))
			setPosition(clampPos(Vec2(ud->getFloatForKey("modeBtnX"), ud->getFloatForKey("modeBtnY"))));
		else
			setPosition(clampPos(defaultPos));
	}

	void onEnter()
	{
		Node::onEnter();
		// -129: lebih dulu dari Menu biasa (-128), tapi di bawah popup Mode Menu (-200).
		Director::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -129, true);
	}

	void onExit()
	{
		Director::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
		Node::onExit();
	}

	bool ccTouchBegan(Touch *touch, Event *event)
	{
		if (!isVisible() || !getParent())
			return false;
		const Size sz = getContentSize();
		if (!CCRect(0, 0, sz.width, sz.height).containsPoint(convertTouchToNodeSpace(touch)))
			return false;
		_startTouch = getParent()->convertTouchToNodeSpace(touch);
		_startPos = getPosition();
		_dragging = false;
		return true;
	}

	void ccTouchMoved(Touch *touch, Event *event)
	{
		const Vec2 cur = getParent()->convertTouchToNodeSpace(touch);
		const float dx = cur.x - _startTouch.x;
		const float dy = cur.y - _startTouch.y;
		if (!_dragging)
		{
			if (sqrtf(dx * dx + dy * dy) < kDragThreshold)
				return; // masih dianggap tap
			_dragging = true;
		}
		setPosition(clampPos(Vec2(_startPos.x + dx, _startPos.y + dy)));
	}

	void ccTouchEnded(Touch *touch, Event *event)
	{
		if (_dragging)
		{
			_dragging = false;
			savePos();
			return;
		}
		if (_onTap)
			_onTap();
	}

	void ccTouchCancelled(Touch *touch, Event *event)
	{
		if (_dragging)
		{
			_dragging = false;
			savePos();
		}
	}

private:
	static constexpr float kDragThreshold = 8.0f; // geser kurang dari ini = tap biasa

	std::function<void()> _onTap;
	Vec2 _startTouch;
	Vec2 _startPos;
	bool _dragging = false;

	// Batasi posisi supaya seluruh tombol tetap berada di dalam layar.
	Vec2 clampPos(const Vec2 &p)
	{
		const Size sz = getContentSize();
		const float hw = sz.width * getScale() / 2;
		const float hh = sz.height * getScale() / 2;
		float x = p.x < hw ? hw : p.x;
		float y = p.y < hh ? hh : p.y;
		if (x > winSize.width - hw)
			x = winSize.width - hw;
		if (y > winSize.height - hh)
			y = winSize.height - hh;
		return Vec2(x, y);
	}

	void savePos()
	{
		auto ud = UserDefault::sharedUserDefault();
		ud->setFloatForKey("modeBtnX", getPositionX());
		ud->setFloatForKey("modeBtnY", getPositionY());
		ud->setBoolForKey("modeBtnSaved", true);
		ud->flush();
	}
};

// Mod Menu. Susunan dan logika tampilan ada di lua/ui/ModMenu.lua (modMenuOpen, modMenuTap, modMenuRefresh).
// C++ di sini hanya: menelan sentuhan, menyediakan fungsi gambar, dan menjalankan efek ke game.
class ModeMenuLayer : public Layer
{
public:
	static ModeMenuLayer *create(HudLayer *hud)
	{
		auto layer = new ModeMenuLayer();
		if (layer && layer->init(hud))
		{
			layer->autorelease();
			return layer;
		}
		delete layer;
		return nullptr;
	}

	bool init(HudLayer *hud)
	{
		if (!Layer::init())
			return false;
		_hud = hud;
		_content = Node::create();
		addChild(_content, 1);

		registerLua(state());
		current() = this;
		if (!callLua("modMenuOpen", 0, 0, 0))
			showError();
		return true;
	}

	void onEnter()
	{
		Layer::onEnter();
		current() = this;
		Director::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -200, true);
	}

	void onExit()
	{
		Director::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
		if (current() == this)
			current() = nullptr;
		Layer::onExit();
	}

	// Popup menelan semua sentuhan selama terbuka supaya tidak tembus ke tombol game di belakangnya.
	bool ccTouchBegan(Touch *touch, Event *event)
	{
		return !_closing;
	}

	void ccTouchEnded(Touch *touch, Event *event)
	{
		if (_closing)
			return;
		if (_failed)
		{
			close();
			return;
		}
		const Vec2 p = convertTouchToNodeSpace(touch);
		current() = this;
		if (!callLua("modMenuTap", 2, p.x, p.y))
			showError();
	}

private:
	HudLayer *_hud = nullptr;
	Node *_content = nullptr;
	bool _closing = false;
	bool _failed = false;
	std::string _error;
	static constexpr int kFlashTag = 0x4D4D;

	static ModeMenuLayer *&current()
	{
		static ModeMenuLayer *layer = nullptr;
		return layer;
	}

	static lua_State *state() { return LuaEngine::defaultEngine()->getLuaStack()->getLuaState(); }

	void close()
	{
		if (_closing)
			return;
		_closing = true;
		_hud->closeModeMenu();
	}

	bool callLua(const char *name, int nargs, float a, float b)
	{
		lua_State *L = state();
		const int top = lua_gettop(L);
		lua_getglobal(L, name);
		bool ok = false;
		if (!lua_isfunction(L, -1))
			_error = "ModMenu.lua belum diperbarui";
		else
		{
			if (nargs == 2)
			{
				lua_pushnumber(L, a);
				lua_pushnumber(L, b);
			}
			ok = lua_pcall(L, nargs, 0, 0) == 0;
			if (!ok)
				_error = lua_tostring(L, -1) ? lua_tostring(L, -1) : "error Lua";
		}
		lua_settop(L, top);
		return ok;
	}

	// Error Lua ditampilkan di layar; ketuk sekali untuk menutup.
	void showError()
	{
		_failed = true;
		CCLOG("[ModMenu] %s", _error.c_str());
		_content->removeAllChildren();
		auto label = CCLabelTTF::create(_error.c_str(), "Arial", 12);
		label->setPosition(Vec2(winSize.width / 2, winSize.height / 2));
		_content->addChild(label);
	}

	// ---------------------------------------------------------------- fungsi untuk Lua ----
	static void registerLua(lua_State *L)
	{
		lua_register(L, "modWinSize", luaWinSize);
		lua_register(L, "modClear", luaClear);
		lua_register(L, "modImage", luaImage);
		lua_register(L, "modText", luaText);
		lua_register(L, "modSound", luaSound);
		lua_register(L, "modClose", luaClose);
		lua_register(L, "modFlash", luaFlash);
		lua_register(L, "modCount", luaCount);
		lua_register(L, "modActive", luaActive);
		lua_register(L, "modTap", luaTap);
		lua_register(L, "modStep", luaStep);
	}

	static int luaWinSize(lua_State *L)
	{
		lua_pushnumber(L, winSize.width);
		lua_pushnumber(L, winSize.height);
		return 2;
	}

	static int luaClear(lua_State *L)
	{
		if (auto self = current())
			self->_content->removeAllChildren();
		return 0;
	}

	// modImage(path, x, y, tinggi, skala) -> lebar, tinggi. tinggi > 0 dipakai lebih dulu daripada skala.
	// Return nil kalau gambar tidak ada.
	static int luaImage(lua_State *L)
	{
		auto self = current();
		const char *path = luaL_checkstring(L, 1);
		const float x = (float)luaL_checknumber(L, 2), y = (float)luaL_checknumber(L, 3);
		const float height = (float)luaL_optnumber(L, 4, 0);
		float scale = (float)luaL_optnumber(L, 5, 1);
		if (!self || !FileUtils::sharedFileUtils()->isFileExist(path))
			return 0;
		auto spr = Sprite::create(path);
		if (!spr)
			return 0;
		if (height > 0)
			scale = height / spr->getContentSize().height;
		spr->setScale(scale);
		spr->setPosition(Vec2(x, y));
		self->_content->addChild(spr);
		lua_pushnumber(L, spr->getContentSize().width * scale);
		lua_pushnumber(L, spr->getContentSize().height * scale);
		return 2;
	}

	// modText(teks, font, ukuran, r, g, b, x, y, lebarMaks) -> tinggi. Outline hitam, (x, y) = tengah teks.
	static int luaText(lua_State *L)
	{
		auto self = current();
		const char *text = luaL_checkstring(L, 1);
		const char *font = luaL_checkstring(L, 2);
		const float size = (float)luaL_checknumber(L, 3);
		const ccColor3B color = ccc3((int)luaL_checknumber(L, 4), (int)luaL_checknumber(L, 5), (int)luaL_checknumber(L, 6));
		const float x = (float)luaL_checknumber(L, 7), y = (float)luaL_checknumber(L, 8);
		const float maxW = (float)luaL_optnumber(L, 9, 10000);
		if (!self)
			return 0;
		if (!FileUtils::sharedFileUtils()->isFileExist(font))
			font = "Fonts/njNaruto.ttf";

		auto front = CCLabelTTF::create(text, font, size);
		const float w = front->getContentSize().width + 4, h = front->getContentSize().height + 4;
		const float scale = std::min(1.0f, maxW / w);

		static const int kOff[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, 1}, {1, -1}, {-1, -1}};
		for (auto &o : kOff)
		{
			auto stroke = CCLabelTTF::create(text, font, size);
			stroke->setColor(ccc3(0, 0, 0));
			stroke->setScale(scale);
			stroke->setPosition(Vec2(x + o[0] * scale, y + o[1] * scale));
			self->_content->addChild(stroke);
		}
		front->setColor(color);
		front->setScale(scale);
		front->setPosition(Vec2(x, y));
		self->_content->addChild(front);
		lua_pushnumber(L, h);
		return 1;
	}

	static int luaSound(lua_State *L)
	{
		SimpleAudioEngine::sharedEngine()->playEffect(luaL_checkstring(L, 1));
		return 0;
	}

	static int luaClose(lua_State *L)
	{
		if (auto self = current())
			self->close();
		return 0;
	}

	// modFlash(detik): setelah jeda, modMenuRefresh(true) dipanggil.
	static int luaFlash(lua_State *L)
	{
		auto self = current();
		const float delay = (float)luaL_checknumber(L, 1);
		if (!self)
			return 0;
		self->stopActionByTag(kFlashTag);
		auto seq = Sequence::create(DelayTime::create(delay), CallFunc::create([self]() {
										current() = self;
										if (!self->callLua("modMenuRefresh", 0, 0, 0))
											self->showError(); }),
									nullptr);
		seq->setTag(kFlashTag);
		self->runAction(seq);
		return 0;
	}

	// Halaman: 0 = Player, 1 = Team, 2 = Enemy
	static int luaCount(lua_State *L)
	{
		const int page = (int)luaL_checkinteger(L, 1);
		lua_pushinteger(L, page == 0 ? 1 : (int)HudLayer::modHeroes(page == 2).size());
		return 1;
	}

	// Karakter ke-index (mulai 1) di halaman Team / Enemy
	static Hero *heroAt(int page, int index)
	{
		if (page == 0)
			return nullptr;
		auto list = HudLayer::modHeroes(page == 2);
		if (index < 1 || index > (int)list.size())
			return nullptr;
		return list[index - 1];
	}

	static bool isActive(int page, const std::string &g, int v, Hero *hero)
	{
		if (page == 0)
		{
			if (g == "ai")
				return HudLayer::s_aiDelay == v;
			if (g == "hp")
				return HudLayer::s_hpChoice == v;
			if (g == "cd")
				return v >= 0 && v < 9 && HudLayer::s_noCD[v];
			if (g == "td")
				return v >= 0 && v < 6 && HudLayer::s_trueDmg[v];
			return false;
		}
		if (!hero)
			return false;
		if (g == "ai")
			return (v == 1) != hero->_modAiOff;
		if (g == "hp")
			return hero->_modHpChoice == v;
		if (g == "cd")
			return (hero->_modNoCD & (1 << v)) != 0;
		if (g == "td")
			return (hero->_modTrueDmg & (1 << v)) != 0;
		return false;
	}

	// modActive(halaman, grup, nilai, karakter) -> boolean
	static int luaActive(lua_State *L)
	{
		const int page = (int)luaL_checkinteger(L, 1);
		const std::string g = luaL_checkstring(L, 2);
		const int v = (int)luaL_checkinteger(L, 3);
		lua_pushboolean(L, isActive(page, g, v, heroAt(page, (int)luaL_optinteger(L, 4, 1))));
		return 1;
	}

	// Nilai diketuk: nyalakan / matikan (Coins: tambah)
	static int luaTap(lua_State *L)
	{
		const int page = (int)luaL_checkinteger(L, 1);
		const std::string g = luaL_checkstring(L, 2);
		const int v = (int)luaL_checkinteger(L, 3);
		auto hero = heroAt(page, (int)luaL_optinteger(L, 4, 1));
		if (page != 0 && !hero)
			return 0;
		const bool active = isActive(page, g, v, hero);

		if (g == "coin")
		{
			if (page == 0)
				HudLayer::addCoins((uint32_t)v);
			else
				hero->addCoin((uint32_t)v);
		}
		else if (g == "ai")
		{
			if (page == 0)
				HudLayer::applyAIDelay(active ? -1 : v);
		}
		else if (g == "hp")
		{
			if (page == 0)
				HudLayer::applyHp(active ? 0 : v);
			else
				HudLayer::applyHeroHp(hero, active ? 0 : v);
		}
		else if (g == "cd" && v >= 0 && v < 9)
		{
			if (page == 0)
				HudLayer::applyNoCD(v, !active);
			else
				hero->_modNoCD ^= (1 << v);
		}
		else if (g == "td" && v >= 0 && v < 6)
		{
			if (page == 0)
				HudLayer::s_trueDmg[v] = !active;
			else
				hero->_modTrueDmg ^= (1 << v);
		}
		return 0;
	}

	// Panah ditekan: kalau fiturnya sedang menyala, nilai baru langsung dipakai.
	static int luaStep(lua_State *L)
	{
		const int page = (int)luaL_checkinteger(L, 1);
		const std::string g = luaL_checkstring(L, 2);
		const int v = (int)luaL_checkinteger(L, 3);
		auto hero = heroAt(page, (int)luaL_optinteger(L, 4, 1));
		if (g == "ai")
		{
			if (page != 0 && hero)
				hero->_modAiOff = v == 0;
			else if (page == 0 && HudLayer::s_aiDelay >= 0)
				HudLayer::applyAIDelay(v);
		}
		else if (g == "hp")
		{
			if (page == 0 && HudLayer::s_hpChoice != 0)
				HudLayer::applyHp(v);
			else if (page != 0 && hero && hero->_modHpChoice != 0)
				HudLayer::applyHeroHp(hero, v);
		}
		return 0;
	}
};
