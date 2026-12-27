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
	std::string titleCoins = "Coins", titleAI = "AI Player", titleHp = "HP", titleCD = "Cooldown";
	std::string titleAITeam = "AI Team", titleAIEnemy = "AI Enemy";
	std::string titleCoinsTeam = "Coins Team", titleHpTeam = "HP Team", titleCDTeam = "Cooldown Team";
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
		readStr("titleHp", c.titleHp);
		lua_getfield(L, t, "hpLock");
		if (lua_isboolean(L, -1))
			c.hpLock = lua_toboolean(L, -1) != 0;
		lua_pop(L, 1);
		readStr("titleCD", c.titleCD);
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
//     Judul      [<]   nilai   [>]
//
//  - Coins    : tap nilai -> coin pemain DITAMBAH sebesar nilai (teks berkedip putih sebentar, lalu kembali abu-abu).
//  - AI Mode  : tap nilai -> aktif/nonaktif (putih = aktif, abu-abu = nonaktif).
//  - HP       : tap nilai -> HP pemain jadi sebesar nilai (putih = aktif), tap lagi -> normal.
//               hpLock di ModMenu.lua: true = HP tidak berkurang.
//  - Cooldown : tap nilai -> tombol skill/item yang dipilih jadi tanpa cooldown (putih = aktif).
//  - Judul    : tap untuk ganti mode: pemain -> Team (AI juga -> Enemy) -> pemain.
//               AI Team / Enemy: panah pilih karakter, tap = hidup (putih) / mati (abu-abu).
//               Mode yang tidak punya karakter (mis. Team di 1v1) dilewati.
//  - Panah    : ganti nilai (loop). Kalau fitur sedang aktif, nilai baru langsung dipakai.
// Header-only supaya tidak perlu mengubah file build.
class ModeMenuLayer : public Layer
{
public:
	enum Group
	{
		GCoin = 0,
		GAI,
		GHp,
		GCD
	};

	// Satu baris selector:  [left_btn]  teks nilai  [right_btn]
	struct Sel
	{
		Group group;
		int mode = 0; // 0 = pemain, 1 = Team, 2 = Enemy (hanya AI)
		Node *title = nullptr;
		CCRect titleRect;
		vector<CCLabelTTF *> titleLabels;
		vector<pair<string, int>> baseItems; // pilihan mode pemain
		vector<pair<string, int>> items; // coin: nilai preset, ai: detik, godmode: 0 = Tidak / 1 = Ya, cd: indeks tombol (0-8)
		int idx = 0;
		vector<CCLabelTTF *> labels;		  // 8 bayangan hitam + 1 teks utama (yang terakhir)
		CCRect leftRect, rightRect, textRect; // area sentuh (koordinat layer)
		int value() const { return items[idx].second; }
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
		buildRows();
		refresh();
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

		for (size_t i = 0; i < _sels.size(); ++i)
		{
			auto &sel = _sels[i];
			if (sel.titleRect.containsPoint(p))
			{
				playSelectSound();
				nextMode(sel);
				refresh();
				return;
			}
			const int n = (int)sel.items.size();

			int step = 0;
			if (sel.rightRect.containsPoint(p))
				step = 1;
			else if (sel.leftRect.containsPoint(p))
				step = n - 1; // mundur satu, loop

			if (step)
			{
				playSelectSound();
				sel.idx = (sel.idx + step) % n;
				setSelText(sel);
				onChangeValue(sel);
				refresh();
				return;
			}

			if (sel.textRect.containsPoint(p))
			{
				playSelectSound();
				onToggle(sel);
				refresh();
				if (sel.group == GCoin)
					flash(i); // Coins bukan toggle: tampilkan "tertekan" sebentar saja
				return;
			}
		}

		if (!_panelRect.containsPoint(p))
			close();
	}

private:
	// ---------------------------------------------------------------- tampilan ----
	// Area "kertas" pada ModeMenu_bg.png (pecahan dari ukuran panel; ubah di sini kalau gambarnya diganti).
	static constexpr float kPaperLeft = 0.16f;	 // batas kiri isi (menghindari hiasan ombak di kiri-bawah)
	static constexpr float kPaperRight = 0.86f;	 // batas kanan isi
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
	vector<Sel> _sels;
	vector<string> _titles; // judul dasar tiap baris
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

