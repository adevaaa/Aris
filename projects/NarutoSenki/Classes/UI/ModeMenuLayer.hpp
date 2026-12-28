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

// Popup "Mode Menu": ModeMenu_bg.png (scale 0.60) berisi empat fitur, masing-masing satu baris:
//
//  Atas: [<] Player / Team / Enemy [>]  (halaman tanpa karakter dilewati, mis. Team di 1v1)
//  - Player : baris Coins, AI, HP, Cooldown untuk pemain.
//  - Team   : kolom Coins, AI, HP, Cooldown, True Damage; tiap kolom memilih Team1.. lalu nilainya.
//  - Enemy  : kolom AI Mode (Yes/No), HP (GodMode), dan True Damage untuk Enemy1..
//  Putih = aktif, abu-abu = nonaktif. Yes/No selalu putih.
// Header-only supaya tidak perlu mengubah file build.
class ModeMenuLayer : public Layer
{
public:
	enum Group
	{
		GCoin = 0,
		GAI,
		GHp,
		GCD,
		GTd
	};

	enum Page
	{
		PPlayer = 0,
		PTeam,
		PEnemy
	};

	// Area sentuh + aksinya; dibuat ulang setiap isi menu digambar
	struct Hit
	{
		CCRect rect;
		std::function<void()> fn;
	};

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

		buildPanel();
		buildCloseButton();
		_content = Node::create();
		addChild(_content, 1);
		for (auto &page : _val)
			for (auto &v : page)
				v = -1; // -1 = ikut nilai yang sedang aktif
		rebuild();
		return true;
	}

	void onEnter()
	{
		Layer::onEnter();
		Director::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -200, true);
	}

	void onExit()
	{
		Director::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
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
		const Vec2 p = convertTouchToNodeSpace(touch);

		if (_closeRect.containsPoint(p))
		{
			playSelectSound();
			close();
			return;
		}

		for (auto &hit : _hits)
		{
			if (hit.rect.containsPoint(p))
			{
				playSelectSound();
				auto fn = hit.fn; // _hits dibangun ulang di dalam aksi
				fn();
				return;
			}
		}

		if (!_panelRect.containsPoint(p))
			close();
	}

