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
static const char *kGearFont = "Fonts/njNaruto.ttf";
static const float kGearSize = 30.0f;
static const ccColor3B kGearOn = ccc3(255, 255, 255);
static const ccColor3B kGearOff = ccc3(128, 128, 128);

// Tombol toggle bergaya SelectLayer.lua: teks putih (aktif) / abu-abu (nonaktif), outline hitam 8 arah.
// `front` = label depan, dipakai untuk mengganti warna saat ditekan.
static MenuItemSprite *createToggleItem(const char *text, bool enabled, Ref *target, SEL_MenuHandler selector,
										const Vec2 &pos, CCLabelTTF *&front)
{
	auto probe = CCLabelTTF::create(text, kGearFont, kGearSize);
	const Size sz(probe->getContentSize().width + 4, probe->getContentSize().height + 4);

	auto hit = Sprite::create(); // area sentuh kosong seukuran teks
	hit->setContentSize(sz);
	auto item = MenuItemSprite::create(hit, nullptr, nullptr, target, selector);
	item->setAnchorPoint(Vec2(0, 0));
	item->setPosition(pos);

	static const int kOff[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, 1}, {1, -1}, {-1, -1}};
	for (auto &o : kOff)
	{
		auto stroke = CCLabelTTF::create(text, kGearFont, kGearSize);
		stroke->setColor(ccc3(0, 0, 0));
		stroke->setAnchorPoint(Vec2(0.5f, 0.5f));
		stroke->setPosition(Vec2(sz.width / 2 + o[0], sz.height / 2 + o[1]));
		item->addChild(stroke);
	}
	front = CCLabelTTF::create(text, kGearFont, kGearSize);
	front->setAnchorPoint(Vec2(0.5f, 0.5f));
	front->setPosition(Vec2(sz.width / 2, sz.height / 2));
	front->setColor(enabled ? kGearOn : kGearOff);
	item->addChild(front);
	return item;
}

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

	// tombol "Gear" dan "Gard" (kiri bawah, di atas label mode): putih = aktif, abu-abu = nonaktif
	{
		const float toggleY = 38;
		auto gearItem = createToggleItem("Gear", s_gearEnabled, this, menu_selector(GameModeLayer::toggleGear),
										 Vec2(40, toggleY), gearLabel);
		auto guardItem = createToggleItem("Gard", s_guardEnabled, this, menu_selector(GameModeLayer::toggleGuardian),
										  Vec2(gearItem->getPositionX() + gearItem->getContentSize().width + 25, toggleY), guardLabel);

		Menu *toggle_menu = Menu::create(gearItem, guardItem, nullptr);
		toggle_menu->setAnchorPoint(Vec2(0, 0));
		toggle_menu->setPosition(Vec2(0, 0));
		addChild(toggle_menu, 6);
	}

	// init return button
	auto return_img = MenuItemSprite::create(Sprite::create("UI/return_btn.png"), nullptr, nullptr, this, menu_selector(GameModeLayer::backToMenu));
	Menu *return_btn = Menu::create(return_img, nullptr);
	return_btn->setAnchorPoint(Vec2(1, 0.5f));
	return_btn->setPosition(winSize.width - 38, 65);
	addChild(return_btn, 5);

	return Layer::init();
}

void GameModeLayer::toggleGear(Ref *sender)
{
	s_gearEnabled = !s_gearEnabled;
	if (gearLabel)
		gearLabel->setColor(s_gearEnabled ? kGearOn : kGearOff);
}

void GameModeLayer::toggleGuardian(Ref *sender)
{
	s_guardEnabled = !s_guardEnabled;
	if (guardLabel)
		guardLabel->setColor(s_guardEnabled ? kGearOn : kGearOff);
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

		s_GameMode = mode;
		bool customSelect = false;
		if (Cheats < kMaxCheats && (mode == GameMode::FourVsFour || mode == GameMode::HardCore_4Vs4))
		{
			customSelect = false;
		}
		else if (mode != GameMode::RandomDeathmatch && mode != GameMode::Clone)
		{
			customSelect = Cheats >= kMaxCheats;
		}

		// Dari tombol Yes di kotak HardCore (StartMenu): aktifkan pilih tim
		if (enableCustomSelect && mode != GameMode::RandomDeathmatch)
		{
			customSelect = true;
		}
		enableCustomSelect = false; // sekali pakai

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
		// Pilihan tombol Gear dan Gard menimpa nilai bawaan mode
		handler->setEnableGear(s_gearEnabled);
		handler->setEnableGuardian(s_guardEnabled);
	}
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