	void buildRows()
	{
		struct Row
		{
			const char *title;
			Group group;
			vector<pair<string, int>> items;
		};
		const vector<pair<string, int>> kCoinHp(modMenuConfig().coins.begin(), modMenuConfig().coins.end());
		vector<pair<string, int>> kAI;
		for (int v : modMenuConfig().aiDelays)
			kAI.push_back({std::to_string(v) + "s", v});
		// spasi di kiri-kanan supaya huruf tepi tidak terpotong
		const std::string titleCoinsTitle = " " + modMenuConfig().titleCoins + " ";
		const std::string titleAITitle = " " + modMenuConfig().titleAI + " ";
		const std::string titleHpTitle = " " + modMenuConfig().titleHp + " ";
		const std::string titleCDTitle = " " + modMenuConfig().titleCD + " ";
		vector<pair<string, int>> kHp;
		for (int v : modMenuConfig().hpValues)
			if (v != 0)
				kHp.push_back({v < 0 ? std::string(" GodMode ") : " " + modMenuNumber(v) + " ", v});
		if (kHp.empty())
			kHp.push_back({" 100k ", 100000});
		const vector<Row> rows = {
			{titleCoinsTitle.c_str(), GCoin, kCoinHp},
			{titleAITitle.c_str(), GAI, kAI},
			{titleHpTitle.c_str(), GHp, kHp},
			{titleCDTitle.c_str(), GCD, {{"Skill1", 0}, {"Skill2", 1}, {"Skill3", 2}, {"Skill4", 3}, {"Skill5", 4}, {"Item1", 5}, {"Item2", 6}, {"Item3", 7}, {"Item4", 8}}},
		};

		// Font nilai: kalau file font tidak ada, pakai font cadangan.
		if (!FileUtils::sharedFileUtils()->isFileExist(kOptionFont))
			kOptionFont = kFallbackFont;
		if (!FileUtils::sharedFileUtils()->isFileExist(kHeaderFont))
			kHeaderFont = kFallbackFont;

		const Size panel = _panelRect.size;
		const float left = _panelRect.getMinX() + panel.width * kPaperLeft;
		const float innerW = panel.width * (kPaperRight - kPaperLeft);

		// lebar kolom judul = judul terlebar
		float headerW = 0;
		for (auto &r : rows)
		{
			auto probe = CCLabelTTF::create(r.title, kHeaderFont, kHeaderSize);
			headerW = std::max(headerW, probe->getContentSize().width + 4);
			for (int mode = 0; mode < 3; ++mode)
			{
				if (mode == 2 && r.group != GAI)
					continue;
				auto other = CCLabelTTF::create(titleText(r.group, mode, r.title).c_str(), kHeaderFont, kHeaderSize);
				headerW = std::max(headerW, other->getContentSize().width + 4);
			}
		}

		// kolom kiri = judul (rata kiri), kolom kanan = selector (di tengah sisa lebar)
		const float selW = innerW - headerW - kColumnGap;
		const float selMidX = left + headerW + kColumnGap + selW / 2;

		const int n = (int)rows.size();
		const float step = n > 1 ? panel.height * (kRowsBottom - kRowsTop) / (n - 1) : 0;
		const float top = _panelRect.getMaxY() - panel.height * kRowsTop;

		for (int i = 0; i < n; ++i)
		{
			const float y = top - step * i; // pusat vertikal baris

			// judul
			CCLabelTTF *unused = nullptr;
			Sel sel;
			sel.group = rows[i].group;
			// judul dibuat dengan ukuran kolom penuh supaya seluruh kolom bisa ditekan
			const string titleStr = titleText(rows[i].group, 0, rows[i].title);
			auto title = makeText(titleStr.c_str(), kHeaderFont, kHeaderSize, kHeaderColor(), unused, &sel.titleLabels);
			title->setPosition(Vec2(left, y - title->getContentSize().height / 2));
			addChild(title, 1);
			sel.title = title;
			sel.titleRect = CCRect(left - 4, y - title->getContentSize().height / 2 - 6, headerW + 8, title->getContentSize().height + 12);
			_titles.push_back(rows[i].title);
			sel.baseItems = rows[i].items;
			sel.items = rows[i].items;
			sel.idx = initialIndex(sel);

			// ukuran node nilai mengikuti teks terpanjang supaya selalu rata tengah
			size_t longest = 0;
			for (size_t k = 1; k < sel.items.size(); ++k)
				if (sel.items[k].first.size() > sel.items[longest].first.size())
					longest = k;

			CCLabelTTF *mainLabel = nullptr;
			const string widest = sel.group == GAI ? "Enemy4" : sel.items[longest].first;
			auto node = makeText(widest.c_str(), kOptionFont, kOptionSize, kOffColor(), mainLabel, &sel.labels);
			const Size sz = node->getContentSize();
			node->setPosition(Vec2(selMidX - sz.width / 2, y - sz.height / 2));
			addChild(node, 1);
			setSelText(sel);
			sel.textRect = CCRect(selMidX - sz.width / 2 - 4, y - sz.height / 2 - 4, sz.width + 8, sz.height + 8);

			// tombol kiri / kanan (Img/left_btn.png & Img/right_btn.png), tinggi = tinggi teks nilai
			const float arrowX = selW * kArrowSpread;
			sel.leftRect = addArrow(modMenuConfig().leftButton.c_str(), "<", Vec2(selMidX - arrowX, y), sz.height);
			sel.rightRect = addArrow(modMenuConfig().rightButton.c_str(), ">", Vec2(selMidX + arrowX, y), sz.height);
			_sels.push_back(sel);
		}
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
		addChild(node, 1);
		const float pad = 6.0f; // area sentuh sedikit lebih besar dari gambarnya
		return CCRect(pos.x - w / 2 - pad, pos.y - h / 2 - pad, w + pad * 2, h + pad * 2);
	}

