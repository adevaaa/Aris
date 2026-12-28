#include "StartMenu.h"
#include "UI/GameModeLayer.h"
#include "UI/ModeMenuButton.hpp"
#include "Constants/UiFlowKeys.hpp"

// Flag dari StartMenu.cpp (tombol Yes di kotak HardCore)
extern bool enableCustomSelect;

extern const GameData kDefaultGameData;

// Pilihan Gear (true = gear aktif). static: tetap tersimpan selama aplikasi hidup,
// jadi tidak reset saat layar mode dibuka lagi.
static bool s_gearEnabled = true;
static bool s_guardEnabled = true; // Guardian (Juubi), default aktif seperti perilaku sebelumnya

// Gaya teks sama dengan SelectLayer.lua: font njNaruto, putih, outline hitam (8 arah).
static const char *kOptFont = "Fonts/njNaruto.ttf";
static const float kOptSize = 20.0f;
static const ccColor3B kOptOn = ccc3(255, 255, 255);
static const ccColor3B kOptOff = ccc3(128, 128, 128);

static const char *kKeyGear = "optGear";
static const char *kKeyGuardian = "optGuardian";

static CCLabelTTF *addOutlinedText(Node *parent, const char *text, const Vec2 &pos)
{
	static const int kDir[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, 1}, {1, -1}, {-1, -1}};
	for (auto &d : kDir)
	{
		auto stroke = CCLabelTTF::create(text, kOptFont, kOptSize);
		stroke->setColor(ccc3(0, 0, 0));
		stroke->setPosition(Vec2(pos.x + d[0], pos.y + d[1]));
		parent->addChild(stroke, 1);
	}
	auto front = CCLabelTTF::create(text, kOptFont, kOptSize);
	front->setPosition(pos);
	parent->addChild(front, 2);
	return front;
}

// Kotak Options (gaya Mod Menu): latar confirm_bg.png, ditutup dengan close_btn.png
// atau dengan menekan di luar kotak. Semua sentuhan ditelan selama terbuka.
class OptionsPopup : public Layer
{
public:
	CREATE_FUNC(OptionsPopup);