private:
	// ---------------------------------------------------------------- tampilan ----
	// Area "kertas" pada ModeMenu_bg.png (pecahan dari ukuran panel; ubah di sini kalau gambarnya diganti).
	static constexpr float kPaperLeft = 0.105f;	 // batas kiri isi (menghindari hiasan ombak di kiri-bawah)
	static constexpr float kPaperRight = 0.855f;	 // batas kanan isi
	// Pusat baris pertama / terakhir, dari tepi atas panel. Dipilih supaya keempat baris
	// berjarak sama dan tidak menempel ke garis emas atas/bawah kertas.
	static constexpr float kRowsTop = 0.225f;
	static constexpr float kRowsBottom = 0.753f;
	static constexpr float kArrowSpread = 0.20f; // jarak panah dari pusat nilai, pecahan lebar kolom kanan
	static constexpr float kColumnGap = 8.0f;	 // jarak kolom judul -> kolom selector
	static constexpr float kFlashTime = 0.25f;	 // lama teks Coins putih setelah ditekan
	static constexpr int kFlashTag = 0x4D4D;

	const float kPanelScale = modMenuConfig().panelScale;
	const float kHeaderSize = modMenuConfig().headerSize;
	const float kOptionSize = modMenuConfig().optionSize;
	const char *kHeaderFont = modMenuConfig().headerFont.c_str();
	const char *kOptionFont = modMenuConfig().optionFont.c_str();
	const char *kFallbackFont = "Fonts/njNaruto.ttf";

	// oranye = judul; putih = aktif; abu-abu = nonaktif
	static ccColor3B kHeaderColor() { return modMenuConfig().headerColor; }
	static ccColor3B kOnColor() { return modMenuConfig().onColor; }
	static ccColor3B kOffColor() { return modMenuConfig().offColor; }

	HudLayer *_hud = nullptr;
	CCRect _panelRect;
	CCRect _closeRect;
	Node *_content = nullptr;
	vector<Hit> _hits;
	int _page = PPlayer;
	int _val[3][5];				  // indeks nilai per halaman & grup
	int _target[3][5] = {{0}};	  // karakter yang dipilih per halaman & grup
	int _flash = -1;			  // grup Coins yang sedang berkedip
	bool _closing = false;

	void playSelectSound()
	{
		SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/select.ogg");
	}

	void close()
	{
		_closing = true;
		_hud->closeModeMenu();
	}

	// ---------------------------------------------------------------- pembuatan UI ----
	void buildPanel()
	{
		const char *kBgPaths[] = {modMenuConfig().background.c_str(), "Img/ModeMenu_bg.png", "ModeMenu_bg.png", "ModMenu_bg.png"};
		Sprite *bg = nullptr;
		if (auto path = modeMenuFindFile(kBgPaths, 4))
			bg = Sprite::create(path);

		Size panel;
		if (bg)
		{
			bg->setScale(kPanelScale);
			panel = Size(bg->getContentSize().width * kPanelScale, bg->getContentSize().height * kPanelScale);
		}
		else
		{
			// cadangan kalau gambar belum ada
			CCLOGERROR("Img/ModeMenu_bg.png not found");
			bg = Sprite::create();
			bg->setTextureRect(CCRect(0, 0, 360, 240));
			bg->setColor(ccc3(0, 0, 0));
			bg->setOpacity(200);
			panel = Size(360, 240);
		}

		const Vec2 center(winSize.width / 2, winSize.height / 2);
		bg->setPosition(center);
		addChild(bg, 0);
		_panelRect = CCRect(center.x - panel.width / 2, center.y - panel.height / 2, panel.width, panel.height);
	}

	// Tombol tutup (Img/close_btn.png) di pojok kanan atas panel.
	void buildCloseButton()
	{
		const char *kClosePaths[] = {modMenuConfig().closeButton.c_str(), "Img/close_btn.png"};
		const float kCloseSize = modMenuConfig().closeSize; // ukuran tombol tutup di layar
		const float kCloseInset = 6.0f; // jarak dari tepi kanan & atas panel
		const float kClosePad = 6.0f;	// area sentuh sedikit lebih besar dari gambarnya

		Node *closeNode = nullptr;
		if (auto path = modeMenuFindFile(kClosePaths, 2))
		{
			if (auto spr = Sprite::create(path))
			{
				spr->setScale(kCloseSize / spr->getContentSize().height);
				closeNode = spr;
			}
		}
		if (!closeNode)
		{
			CCLOGERROR("Img/close_btn.png not found, using text button");
			auto label = CCLabelTTF::create("X", kFallbackFont, 18);
			label->setColor(ccc3(255, 60, 60));
			closeNode = label;
		}

		const Vec2 cp(_panelRect.getMaxX() - kCloseInset - kCloseSize / 2, _panelRect.getMaxY() - kCloseInset - kCloseSize / 2);
		closeNode->setPosition(cp);
		addChild(closeNode, 2);
		_closeRect = CCRect(cp.x - kCloseSize / 2 - kClosePad, cp.y - kCloseSize / 2 - kClosePad, kCloseSize + kClosePad * 2, kCloseSize + kClosePad * 2);
	}

	// ---------------------------------------------------------------- isi menu ----
	vector<pair<string, int>> valueItems(int page, Group g)
	{
		const auto &cfg = modMenuConfig();
		vector<pair<string, int>> items;
		switch (g)
		{
		case GCoin:
			items.assign(cfg.coins.begin(), cfg.coins.end());
			break;
		case GAI:
			if (page != PPlayer)
				items = {{"Yes", 1}, {"No", 0}};
			else
				for (int v : cfg.aiDelays)
					items.push_back({std::to_string(v) + "s", v});
			break;
		case GHp:
			if (page != PEnemy)
				for (int v : cfg.hpValues)
					if (v != 0)
						items.push_back({v < 0 ? std::string(" GodMode ") : " " + modMenuNumber(v) + " ", v});
			if (items.empty())
				items.push_back({page == PEnemy ? " GodMode " : " 100k ", page == PEnemy ? -1 : 100000});
			break;
		case GCD:
			items = {{"Skill1", 0}, {"Skill2", 1}, {"Skill3", 2}, {"Skill4", 3}, {"Skill5", 4}, {"Item1", 5}, {"Item2", 6}, {"Item3", 7}, {"Item4", 8}};
			break;
		case GTd:
			items = {{"nAttack", 0}, {"Skill1", 1}, {"Skill2", 2}, {"Skill3", 3}, {"Skill4", 4}, {"Skill5", 5}};
			break;
		}
		return items;
	}

	// Karakter yang dipilih di kolom ini (halaman Team / Enemy).
	Hero *targetHero(int page, Group g)
	{
		auto list = HudLayer::modHeroes(page == PEnemy);
		if (list.empty())
			return nullptr;
		if (_target[page][g] >= (int)list.size())
			_target[page][g] = 0;
		return list[_target[page][g]];
	}

	bool isValueActive(int page, Group g, int v)
	{
		if (page == PPlayer)
		{
			switch (g)
			{
			case GCoin:
				return false;
			case GAI:
				return HudLayer::s_aiDelay == v;
			case GHp:
				return HudLayer::s_hpChoice == v;
			case GCD:
				return HudLayer::s_noCD[v];
			case GTd:
				return HudLayer::s_trueDmg[v];
			}
			return false;
		}
		auto hero = targetHero(page, g);
		if (!hero)
			return false;
		switch (g)
		{
		case GCoin:
			return false;
		case GAI:
			return (v == 1) != hero->_modAiOff;
		case GHp:
			return hero->_modHpChoice == v;
		case GCD:
			return (hero->_modNoCD & (1 << v)) != 0;
		case GTd:
			return (hero->_modTrueDmg & (1 << v)) != 0;
		}
		return false;
	}

	int valueIndex(int page, Group g, const vector<pair<string, int>> &items)
	{
		int &idx = _val[page][g];
		if (idx < 0 || idx >= (int)items.size())
		{
			idx = 0;
			for (size_t i = 0; i < items.size(); ++i)
				if (isValueActive(page, g, items[i].second))
				{
					idx = (int)i;
					break;
				}
		}
		return idx;
	}

	// Teks di tengah titik pos; diperkecil bila lebih lebar dari maxW.
	CCRect addText(const string &text, const char *font, float size, const ccColor3B &color, const Vec2 &pos, float maxW)
	{
		CCLabelTTF *unused = nullptr;
		auto node = makeText(text.c_str(), font, size, color, unused);
		const Size sz = node->getContentSize();
		const float scale = std::min(1.0f, maxW / sz.width);
		node->setScale(scale);
		node->setPosition(Vec2(pos.x - sz.width * scale / 2, pos.y - sz.height * scale / 2));
		_content->addChild(node);
		return CCRect(pos.x - maxW / 2, pos.y - sz.height / 2 - 3, maxW, sz.height + 6);
	}

	// [<] teks [>] dalam lebar w. step = -1 / +1; onTap boleh kosong.
	void addSelector(const string &text, const ccColor3B &color, const Vec2 &pos, float w, bool arrows,
					 const std::function<void(int)> &onStep, const std::function<void()> &onTap)
	{
		const float textW = arrows ? std::min(w * 0.56f, 64.0f) : w;
		const auto rect = addText(text, kOptionFont, kOptionSize, color, pos, textW);
		if (onTap)
			_hits.push_back({rect, onTap});
		if (!arrows)
			return;
		const float dx = textW / 2 + std::min(w * 0.11f, 14.0f);
		const float h = std::min(kOptionSize + 3, w * 0.18f);
		_hits.push_back({addArrow(modMenuConfig().leftButton.c_str(), "<", Vec2(pos.x - dx, pos.y), h), [onStep]() { onStep(-1); }});
		_hits.push_back({addArrow(modMenuConfig().rightButton.c_str(), ">", Vec2(pos.x + dx, pos.y), h), [onStep]() { onStep(1); }});
	}

	void changePage(int step)
	{
		int page = _page;
		do
			page = (page + step + 3) % 3;
		while (page != PPlayer && HudLayer::modHeroes(page == PEnemy).empty());
		_page = page;
		rebuild();
	}

	void addValueSelector(Group g, const Vec2 &pos, float w)
	{
		const int page = _page;
		const auto items = valueItems(page, g);
		const int n = (int)items.size();
		const int idx = valueIndex(page, g, items);
		const int value = items[idx].second;
		const bool yesNo = g == GAI && page != PPlayer;
		const bool lit = yesNo || _flash == g || isValueActive(page, g, value);

		auto onStep = [this, page, g, n](int step) {
			_val[page][g] = (_val[page][g] + step + n) % n;
			const int v = valueItems(page, g)[_val[page][g]].second;
			if (g == GAI && page != PPlayer)
			{
				if (auto hero = targetHero(page, g))
					hero->_modAiOff = v == 0;
			}
			else if (g == GAI && HudLayer::s_aiDelay >= 0) // fitur menyala: nilai baru langsung dipakai
				HudLayer::applyAIDelay(v);
			else if (g == GHp && page == PPlayer && HudLayer::s_hpChoice != 0)
				HudLayer::applyHp(v);
			else if (g == GHp && page != PPlayer)
			{
				auto hero = targetHero(page, g);
				if (hero && hero->_modHpChoice != 0)
					HudLayer::applyHeroHp(hero, v);
			}
			rebuild();
		};
		auto onTap = [this, page, g, value, yesNo, onStep]() {
			if (yesNo)
			{
				onStep(1); // Yes <-> No
				return;
			}
			const bool active = isValueActive(page, g, value);
			auto hero = page == PPlayer ? nullptr : targetHero(page, g);
			switch (g)
			{
			case GCoin:
				if (page == PPlayer)
					HudLayer::addCoins((uint32_t)value);
				else if (hero)
					hero->addCoin((uint32_t)value);
				flash(g);
				return;
			case GAI:
				HudLayer::applyAIDelay(active ? -1 : value);
				break;
			case GHp:
				if (page == PPlayer)
					HudLayer::applyHp(active ? 0 : value);
				else if (hero)
					HudLayer::applyHeroHp(hero, active ? 0 : value);
				break;
			case GCD:
				if (page == PPlayer)
					HudLayer::applyNoCD(value, !active);
				else if (hero)
					hero->_modNoCD ^= (1 << value);
				break;
			case GTd:
				if (page == PPlayer)
					HudLayer::s_trueDmg[value] = !active;
				else if (hero)
					hero->_modTrueDmg ^= (1 << value);
				break;
			}
			rebuild();
		};
		const bool arrows = n > 1;
		addSelector(items[idx].first, lit ? kOnColor() : kOffColor(), pos, w, arrows, onStep, onTap);
	}

	void rebuild()
	{
		_content->removeAllChildren();
		_hits.clear();

		// Font: kalau file font tidak ada, pakai font cadangan.
		if (!FileUtils::sharedFileUtils()->isFileExist(kOptionFont))
			kOptionFont = kFallbackFont;
		if (!FileUtils::sharedFileUtils()->isFileExist(kHeaderFont))
			kHeaderFont = kFallbackFont;

		const auto &cfg = modMenuConfig();
		const Size panel = _panelRect.size;
		const float left = _panelRect.getMinX() + panel.width * kPaperLeft;
		const float innerW = panel.width * (kPaperRight - kPaperLeft);
		const float midX = left + innerW / 2;
		auto rowY = [this, &panel](float frac) { return _panelRect.getMaxY() - panel.height * frac; };

		const string pageName = _page == PPlayer ? cfg.titlePlayer : _page == PTeam ? cfg.titleTeam : cfg.titleEnemy;
		addSelector(pageName, kHeaderColor(), Vec2(midX, rowY(0.20f)), innerW * 0.6f, true,
					[this](int step) { changePage(step); }, nullptr);

		if (_page == PPlayer)
		{
			const string titles[] = {cfg.titleCoins, cfg.titleAI, cfg.titleHp, cfg.titleCD, cfg.titleTd};
			const float titleW = innerW * 0.36f;
			for (int i = 0; i < 5; ++i)
			{
				const float y = rowY(0.33f + 0.112f * i);
				addText(" " + titles[i] + " ", kHeaderFont, kHeaderSize, kHeaderColor(), Vec2(left + titleW / 2, y), titleW);
				addValueSelector((Group)i, Vec2(left + titleW + (innerW - titleW) / 2, y), innerW - titleW);
			}
			return;
		}

		// Halaman Team / Enemy: satu pilihan karakter di atas, lalu label di kiri dan nilai di kanan.
		const int page = _page;
		const int count = (int)HudLayer::modHeroes(page == PEnemy).size();
		if (!targetHero(page, GCoin))
			return;

		const string side = page == PTeam ? cfg.titleTeam : cfg.titleEnemy;
		const int current = _target[page][GCoin];
		addSelector(side + std::to_string(current + 1), kOnColor(), Vec2(midX, rowY(0.29f)), innerW * 0.6f, count > 1, [this, page, count](int step) {
			const int next = (_target[page][GCoin] + step + count) % count;
			for (int g = 0; g <= GTd; ++g)
			{
				_target[page][g] = next; // semua baris mengatur karakter yang sama
				_val[page][g] = -1;
			}
			rebuild(); },
					nullptr);

		vector<pair<string, Group>> rows;
		if (page == PTeam)
			rows = {{cfg.titleCoinsTeam, GCoin}, {cfg.titleAITeam, GAI}, {cfg.titleHpTeam, GHp}, {cfg.titleCDTeam, GCD}, {cfg.titleTdTeam, GTd}};
		else
			rows = {{cfg.titleAIEnemy, GAI}, {cfg.titleHpEnemy, GHp}, {cfg.titleTdEnemy, GTd}};

		const float titleW = innerW * 0.36f;
		for (size_t i = 0; i < rows.size(); ++i)
		{
			const float y = rowY(0.38f + 0.095f * i);
			addText(" " + rows[i].first + " ", kHeaderFont, kHeaderSize, kHeaderColor(), Vec2(left + titleW / 2, y), titleW);
			addValueSelector(rows[i].second, Vec2(left + titleW + (innerW - titleW) / 2, y), innerW - titleW);
		}
	}

	// Teks Coins putih sebentar.
	void flash(Group g)
	{
		_flash = g;
		rebuild();
		stopActionByTag(kFlashTag);
		auto seq = Sequence::create(DelayTime::create(kFlashTime), CallFunc::create([this]() {
										_flash = -1;
										rebuild(); }),
									nullptr);
		seq->setTag(kFlashTag);
		runAction(seq);
	}

	// Teks dengan outline hitam 8 arah. Node dikembalikan dengan contentSize = ukuran teks;
	// posisi node = pojok kiri-bawah.
	Node *makeText(const char *text, const char *font, float size, const ccColor3B &color, CCLabelTTF *&outLabel, vector<CCLabelTTF *> *all = nullptr)
	{
		auto probe = CCLabelTTF::create(text, font, size);
		const Size sz(probe->getContentSize().width + 4, probe->getContentSize().height + 4);

		auto node = Node::create();
		node->setContentSize(sz);

		static const int kOff[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, 1}, {1, -1}, {-1, -1}};
		for (auto &o : kOff)
		{
			auto stroke = CCLabelTTF::create(text, font, size);
			stroke->setColor(ccc3(0, 0, 0));
			stroke->setPosition(Vec2(sz.width / 2 + o[0], sz.height / 2 + o[1]));
			node->addChild(stroke);
			if (all)
				all->push_back(stroke);
		}
		outLabel = CCLabelTTF::create(text, font, size);
		outLabel->setPosition(Vec2(sz.width / 2, sz.height / 2));
		outLabel->setColor(color);
		node->addChild(outLabel);
		if (all)
			all->push_back(outLabel);
		return node;
	}

	// Pasang tombol panah di posisi pos (pusat). Kalau gambar tidak ada, pakai teks. Return area sentuh.
	CCRect addArrow(const char *path, const char *fallback, const Vec2 &pos, float targetH)
	{
		Node *node = nullptr;
		float w = targetH;
		const float h = targetH;
		if (FileUtils::sharedFileUtils()->isFileExist(path))
		{
			if (auto spr = Sprite::create(path))
			{
				const float scale = targetH / spr->getContentSize().height;
				spr->setScale(scale);
				w = spr->getContentSize().width * scale;
				node = spr;
			}
		}
		if (!node)
		{
			CCLOGERROR("%s not found, using text button", path);
			auto label = CCLabelTTF::create(fallback, kFallbackFont, targetH);
			label->setColor(kHeaderColor());
			node = label;
		}
		node->setPosition(pos);
		_content->addChild(node);
		const float pad = 6.0f; // area sentuh sedikit lebih besar dari gambarnya
		return CCRect(pos.x - w / 2 - pad, pos.y - h / 2 - pad, w + pad * 2, h + pad * 2);
	}
};