	// ---------------------------------------------------------------- mode judul ----
	// spasi di kiri-kanan supaya huruf tepi tidak terpotong
	static string titleText(Group g, int mode, const char *base)
	{
		const auto &c = modMenuConfig();
		if (g == GAI)
			return " " + (mode == 0 ? c.titleAI : mode == 1 ? c.titleAITeam : c.titleAIEnemy) + " ";
		if (mode == 0)
			return base;
		return " " + (g == GCoin ? c.titleCoinsTeam : g == GHp ? c.titleHpTeam : c.titleCDTeam) + " ";
	}

	void nextMode(Sel &s)
	{
		const size_t row = &s - &_sels[0];
		const int count = s.group == GAI ? 3 : 2;
		int mode = s.mode;
		do
			mode = (mode + 1) % count;
		while (mode != 0 && HudLayer::modHeroes(mode == 2).empty());
		s.mode = mode;

		if (s.group == GAI && mode != 0)
		{
			s.items.clear();
			const int n = (int)HudLayer::modHeroes(mode == 2).size();
			for (int k = 0; k < n; ++k)
				s.items.push_back({(mode == 2 ? "Enemy" : "Team") + std::to_string(k + 1), k});
		}
		else
			s.items = s.baseItems;
		s.idx = initialIndex(s);
		setSelText(s);
		const string t = titleText(s.group, mode, _titles[row].c_str());
		for (auto l : s.titleLabels)
			l->setString(t.c_str());
		// teks tetap rata kiri walau panjangnya berubah
		const float shift = (s.titleLabels.back()->getContentSize().width + 4 - s.title->getContentSize().width) / 2;
		for (auto l : s.titleLabels)
			l->setPositionX(l->getPositionX() + shift);
		s.title->setContentSize(Size(s.title->getContentSize().width + shift * 2, s.title->getContentSize().height));
	}