	bool init()
	{
		if (!Layer::init())
			return false;

		addChild(LayerColor::create(ccc4(0, 0, 0, 120), winSize.width, winSize.height), 0);

		const Vec2 center(winSize.width / 2, winSize.height / 2);
		auto bg = Sprite::createWithSpriteFrameName("confirm_bg.png");
		bg->setPosition(center);
		addChild(bg, 0);

		const Size panel = bg->getContentSize();
		_panelRect = CCRect(center.x - panel.width / 2, center.y - panel.height / 2, panel.width, panel.height);

		addRow(0, "Guardian", s_guardEnabled, center.y + 18);
		addRow(1, "Gears", s_gearEnabled, center.y - 18);
		buildCloseButton();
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

	bool ccTouchBegan(Touch *touch, Event *event) { return true; }

	void ccTouchEnded(Touch *touch, Event *event)
	{
		const Vec2 p = convertTouchToNodeSpace(touch);

		if (_closeRect.containsPoint(p) || !_panelRect.containsPoint(p))
		{
			SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/cancel.ogg");
			removeFromParentAndCleanup(true);
			return;
		}

		for (int i = 0; i < 2; i++)
		{
			if (!_rowRect[i].containsPoint(p))
				continue;

			bool &value = i == 0 ? s_guardEnabled : s_gearEnabled;
			value = !value;
			UserDefault::sharedUserDefault()->setBoolForKey(i == 0 ? kKeyGuardian : kKeyGear, value);
			UserDefault::sharedUserDefault()->flush();
			showValue(i, value);
			SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/select.ogg");
			return;
		}
	}

private:
	void addRow(int i, const char *title, bool enabled, float y)
	{
		const float cx = winSize.width / 2;
		addOutlinedText(this, title, Vec2(cx - 30, y));

		_value[i] = Node::create();
		_value[i]->setPosition(Vec2(cx + 56, y));
		addChild(_value[i], 2);
		showValue(i, enabled);

		_rowRect[i] = CCRect(cx + 25, y - 17, 70, 34);
	}

	void showValue(int i, bool enabled)
	{
		_value[i]->removeAllChildren();
		addOutlinedText(_value[i], enabled ? "On" : "Off", Vec2(0, 0))->setColor(enabled ? kOptOn : kOptOff);
	}

	void buildCloseButton()
	{
		const float size = 26.0f;
		const Vec2 pos(_panelRect.getMaxX() - size / 2 - 4, _panelRect.getMaxY() - size / 2 - 4);
		const char *paths[] = {"Img/ModMenu/close_btn.png", "Img/Close_btn.png", "Img/close_btn.png"};

		Sprite *close = nullptr;
		for (auto path : paths)
		{
			if (FileUtils::sharedFileUtils()->isFileExist(path))
			{
				close = Sprite::create(path);
				break;
			}
		}
		if (!close)
			close = Sprite::createWithSpriteFrameName("close_btn1.png");
		if (close)
		{
			close->setScale(size / close->getContentSize().height);
			close->setPosition(pos);
			addChild(close, 3);
		}
		_closeRect = CCRect(pos.x - size / 2 - 6, pos.y - size / 2 - 6, size + 12, size + 12);
	}

	CCRect _panelRect;
	CCRect _closeRect;
	CCRect _rowRect[2];
	Node *_value[2] = {nullptr, nullptr};
};

// const GameModeData &GameModeData::from(const char *path)
// {
//     GameModeData data = {}
//     return data;
// }

bool GameModeLayer::init()
{
	auto bgSprite = Sprite::create("red_bg.png");
	FULL_SCREEN_SPRITE(bgSprite);
	bgSprite->setAnchorPoint(Vec2(0, 0));
	bgSprite->setPosition(Vec2(0, 0));
	addChild(bgSprite, -100);

	// menu bars
	auto menu_bar_b = Sprite::create("menu_bar2.png");
	menu_bar_b->setAnchorPoint(Vec2(0, 0));
	FULL_SCREEN_SPRITE(menu_bar_b);
	addChild(menu_bar_b, 2);

	auto menu_bar_t = Sprite::create("menu_bar3.png");
	menu_bar_t->setAnchorPoint(Vec2(0, 0));
	menu_bar_t->setPosition(Vec2(0, winSize.height - menu_bar_t->getContentSize().height));
	FULL_SCREEN_SPRITE(menu_bar_t);
	addChild(menu_bar_t, 2);

	auto modemenu_title = Sprite::createWithSpriteFrameName("startmenu_title.png");
	modemenu_title->setAnchorPoint(Vec2(0, 0));
	modemenu_title->setPosition(Vec2(2, winSize.height - modemenu_title->getContentSize().height - 2));
	addChild(modemenu_title, 3);

	initModeData();

	// init menus
	// const int padding = -10;
	// const int width = 100;
	const int offset = (winSize.width - 460) / 2 + 100 / 2;
	const float posY = (winSize.height / 2) + 30;
	for (int i = 0; i < 3; i++)
	{
		auto mode_btn = ModeMenuButton::create(format("GameMode/{}.png", i + 1));
		mode_btn->mode = (GameMode)i;
		mode_btn->setDelegate(this);
		mode_btn->setPositionX(offset);
		mode_btn->setPositionY((posY + 55 + 7.5f) - i * (55 + 7.5f));
		menuButtons[i] = mode_btn;
		addChild(mode_btn);
	}
	for (int i = 3; i < 6; i++)
	{
		auto mode_btn = ModeMenuButton::create(format("GameMode/{}.png", i + 1));
		mode_btn->mode = (GameMode)i;
		mode_btn->setDelegate(this);
		mode_btn->setPositionX(offset + 10 + (i - 2) * (80 + 5));
		mode_btn->setPositionY(posY);
		menuButtons[i] = mode_btn;
		addChild(mode_btn);
		// init animation
		// auto delay = DelayTime::create(i * 0.3f);
		// auto move = MoveTo::create(0.5f, Vec2((i - 1) * (width + padding) + offset, posY + 30));
		// auto action = Sequence::createWithTwoActions(delay, move);
		// mode_btn->runAction(action);
	}
	for (size_t i = 6; i < GameMode::__Internal_Max_Length; i++)
	{
		auto mode_btn = ModeMenuButton::create(format("GameMode/{}.png", i + 1));
		mode_btn->mode = (GameMode)i;
		mode_btn->setDelegate(this);
		mode_btn->setPositionX(offset + 20 + (80 + 5) * 4);
		mode_btn->setPositionY((posY + 47) - (i - 6) * (86 + 8.0f));
		menuButtons[i] = mode_btn;
		addChild(mode_btn);
	}

	for (size_t i = 0; i < menuButtons.size(); i++)
	{
		if (modes[i].isLocked)
		{
			menuButtons.at(i)->useMask2 = modes.at(i).useMask2;
			menuButtons.at(i)->lock();
		}
	}

	menuLabel = CCLabelTTF::create();
	menuLabel->setAnchorPoint(Vec2(0, 0));
	menuLabel->setPosition(Vec2(10, 2));
	addChild(menuLabel, 5);

	// Pilihan Gears & Guardian yang tersimpan
	s_gearEnabled = UserDefault::sharedUserDefault()->getBoolForKey(kKeyGear, true);
	s_guardEnabled = UserDefault::sharedUserDefault()->getBoolForKey(kKeyGuardian, true);

	// init return button
	auto return_sprite = Sprite::create("UI/return_btn.png");
	auto return_img = MenuItemSprite::create(return_sprite, nullptr, nullptr, this, menu_selector(GameModeLayer::backToMenu));
	Menu *return_btn = Menu::create(return_img, nullptr);
	return_btn->setAnchorPoint(Vec2(1, 0.5f));
	return_btn->setPosition(winSize.width - 38, 65);
	addChild(return_btn, 5);

	// tombol Options, tepat di atas Return, lebarnya disamakan
	{
		auto img = Sprite::create("Img/Options.png");
		if (!img) // gambar belum ada: pakai teks supaya tombol tetap bisa ditekan
		{
			img = Sprite::create();
			img->setContentSize(Size(70, 28));
			addOutlinedText(img, "Options", Vec2(35, 14));
		}

		auto options_item = MenuItemSprite::create(img, nullptr, nullptr, this, menu_selector(GameModeLayer::openOptions));
		const Size ret = return_img->getContentSize();
		const float scale = ret.width / options_item->getContentSize().width;
		options_item->setScale(scale);

		Menu *options_btn = Menu::create(options_item, nullptr);
		options_btn->setPosition(return_btn->getPositionX(),
								 return_btn->getPositionY() + (ret.height + options_item->getContentSize().height * scale) / 2 + 6);
		addChild(options_btn, 5);
	}

	return Layer::init();
}

void GameModeLayer::openOptions(Ref *sender)
{
	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/select.ogg");
	addChild(OptionsPopup::create(), 2000); // di atas rantai tombol terkunci (z = 1000)
}

void GameModeLayer::backToMenu(Ref *sender)
{
	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/cancel.ogg");

	auto menuScene = Scene::create();
	auto menuLayer = StartMenu::create();
	menuScene->addChild(menuLayer);
	Director::sharedDirector()->replaceScene(TransitionFade::create(1.0f, menuScene));
}

void GameModeLayer::initModeData()
{
	// init mode text data
	auto lang = Application::sharedApplication()->getCurrentLanguage();
	if (lang == LanguageType::kLanguageChinese)
	{
		modes[GameMode::OneVsOne] = {"1 VS 1", ""};
		modes[GameMode::Classic] = {"3 VS 3", "经典模式"};
		modes[GameMode::FourVsFour] = {"4 VS 4", ""};
		modes[GameMode::HardCore_4Vs4] = {"硬核模式 (4 VS 4)", "禁用装备"};
		modes[GameMode::Boss] = {"Boss模式 (3 VS 1)", ""};
		modes[GameMode::Clone] = {"克隆模式 (3 VS 3)", ""};
		modes[GameMode::Deathmatch] = {"死亡竞赛 (3 VS 3)", ""};
		modes[GameMode::RandomDeathmatch] = {"随机死亡竞赛 (3 VS 3)", ""};
	}
	else // English
	{
		modes[GameMode::OneVsOne] = {"1 VS 1", ""};
		modes[GameMode::Classic] = {"3 VS 3", "Classic Mode"};
		modes[GameMode::FourVsFour] = {"4 VS 4", ""};
		modes[GameMode::HardCore_4Vs4] = {"HardCore (4 VS 4)", "Disabled gear"};
		modes[GameMode::Boss] = {"Boss (3 VS 3)", ""};
		modes[GameMode::Clone] = {"Clone (3 VS 3)", ""};
		modes[GameMode::Deathmatch] = {"Deathmatch (3 VS 3)", ""};
		modes[GameMode::RandomDeathmatch] = {"Random Deathmatch (3 VS 3)", ""};
	}

	// init in developtment game modes
	modes[GameMode::Boss].isLocked = true;
	modes[GameMode::Deathmatch].isLocked = true;
	modes[GameMode::Deathmatch].useMask2 = true;

	// init mode handlers
	for (size_t i = 0; i < GameMode::__Internal_Max_Length; i++)
	{
		auto &data = modes.at(i);
		if (data.isLocked)
			data.description += " (In developtment)";
		// data.handler = s_ModeHandlers[i];
	}
}

bool GameModeLayer::pushMode(const GameModeData &data)
{
	return true;
}

void GameModeLayer::removeMode(const GameModeData &data)
{
}

void GameModeLayer::selectMode(GameMode mode)
{
	auto data = modes[(size_t)mode];
	string label = data.title;
	if (data.description.size() > 0)
	{
		label += " | ";
		label += data.description;
	}
	menuLabel->setString(label.c_str());

	if (setSelect(mode))
	{
		for (size_t i = 0; i < modes.size(); i++)
			modes.at(i).isLocked = true;
		CCLOG("Selected %s mode", data.title.c_str());

		const bool customSelect = prepareMode(mode);

		// call lua global function StartMenu.enterSelectLayer
		auto pStack = get_luastack;
		auto state = pStack->getLuaState();
		lua_getglobal(state, UiFlowKeys::kEnterSelectLayer);
		pStack->pushInt(mode);
		pStack->pushBoolean(customSelect);
		pStack->executeFunction(2);

		auto handler = getGameModeHandler();
		handler->setOldCheats(Cheats);
		handler->init();
		// Pilihan di Options menimpa nilai bawaan mode
		handler->setEnableGear(s_gearEnabled, s_gearEnabled);
		handler->setEnableGuardian(s_guardEnabled, s_guardEnabled);
	}
}

// Bagian game yang sama untuk layar C++ maupun GameModeLayer.lua
bool GameModeLayer::prepareMode(GameMode mode)
{
	s_GameMode = mode;
	bool customSelect = false;
	if (Cheats < kMaxCheats && (mode == GameMode::FourVsFour || mode == GameMode::HardCore_4Vs4))
		customSelect = false;
	else if (mode != GameMode::RandomDeathmatch && mode != GameMode::Clone)
		customSelect = Cheats >= kMaxCheats;

	// Dari tombol Yes di kotak HardCore (StartMenu): aktifkan pilih tim
	if (enableCustomSelect && mode != GameMode::RandomDeathmatch)
		customSelect = true;
	enableCustomSelect = false; // sekali pakai
	return customSelect;
}

int GameModeLayer::luaPrepare(lua_State *L)
{
	const int mode = (int)luaL_checkinteger(L, 1);
	luaL_argcheck(L, mode >= 0 && mode < (int)GameMode::__Internal_Max_Length, 1, "mode tidak dikenal");
	lua_pushboolean(L, prepareMode((GameMode)mode));
	return 1;
}

int GameModeLayer::luaApply(lua_State *L)
{
	auto handler = getGameModeHandler();
	handler->setOldCheats(Cheats);
	handler->init();
	// (gear tim, guardian tim, gear musuh, guardian musuh)
	handler->setEnableGear(lua_toboolean(L, 1) != 0, lua_toboolean(L, 3) != 0);
	handler->setEnableGuardian(lua_toboolean(L, 2) != 0, lua_toboolean(L, 4) != 0);
	return 0;
}

void GameModeLayer::registerLua(lua_State *L)
{
	lua_register(L, "gameModePrepare", luaPrepare);
	lua_register(L, "gameModeApply", luaApply);
}

bool GameModeLayer::setSelect(GameMode mode)
{
	auto &data = modes.at(mode);
	if (!data.isLocked && data.hasSelected)
		return true;

	for (size_t i = 0; i < modes.size(); i++)
		modes.at(i).hasSelected = false;
	data.hasSelected = true;
	return false;
}