	// ---------------------------------------------------------------- status & aksi ----
	// Nilai awal selector: ikut nilai fitur yang sedang aktif kalau ada.
	int initialIndex(const Sel &s)
	{
		if (s.group == GAI && s.mode != 0)
			return 0;
		for (size_t i = 0; i < s.items.size(); ++i)
			if (isValueActive(s.group, s.mode, s.items[i].second))
				return (int)i;
		return 0;
	}

	// Apakah nilai v pada grup ini sedang aktif. Coins tidak punya status aktif (hanya menambah).
	bool isValueActive(Group g, int mode, int v)
	{
		if (mode != 0)
		{
			if (g == GHp)
				return HudLayer::s_teamHpChoice == v;
			if (g == GCD)
				return HudLayer::s_teamNoCD[v];
			if (g == GAI)
			{
				auto list = HudLayer::modHeroes(mode == 2);
				return v < (int)list.size() && !list[v]->_modAiOff;
			}
			return false;
		}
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
		}
		return false;
	}

	bool isActive(const Sel &s) { return isValueActive(s.group, s.mode, s.value()); }

	// Apakah fitur grup ini sedang menyala (nilai apa pun).
	bool isGroupOn(const Sel &s)
	{
		if (s.mode != 0) // AI Team/Enemy: panah hanya memilih karakter
			return s.group == GHp && HudLayer::s_teamHpChoice != 0;
		switch (s.group)
		{
		case GAI:
			return HudLayer::s_aiDelay >= 0;
		case GHp:
			return HudLayer::s_hpChoice != 0;
		default:
			return false; // Coins: aksi sekali tekan; Cooldown: panah hanya memilih tombol
		}
	}

	void setSelText(Sel &s)
	{
		for (auto l : s.labels)
			l->setString(s.items[s.idx].first.c_str());
	}

	// Panah ditekan: kalau fitur sedang menyala, nilai baru langsung dipakai.
	// HP menyala: nilai baru langsung dipakai.
	void onChangeValue(const Sel &s)
	{
		if (!isGroupOn(s))
			return;
		switch (s.group)
		{
		case GAI:
			HudLayer::applyAIDelay(s.value());
			break;
		case GHp:
			if (s.mode != 0)
				HudLayer::applyTeamHp(s.value());
			else
				HudLayer::applyHp(s.value());
			break;
		default:
			break;
		}
	}

	// Teks nilai ditekan.
	void onToggle(const Sel &s)
	{
		const bool active = isActive(s);
		if (s.mode != 0)
		{
			switch (s.group)
			{
			case GCoin:
				HudLayer::addTeamCoins((uint32_t)s.value());
				break;
			case GAI:
			{
				auto list = HudLayer::modHeroes(s.mode == 2);
				if (s.value() < (int)list.size())
					list[s.value()]->_modAiOff = active;
				break;
			}
			case GHp:
				HudLayer::applyTeamHp(active ? 0 : s.value());
				break;
			case GCD:
				HudLayer::applyTeamNoCD(s.value(), !active);
				break;
			}
			return;
		}
		switch (s.group)
		{
		case GCoin:
			HudLayer::addCoins((uint32_t)s.value()); // tambah, bukan set
			break;
		case GAI:
			HudLayer::applyAIDelay(active ? -1 : s.value());
			break;
		case GHp:
			HudLayer::applyHp(active ? 0 : s.value());
			break;
		case GCD:
			HudLayer::applyNoCD(s.value(), !active);
			break;
		}
	}

	void refresh()
	{
		for (auto &s : _sels)
			s.labels.back()->setColor(isActive(s) ? kOnColor() : kOffColor());
	}

	// Teks baris idx jadi putih sebentar, lalu kembali ke warna normal (dipakai Coins).
	void flash(size_t idx)
	{
		_sels[idx].labels.back()->setColor(kOnColor());
		stopActionByTag(kFlashTag);
		auto seq = Sequence::create(DelayTime::create(kFlashTime), CallFunc::create([this]() { refresh(); }), nullptr);
		seq->setTag(kFlashTag);
		runAction(seq);
	}
};
