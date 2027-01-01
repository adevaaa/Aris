#include "Core/Hero.hpp"
#include "GameLayer.h"
#include "HudLayer.h"
#include "HPBar.h"
#include "MyUtils/CCShake.h"
#include "UI/ModeMenuLayer.hpp"
#include <chrono>
#include "UI/ScoreBoardLayer.hpp"
#include "Systems/AiCompat.hpp"
#include "CCLuaEngine.h"
#include <algorithm>
#include <unordered_map>
#include <vector>
extern "C"
{
#include "lauxlib.h"
#include "lua.h"
}

MiniIcon::MiniIcon()
{
}

MiniIcon::~MiniIcon()
{
	CCNotificationCenter::sharedNotificationCenter()->removeObserver(this, "updateMap");
}

bool MiniIcon::init(const char *szImage, bool isNotification)
{
	RETURN_FALSE_IF(!Sprite::init());

	initWithSpriteFrameName(szImage);

	if (isNotification)
	{
		setAnchorPoint(Vec2(0.5f, 0));
		CCNotificationCenter::sharedNotificationCenter()->addObserver(this, callfuncO_selector(MiniIcon::updateMap), "updateMap", nullptr);
	}
	else
	{
		setAnchorPoint(Vec2(0.5f, 0.5f));
	}

	return true;
}

void MiniIcon::updateMap(Ref *sender)
{
	auto poster = (CharacterBase *)sender;

	if (getCharId() == poster->getCharId())
	{
		if (poster->getState() == State::DEAD || poster->_isVisable == false)
		{
			setVisible(false);
		}
		else
		{
			setVisible(true);
			updatePosition(poster->getPosition());
		}
	}
}

void MiniIcon::updateState()
{
	auto frame = getSpriteFrame("tower_icon3.png");
	setDisplayFrame(frame);
}

void MiniIcon::updatePosition(Vec2 location)
{
	int x = floor(location.x / 32);
	int y = floor(location.y / 32) * 5;

	setPosition(Vec2(x, y));
	getGameLayer()->reorderChild(this, 500);
}

MiniIcon *MiniIcon::create(const char *szImage, bool isNotification)
{
	MiniIcon *mi = new MiniIcon();
	if (mi && mi->init(szImage, isNotification))
	{
		mi->autorelease();
		return mi;
	}
	else
	{
		delete mi;
		return nullptr;
	}
}

HudLayer::HudLayer()
{
	status_bar = nullptr;
	status_hpbar = nullptr;
	status_hpMark = nullptr;
	status_expbar = nullptr;
	nAttackButton = nullptr;
	skill1Button = nullptr;
	skill2Button = nullptr;
	skill3Button = nullptr;
	gearMenuSprite = nullptr;
	reportSprite = nullptr;
	hpLabel = nullptr;
	expLabel = nullptr;
	coinLabel = nullptr;
	killLabel = nullptr;
	deadLabel = nullptr;
	KonoLabel = nullptr;
	AkaLabel = nullptr;
	gameClock = nullptr;
	pauseNenu = nullptr;
	texUI = nullptr;
	uiBatch = nullptr;
	miniLayer = nullptr;
	_joyStick = nullptr;

	reportSPCSprite = nullptr;

	_isAllButtonLocked = false;

	skill4Button = nullptr;
	skill5Button = nullptr;
	ougisLayer = nullptr;

	gear1Button = nullptr;
	gear2Button = nullptr;
	gear3Button = nullptr;
	gearMenu = nullptr;

	item1Button = nullptr;
	item2Button = nullptr;
	item3Button = nullptr;
	item4Button = nullptr;
	openingSprite = nullptr;

	bcdLabel1 = nullptr;
	bcdLabel2 = nullptr;
}

void HudLayer::onEnter()
{
	if (getGameLayer()->_isExiting)
	{
		return;
	}
	Layer::onEnter();
}

void HudLayer::onExit()
{
	Layer::onExit();
	if (getGameLayer()->_isExiting)
	{
		_reportListArray.clear();
		_towerIconArray.clear();
	}
}

int HudLayer::s_aiDelay = -1;
uint32_t HudLayer::s_hpPreset = 0;
uint32_t HudLayer::s_hpOldMax = 0;
bool HudLayer::s_hpLock = true;
int HudLayer::s_hpChoice = 0;
bool HudLayer::s_noCD[9] = {false};
bool HudLayer::s_trueDmg[6] = {false};

bool HudLayer::init()
{
	RETURN_FALSE_IF(!Layer::init());

	// Fitur Mode Menu selalu mati di awal game
	s_aiDelay = -1;
	s_hpPreset = 0;
	s_hpOldMax = 0;
	s_hpChoice = 0;
	for (auto &b : s_trueDmg)
		b = false;
	for (auto &b : s_noCD)
		b = false;

	texUI = TextureCache::sharedTextureCache()->addImage("UI.png");
	// TODO: Remove batch node when upgrading to cocos2d-x V4
	uiBatch = SpriteBatchNode::createWithTexture(texUI);
	addChild(uiBatch);

	return true;
}

void HudLayer::JoyStickRelease()
{
	_joyHeld = false;
	onPlayerInput();
	if (_autoAIOn && s_aiDelay == 0)
		return;
	getGameLayer()->JoyStickRelease();
}

void HudLayer::JoyStickUpdate(Vec2 direction)
{
	_joyHeld = true;
	_joyDirX = direction.x;
	onPlayerInput();
	if (_autoAIOn && s_aiDelay == 0)
		return; // AI Mode 0s: pemain langsung digantikan AI, input diabaikan
	getGameLayer()->JoyStickUpdate(direction);
}

// Avatar tidak ada / Null: sprite kosong berukuran tetap, supaya tombol gear tetap bisa ditekan
static Sprite *createEmptyAvator()
{
	Sprite *empty = Sprite::create();
	empty->setContentSize(Size(64, 64));
	return empty;
}

void HudLayer::initGearButton(const string &charName)
{
	// #Assets: <Nama>_avator boleh dialias / digeser / diskala
	Vec2 avatorOffset = Vec2(0, 0);
	Sprite *avatorSprite = AiCompat::createAssetSprite(charName + "_avator", &avatorOffset);
	if (!avatorSprite)
		avatorSprite = createEmptyAvator();
	gearMenuSprite = MenuItemSprite::create(avatorSprite, nullptr, nullptr, this, menu_selector(HudLayer::gearButtonClick));

	if (gearMenu)
		gearMenu->removeFromParent();
	gearMenuSprite->setAnchorPoint(Vec2(0, 0));
	gearMenu = Menu::create(gearMenuSprite, nullptr);
	gearMenu->setPosition(Vec2(avatorOffset.x, winSize.height - gearMenuSprite->getContentSize().height + avatorOffset.y));
	gearMenu->setTouchPriority(10);
	addChild(gearMenu, 100);
}

void HudLayer::playGameOpeningAnimation()
{
	Vector<SpriteFrame *> spriteFrames;
	int i = 1;
	while (i < kComCount)
	{
		auto frame = getSpriteFrame("gameStart_00{}.png", i);
		spriteFrames.pushBack(frame);
		i += 1;
	}

	auto tempAnimation = Animation::createWithSpriteFrames(spriteFrames, 0.1f);
	auto tempAction = Animate::create(tempAnimation);

	openingSprite = Sprite::createWithSpriteFrameName("gameStart_001.png");
	openingSprite->setPosition(Vec2(winSize.width / 2 + 32, winSize.height / 2));
	addChild(openingSprite, 5000);
	openingSprite->runAction(tempAction);
}

void HudLayer::initHeroInterface()
{
	auto winWidth = winSize.width;
	auto winHeight = winSize.height;
	float mScaleX = 1.0f;
	float mScaleY = 1.0f;

#if DEBUG || CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID || CC_TARGET_PLATFORM == CC_PLATFORM_IOS
	mScaleX = winWidth / 570;
	mScaleY = winHeight / 320;
	// init the joyStick
	_joyStick = JoyStick::create();
	// set relative position in large screen and small screen
	_joyStick->setPosition(Vec2(mScaleX * 28, mScaleY * 16));
	_joyStick->setDelegate(this);
	uiBatch->addChild(_joyStick);
#endif

	// produce status bar
	status_bar = Sprite::createWithSpriteFrameName("status_bar_bg.png");
	status_bar->setAnchorPoint(Vec2(0, 0));
	status_bar->setPosition(Vec2(0, winHeight - status_bar->getContentSize().height));
	uiBatch->addChild(status_bar);

	status_hpbar = Sprite::createWithSpriteFrameName("status_hpbar.png");
	status_hpbar->setPosition(Vec2(53, winHeight - 54));
	addChild(status_hpbar, 40);

	status_hpMark = Sprite::createWithSpriteFrameName("status_hpMark.png");
	status_hpMark->setAnchorPoint(Vec2(0, 0));
	status_hpMark->setPosition(Vec2(54, winHeight - 105));
	addChild(status_hpMark, 45);

	Sprite *tmpSprite = Sprite::createWithSpriteFrameName("status_ckrbar.png");
	status_expbar = ProgressTimer::create(tmpSprite);
	status_expbar->setType(kCCProgressTimerTypeRadial);
	status_expbar->setPercentage(0);
	status_expbar->setReverseDirection(true);
	status_expbar->setPosition(Vec2(54, winHeight - 54));
	addChild(status_expbar, 50);
	MenuItem *menu_button = MenuItemSprite::create(Sprite::createWithSpriteFrameName("minimap_bg.png"), nullptr, nullptr, this, menu_selector(HudLayer::pauseButtonClick));
	menu_button->setAnchorPoint(Vec2(1, 1));
	pauseNenu = Menu::create(menu_button, nullptr);
	pauseNenu->setPosition(Vec2(winWidth, winHeight));
	addChild(pauseNenu);

	Sprite *killIcon = Sprite::createWithSpriteFrameName("kill_icon.png");
	killIcon->setAnchorPoint(Vec2(0, 1));
	killIcon->setPosition(Vec2(winWidth - 114, winHeight - 46));
	addChild(killIcon, 5000);

	killLabel = CCLabelBMFont::create("0", Fonts::Default);
	killLabel->setScale(0.26f);
	killLabel->setAnchorPoint(Vec2(0, 1));
	killLabel->setPosition(Vec2(killIcon->getPositionX() + killIcon->getContentSize().width / 2 + 5, winHeight - 56));
	addChild(killLabel, 5001);

	Sprite *deadIcon = Sprite::createWithSpriteFrameName("dead_icon.png");
	deadIcon->setAnchorPoint(Vec2(0, 1));
	deadIcon->setPosition(Vec2(winWidth - 114 + 26, winHeight - 47));
	addChild(deadIcon, 5000);

	deadLabel = CCLabelBMFont::create("0", Fonts::Default);
	deadLabel->setScale(0.26f);
	deadLabel->setAnchorPoint(Vec2(0, 1));
	deadLabel->setPosition(Vec2(deadIcon->getPositionX() + deadIcon->getContentSize().width / 2 + 5, winHeight - 56));
	addChild(deadLabel, 5001);

	KonoLabel = CCLabelBMFont::create("0", Fonts::Blue);
	KonoLabel->setScale(0.35f);

	AkaLabel = CCLabelBMFont::create("0", Fonts::Red);
	AkaLabel->setScale(0.35f);

	// skor tim di tengah atas; tim pemain di kiri
	const bool konohaLeft = getGameLayer()->playerGroup == Group::Konoha;
	auto leftLabel = konohaLeft ? KonoLabel : AkaLabel;
	auto rightLabel = konohaLeft ? AkaLabel : KonoLabel;
	leftLabel->setAnchorPoint(Vec2(1, 1));
	rightLabel->setAnchorPoint(Vec2(0, 1));
	leftLabel->setPosition(Vec2(winWidth / 2 - 14, winHeight - 4));
	rightLabel->setPosition(Vec2(winWidth / 2 + 14, winHeight - 4));

	addChild(KonoLabel, 5000);
	addChild(AkaLabel, 5000);
	auto vsLabel = CCLabelBMFont::create("vs", Fonts::Default);
	vsLabel->setScale(0.3f);
	vsLabel->setAnchorPoint(Vec2(0.5f, 1));
	vsLabel->setPosition(Vec2(winWidth / 2, winHeight - 6));
	addChild(vsLabel, 5000);

	// area ketuk dilebarkan karena angka bisa memanjang
	const CCRect tapRect(winWidth / 2 - 60, winHeight - 32, 120, 32);
	if (auto tap = ScoreTapArea::create(tapRect, [this]() { onScoreBoardClick(); }))
		addChild(tap, 5000);

	if (modMenuConfig().enabled)
	// Tombol Mode Menu (Img/ModeMenu.png / Img/ModMenu.png) di bawah skor total kill Konoha : Akatsuki, bisa digeser.
		// Kalau gambarnya tidak ditemukan, dipakai tombol teks "MODE" supaya menu tetap bisa dibuka.
		{
			const ModMenuConfig &cfg = modMenuConfig();
			const char *kBtnPaths[] = {cfg.buttonImage.c_str(), "Img/ModMenu/ModMenu.png", "Img/ModMenu.png", "ModMenu.png"};
			Node *modeNode = nullptr;
			float modeScale = cfg.buttonScale; // 512x512 -> ~77 unit, sebesar joystick
			if (auto path = modeMenuFindFile(kBtnPaths, 4))
	{
	    modeNode = Sprite::create(path);
	    if (modeNode && cfg.buttonSpin)
	        modeNode->runAction(RepeatForever::create(RotateBy::create(2.0f, -360.0f)));
	}
			if (!modeNode)
			{
				CCLOGERROR("Img/ModMenu/ModMenu.png not found, using text button");
				auto label = CCLabelTTF::create("MODE", "Fonts/njNaruto.ttf", 15);
				label->setColor(ccc3(255, 160, 50));
				modeNode = label;
				modeScale = 1.0f;
			}
			// Tombol bisa digeser ke mana saja (tahan lalu geser); tap singkat membuka Mode Menu.
			auto modeBtn = ModeMenuDragButton::create(modeNode, modeScale, [this]() { onModeMenuClick(nullptr); });
			// Posisi awal: tengah baris kill, di bawah baris itu (kalau belum pernah digeser).
			// Baris kill: x = winWidth-114 .. winWidth-32, y = winHeight-46 .. kira-kira winHeight-66.
			modeBtn->restoreOr(Vec2(winWidth - 73, winHeight - 100 - modeBtn->getContentSize().height * modeScale / 2));
			addChild(modeBtn, 5000);

			// Tombol tersembunyi dulu. Ketuk 5x di bawah skor "VS" untuk memunculkan / menyembunyikan.
			// Jeda antar ketukan maksimal 1,2 detik, lebih lama dari itu hitungan mulai dari 1.
			modeBtn->setVisible(false);
			const CCRect secretRect(winWidth / 2 - 60, winHeight - 64, 120, 32);
			int taps = 0;
			std::chrono::steady_clock::time_point lastTap;
			auto secretTap = ScoreTapArea::create(secretRect, [modeBtn, taps, lastTap]() mutable {
				const auto now = std::chrono::steady_clock::now();
				if (taps > 0 && now - lastTap > std::chrono::milliseconds(1200))
					taps = 0;
				lastTap = now;
				if (++taps < 5)
					return;
				taps = 0;
				modeBtn->setVisible(!modeBtn->isVisible());
			});
			if (secretTap)
				addChild(secretTap, 5000);
		}
	schedule(schedule_selector(HudLayer::updateAutoAI), 0.1f);

	auto currentPlayer = getGameLayer()->currentPlayer;
	auto currCharName = currentPlayer->getName();
	initGearButton(currCharName);

	hpLabel = CCLabelBMFont::create(currentPlayer->getHP_Value().asString().c_str(), Fonts::Default);
	hpLabel->setScale(0.35f);
	hpLabel->setPosition(Vec2(0, winHeight - 54));
	hpLabel->setAnchorPoint(Vec2(0, 0));

	addChild(hpLabel, 5000);

	int exp = currentPlayer->getEXP() - ((currentPlayer->getLV() - 1) * 500) / 500;
	expLabel = CCLabelBMFont::create(format("{}%", exp).c_str(), Fonts::Default);
	expLabel->setScale(0.35f);
	expLabel->setPosition(Vec2(94, winHeight - 54));
	expLabel->setAnchorPoint(Vec2(0.5f, 0));

	addChild(expLabel, 5000);

	gameClock = CCLabelBMFont::create("00:00", Fonts::Default);
	// Satu baris rapat ke kanan di bawah minimap: [pedang] kill  [tengkorak] dead  timer
	{
		const float textHeight = 16.0f;		  // tinggi font timer, kill, dan dead
		const float rowY = winHeight - 54;	  // tengah baris
		const float rightMargin = 6.0f; // jarak timer dari tepi kanan layar
		const float gap = 4.0f;				  // jarak antar kelompok
		const float textScale = textHeight / gameClock->getContentSize().height;

		gameClock->setScale(textScale);
		gameClock->setAnchorPoint(Vec2(1, 0.5f));
		gameClock->setPosition(Vec2(winWidth - rightMargin, rowY));

		// Disusun dari kanan ke kiri; ruang angka disiapkan untuk 2 digit
		float x = winWidth - rightMargin - gameClock->getContentSize().width * textScale - gap;
		auto place = [&](Sprite *icon, CCLabelBMFont *label) {
			label->setScale(textScale);
			label->setString("00");
			x -= label->getContentSize().width * textScale;
			label->setString("0");
			label->setAnchorPoint(Vec2(0, 0.5f));
			label->setPosition(Vec2(x, rowY));
			x -= icon->getContentSize().width + 1;
			icon->setAnchorPoint(Vec2(0, 0.5f));
			icon->setPosition(Vec2(x, rowY));
			x -= gap;
		};
		place(deadIcon, deadLabel);
		place(killIcon, killLabel);
	}
	addChild(gameClock, 5000);

	coinLabel = CCLabelBMFont::create(currentPlayer->getCoin_Value().asString().c_str(), Fonts::Arial);
	coinLabel->setAnchorPoint(Vec2(0, 0));
	coinLabel->setPosition(Vec2(121, winHeight - 61));

	addChild(coinLabel, 5000);

	// init NATTACK Button
	nAttackButton = ActionButton::create("n_attack.png");
	nAttackButton->setDelegate(this);
	nAttackButton->setABType(NAttack);
	uiBatch->addChild(nAttackButton);

	// init SKIll Button

	skill1Button = ActionButton::create(AiCompat::assetFrame(currCharName + "_skill1"));
	skill1Button->setDelegate(this);
	skill1Button->setABType(SKILL1);
	addUIButton(skill1Button);

	skill2Button = ActionButton::create(AiCompat::assetFrame(currCharName + "_skill2"));
	skill2Button->setDelegate(this);
	skill2Button->setABType(SKILL2);
	addUIButton(skill2Button);

	skill3Button = ActionButton::create(AiCompat::assetFrame(currCharName + "_skill3"));
	skill3Button->setDelegate(this);
	skill3Button->setABType(SKILL3);
	addUIButton(skill3Button);

	skill4Button = ActionButton::create(AiCompat::assetFrame(currCharName + "_skill4"));
	skill4Button->setDelegate(this);
	skill4Button->setABType(OUGIS1);
	addUIButton(skill4Button);

	skill5Button = ActionButton::create(AiCompat::assetFrame(currCharName + "_skill5"));
	skill5Button->setDelegate(this);
	skill5Button->setABType(OUGIS2);
	addUIButton(skill5Button);

	// init Item
	item1Button = ActionButton::create("item1.png");
	if (getGameLayer()->_isHardCoreGame)
	{
		item1Button->setCD(5000);
	}
	else
	{
		item1Button->setCD(3000);
	}

	item1Button->setDelegate(this);
	item1Button->setABType(Item1);
	item1Button->_cost = "50";
	uiBatch->addChild(item1Button);

	// init Item
	item2Button = ActionButton::create("item2.png");
	item2Button->setCD(15000);
	item2Button->setDelegate(this);
	item2Button->setABType(GearItem);
	item2Button->_gearType = GearType::None;
	item2Button->_isLock = true;
	uiBatch->addChild(item2Button);
	item2Button->setVisible(false);

	item3Button = ActionButton::create("item3.png");
	item3Button->setCD(15000);
	item3Button->setDelegate(this);
	item3Button->setABType(GearItem);
	item3Button->_gearType = GearType::None;
	item3Button->_isLock = true;
	uiBatch->addChild(item3Button);
	item3Button->setVisible(false);

	item4Button = ActionButton::create("item4.png");
	item4Button->setCD(15000);
	item4Button->setDelegate(this);
	item4Button->setABType(GearItem);
	item4Button->_gearType = GearType::None;
	item4Button->_isLock = true;
	uiBatch->addChild(item4Button);
	item4Button->setVisible(false);

#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID) || (CC_TARGET_PLATFORM == CC_PLATFORM_IOS)
	nAttackButton->setPosition(Vec2(winWidth - 60, 8));
	skill1Button->setPosition(Vec2(winWidth - skill1Button->getContentSize().width - 64, 2));
	skill2Button->setPosition(Vec2(winWidth - 95, 50));
	skill3Button->setPosition(Vec2(winWidth - 44, 8 + nAttackButton->getContentSize().height + 8));
	skill4Button->setPosition(Vec2(skill1Button->getPositionX() - skill4Button->getContentSize().width - 8, 2));
	skill5Button->setPosition(Vec2(skill4Button->getPositionX() - skill5Button->getContentSize().width - 8, 2));

	item1Button->setPosition(Vec2(8, skill3Button->getPositionY() + skill3Button->getContentSize().height));
	item2Button->setPosition(Vec2(winWidth - 44, skill3Button->getPositionY() + skill3Button->getContentSize().height + 8));
	if (skill5Button)
		item3Button->setPosition(Vec2(skill5Button->getPositionX() - skill5Button->getContentSize().width - 8, 2));
	else if (skill4Button)
		item3Button->setPosition(Vec2(skill4Button->getPositionX() - skill4Button->getContentSize().width - 8, 2));
	else
		item3Button->setPosition(Vec2(skill1Button->getPositionX() - skill1Button->getContentSize().width - 8, 2));
	item4Button->setPosition(Vec2(skill2Button->getPositionX() - skill2Button->getContentSize().width - 8, skill2Button->getPositionY()));
#else
	float width = skill1Button->getContentSize().width;

	nAttackButton->setPosition(Vec2(winWidth + 100, -100));

	skill1Button->setPosition(Vec2(winWidth / 2 - (width + 8) * 2, 2));
	skill1Button->setScale(DESKTOP_UI_SCALE);
	skill2Button->setPosition(Vec2(winWidth / 2 - width - 8, 2));
	skill2Button->setScale(DESKTOP_UI_SCALE);
	skill3Button->setPosition(Vec2(winWidth / 2, 2));
	skill3Button->setScale(DESKTOP_UI_SCALE);
	skill4Button->setPosition(Vec2(winWidth / 2 + width + 8, 2));
	skill4Button->setScale(DESKTOP_UI_SCALE);
	skill5Button->setPosition(Vec2(winWidth / 2 + (width + 8) * 2, 2));
	skill5Button->setScale(DESKTOP_UI_SCALE);

	item1Button->setScale(DESKTOP_UI_SCALE);
	item2Button->setScale(DESKTOP_UI_SCALE);
	item3Button->setScale(DESKTOP_UI_SCALE);
	item4Button->setScale(DESKTOP_UI_SCALE);

	// Ramen	Item
	item1Button->setPosition(Vec2(8, 8 + nAttackButton->getContentSize().height + skill1Button->getContentSize().height));
	// First 	Item (Speed Up & Stealth)
	item3Button->setPosition(Vec2(winWidth - skill1Button->getContentSize().width - 64, 2));
	// Second 	Item (変わり身の術)
	item4Button->setPosition(Vec2(winWidth - 95, 50));
	// Third 	Item (Trap)
	item2Button->setPosition(Vec2(winWidth - 44, 8 + nAttackButton->getContentSize().height + 8));
#endif

	// Set mask
	skill1Button->setMarkSprite("skill_freeze.png");
	skill2Button->setMarkSprite("skill_freeze.png");
	skill3Button->setMarkSprite("skill_freeze.png");
	skill4Button->setOugisMark();
	skill5Button->setOugisMark();

	item1Button->setMarkSprite("skill_freeze.png");
	item2Button->setMarkSprite("skill_freeze.png");
	item3Button->setMarkSprite("skill_freeze.png");
	item4Button->setMarkSprite("skill_freeze.png");

	// init gear
	updateGears();
	miniLayer = Layer::create();
	miniLayer->setAnchorPoint(Vec2(0, 0));
	miniLayer->setPosition(Vec2(winWidth - 112, winHeight - 38));

	for (auto tower : getGameLayer()->_TowerArray)
	{
		const char *path = "";
		MiniIcon *mi;
		if (tower->getGroup() == currentPlayer->getGroup())
			path = "tower_icon1.png";
		else
			path = "tower_icon2.png";
		mi = MiniIcon::create(path, false);
		mi->_delegate = miniLayer;
		miniLayer->addChild(mi);
		mi->updatePosition(tower->getSpawnPoint());
		mi->setCharId(tower->getCharId());

		_towerIconArray.push_back(mi);
	}

	for (auto player : getGameLayer()->_CharacterArray)
	{
		if (player->isPlayerOrCom())
		{
			MiniIcon *mi;
			const char *path = "";
			if (player->isPlayer())
			{
				path = "player_icon.png";
			}
			else if (player->isCom())
			{
				if (player->isGuardian())
				{
					path = "guardian_icon.png";
				}
				else
				{
					if (player->getGroup() == currentPlayer->getGroup())
					{
						path = "com_icon.png";
					}
					else
					{
						path = "enemy_icon.png";
					}
				}
			}

			mi = MiniIcon::create(path, true);
			mi->_delegate = miniLayer;
			miniLayer->addChild(mi);
			mi->updatePosition(player->getSpawnPoint());
			mi->setCharId(player->getCharId());
		}
	}

	addChild(miniLayer, 500);
	// Call after all addChild functions
	// thats can make ActionButton::setLock -> setMask work
	updateSpecialSkillButtons();

	_isInitPlayerHud = true;
}

void HudLayer::addMapIcon(CharacterBase *guardian)
{
	// Hanya Guardian yang baru muncul, supaya ikon tidak dobel
	auto mi = MiniIcon::create("guardian_icon.png", true);
	mi->_delegate = miniLayer;
	miniLayer->addChild(mi);
	mi->updatePosition(guardian->getSpawnPoint());
	mi->setCharId(guardian->getCharId());
}

void HudLayer::updateGears()
{
	if (!gear1Button && !gear2Button && !gear3Button)
	{
		gear1Button = ActionButton::create("gearbg.png");
		gear1Button->setPosition(Vec2(0, winSize.height - 92));
		gear1Button->setDelegate(this);
		gear1Button->setCD(15000);
		gear1Button->setABType(GearBtn);

		gear1Button->setMarkSprite("gear_freeze.png");
		gear1Button->_gearType = GearType::None;
		addChild(gear1Button, 200);

		gear2Button = ActionButton::create("gearbg.png");
		gear2Button->setPosition(Vec2(35, winSize.height - 112));
		gear2Button->setDelegate(this);
		gear2Button->setCD(15000);
		gear2Button->_gearType = GearType::None;
		gear2Button->setABType(GearBtn);
		gear2Button->setMarkSprite("gear_freeze.png");

		addChild(gear2Button, 200);

		gear3Button = ActionButton::create("gearbg.png");
		gear3Button->setPosition(Vec2(70, winSize.height - 92));
		gear3Button->setCD(15000);
		gear3Button->setDelegate(this);
		gear3Button->_gearType = GearType::None;

		gear3Button->setABType(GearBtn);
		gear3Button->setMarkSprite("gear_freeze.png");
		addChild(gear3Button, 200);

		return;
	}

	int i = 0;
	for (auto gear : getGameLayer()->currentPlayer->getGearArray())
	{
		if (gear != gear1Button->_gearType && i == 0)
		{
			gear1Button->setGearType(gear);
		}
		else if (gear != gear2Button->_gearType && i == 1)
		{
			gear2Button->setGearType(gear);
		}
		else if (gear != gear3Button->_gearType && i == 2)
		{
			gear3Button->setGearType(gear);
		}

		if (gear == GearType::Gear06 && getItem2Button()->_gearType == GearType::None)
		{
			getItem2Button()->_gearType = gear;
			getItem2Button()->setVisible(true);
			getItem2Button()->_isLock = false;
		}
		else if (gear == GearType::Gear00 && getItem3Button()->_gearType == GearType::None)
		{
			getItem3Button()->_gearType = gear;
			getItem3Button()->_isLock = false;
			getItem3Button()->setVisible(true);
		}
		else if (gear == GearType::Gear03 && getItem4Button()->_gearType == GearType::None)
		{
			getItem4Button()->setVisible(true);
			getItem4Button()->_gearType = gear;
			getItem4Button()->_isLock = false;
		}

		i++;
	}
}

void HudLayer::setHPLose(float percent)
{
	RotateTo *ra = RotateTo::create(0.2f, -((1 - percent) * 180), -((1 - percent) * 180));
	status_hpbar->runAction(ra);

	uint32_t hp = getGameLayer()->currentPlayer->getHP();
	hpLabel->setString(to_cstr(hp));
}

void HudLayer::setCKRLose(bool isCRK2)
{
	if (!isCRK2)
	{
		if (skill4Button)
		{
			if (skill4Button->lockLabel1)
			{
				skill4Button->ougismarkSprite->setVisible(false);
				skill4Button->_isMarkVisable = false;
				auto su = ScaleBy::create(0.2f, 1.1f);
				auto call = CallFunc::create(std::bind(&ActionButton::setProgressMark, skill4Button));
				auto seq = newSequence(su, su->reverse(), call);
				skill4Button->runAction(seq);
			}
			else
			{
				skill4Button->updateProgressMark();
			}
		}
	}
	else
	{
		if (skill5Button)
		{
			if (skill5Button->lockLabel1)
			{
				skill5Button->ougismarkSprite->setVisible(false);
				skill5Button->_isMarkVisable = false;
				auto su = ScaleBy::create(0.2f, 1.1f);
				auto call = CallFunc::create(std::bind(&ActionButton::setProgressMark, skill5Button));
				auto seq = newSequence(su, su->reverse(), call);
				skill5Button->runAction(seq);
			}
			else
			{
				skill5Button->updateProgressMark();
			}
		}
	}
}

void HudLayer::setEXPLose()
{
	int exp = getGameLayer()->currentPlayer->getEXP();
	int lvExp = (getGameLayer()->currentPlayer->getLV() - 1) * 500;
	float Percent = (exp - lvExp) / 500.0f * 100;
	if (Percent > 100)
		Percent = 100;

	// RotateTo* ra=RotateTo::create(0.2f,((1-Percent/100)*90),((1-Percent/100)*90));
	// status_expbar->runAction(ra);
	status_expbar->setPercentage((1 + Percent / 100) * 50);

	if (exp >= 2500)
	{
		status_expbar->setPercentage(100);
		expLabel->setString("Max");
	}
	else
	{
		expLabel->setString(format("{}%", (int)Percent).c_str());
	}
}

void HudLayer::setTowerState(int charId)
{
	for (auto mi : _towerIconArray)
	{
		if (mi->getCharId() == charId)
		{
			mi->updateState();
		}
	}
}

void HudLayer::setCoin(const char *value)
{
	auto cl = coinLabel->getString();
	int tempCoin = to_int(cl) + to_int(value);
	coinLabel->setString(to_cstr(tempCoin));
}

bool HudLayer::offCoin(const char *value)
{
	auto cl = coinLabel->getString();
	int tempCoin = to_int(cl);
	if (tempCoin - to_int(value) >= 0)
	{
		tempCoin -= to_int(value);
		coinLabel->setString(to_cstr(tempCoin));
		getGameLayer()->currentPlayer->minusCoin(to_uint(value));
		return true;
	}
	else
	{
		return false;
	}
}

void HudLayer::setReport(const string &slayer, const string &dead, uint32_t killNum)
{
	bool isDisplay = _reportListArray.empty();

	if (isDisplay)
	{
		float length;
		reportSprite = createReport(slayer, dead, length);
		reportSprite->setPosition(Vec2(winSize.width / 2 - length / 2, winSize.height - 80));
		addChild(reportSprite, 500);

		auto su = ScaleBy::create(0.2f, 1.0f);
		auto delay = DelayTime::create(2.0f);
		auto call = CallFunc::create(std::bind(&HudLayer::setReportCache, this));
		auto seq = newSequence(su, su->reverse(), delay, call);
		reportSprite->runAction(seq);
	}

	_reportListArray.push_back({
		.slayer = slayer,
		// .char1Id = charId,
		.dead = dead,
		.num = 1,
		.kills = killNum,
		.isDisplay = isDisplay,
	});
}

void HudLayer::setReportCache()
{
	reportSprite->removeFromParent();

	for (auto &data : _reportListArray)
	{
		if (data.isDisplay) // TODO: Improve performance
			continue;

		float length;
		reportSprite = createReport(data.slayer, data.dead, length);
		reportSprite->setPosition(Vec2(winSize.width / 2 - length / 2, winSize.height - 80));
		addChild(reportSprite, 500);

		auto su = ScaleBy::create(0.2f, 1.1f);
		auto delay = DelayTime::create(2.0f);
		auto call = CallFunc::create(std::bind(&HudLayer::setReportCache, this));
		auto seq = newSequence(su, su->reverse(), delay, call);
		reportSprite->runAction(seq);

		if (data.dead != kRoleTower)
		{
			int num2 = 0;
			for (auto &data2 : _reportListArray)
			{
				if (data2.slayer == data.slayer &&
					data2.dead != kRoleTower &&
					// data2.charId == data.charId &&
					data2.isDisplay)
				{
					num2 += 1;
				}
			}

			if (num2 == 1)
			{
				if (reportSPCSprite)
				{
					reportSPCSprite->stopAllActions();
					reportSPCSprite->removeFromParent();
				}
				reportSPCSprite = createSPCReport(data.kills, num2);
				reportSPCSprite->setPosition(Vec2(winSize.width / 2, winSize.height - 115));
				addChild(reportSPCSprite, 500);
				auto fn = FadeIn::create(0.8f);
				auto mv = MoveBy::create(0.8f, Vec2(0, 10));
				auto sp = Spawn::createWithTwoActions(fn, mv);
				auto delay2 = DelayTime::create(1.6f);
				auto call2 = CallFunc::create(std::bind(&HudLayer::clearSPCReport, this));
				auto seq2 = newSequence(sp, delay2, call2);
				reportSPCSprite->runAction(seq2);
			}
			else if (num2 >= 2)
			{
				if (reportSPCSprite)
				{
					reportSPCSprite->stopAllActions();
					reportSPCSprite->removeFromParent();
				}
				reportSPCSprite = createSPCReport(data.kills, num2);
				reportSPCSprite->setScale(2.0);
				reportSPCSprite->setPosition(Vec2(winSize.width / 2, winSize.height - 105));
				addChild(reportSPCSprite, 500);
				auto st = ScaleTo::create(0.8f, 1.0f, 1.0f);
				auto call2 = CallFunc::create(std::bind(&HudLayer::stopSPCReport, this));
				auto seq2 = newSequence(st, call2);
				reportSPCSprite->runAction(seq2);

				auto sk = RepeatForever::create(CCShake::create(0.2f, 4));
				reportSPCSprite->runAction(sk);

				schedule(schedule_selector(HudLayer::updateSPCReprot), 0.2f);
			}
		}

		data.isDisplay = true;
		return;
	}

	_reportListArray.clear();
}

void HudLayer::setBuffDisplay(const char *buffName, float buffStayTime)
{
	// TODO: Display buff sprite
	return;

#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID || CC_TARGET_PLATFORM == CC_PLATFORM_IOS)
	float scale = 0.35f;
#else
	float scale = 0.40f;
#endif

	auto buffSprite = Sprite::createWithSpriteFrameName(format("{}_{}.png", getGameLayer()->currentPlayer->getName(), buffName).c_str());
	if (buffSprite == nullptr)
		return;
	buffSprite->setAnchorPoint(Vec2(0, 0));
	buffSprite->setPosition(Vec2(8, item1Button->getPositionY() + 76 - 28 * _buffCount));
	if (buffStayTime != 0)
	{
		if (_buffCount == 0)
		{
			bcdLabel1 = CCLabelBMFont::create(to_cstr(buffStayTime), Fonts::Default);
			bcdLabel1->setScale(scale);
			bcdLabel1->setPosition(Vec2(5, 5));
			bcdLabel1->setAnchorPoint(Vec2(0.5, 0.5));
			buffSprite->addChild(bcdLabel1);
			schedule(schedule_selector(HudLayer::updateBuffDisplay), 1.0f);
		}
		else
		{
			bcdLabel2 = CCLabelBMFont::create(to_cstr(buffStayTime), Fonts::Default);
			bcdLabel2->setScale(scale);
			bcdLabel2->setPosition(Vec2(5, 5));
			bcdLabel2->setAnchorPoint(Vec2(0.5, 0.5));
			buffSprite->addChild(bcdLabel2);
			schedule(schedule_selector(HudLayer::updateBuffDisplay2), 1.0f);
		}
	}

	auto delay = DelayTime::create(buffStayTime - 3);
	auto call = CallFunc::create(std::bind(&HudLayer::clearBuffDisplay, this, buffSprite));
	auto seq = newSequence(delay, call);
	buffSprite->runAction(seq);
	buffSprite->setTag(0);

	addChild(buffSprite, 500);
	_buffCount++;
}

void HudLayer::updateBuffDisplay(float dt)
{
	if (bcdLabel1)
	{
		int bcdValue1 = to_int(bcdLabel1->getString());
		if (bcdValue1 > 0)
		{
			bcdLabel1->setString(to_cstr(bcdValue1 - 1));
		}
		else
		{
			bcdLabel1->removeFromParent();
			bcdLabel1 = nullptr;
			_buffCount--;
		}
	}
}

void HudLayer::updateBuffDisplay2(float dt)
{
	if (bcdLabel2)
	{
		int bcdValue2 = to_int(bcdLabel2->getString());
		if (bcdValue2 > 0)
		{
			bcdLabel2->setString(to_cstr(bcdValue2 - 1));
		}
		else
		{
			bcdLabel2->removeFromParent();
			bcdLabel2 = nullptr;
			_buffCount--;
		}
	}
}

void HudLayer::clearBuffDisplay(Sprite *bs)
{
	if (bs->getTag() == 0)
	{
		auto call = CallFunc::create(std::bind(&HudLayer::clearBuffDisplay, this, bs));
		auto delay = DelayTime::create(4.0f);
		bs->setTag(1);
		auto fade = FadeOut::create(0.5f);
		auto fadeseq = RepeatForever::create(newSequence(fade, fade->reverse()));
		auto seq = newSequence(delay, call);
		bs->runAction(seq);
		bs->runAction(fadeseq);
	}
	else
	{
		bs->removeFromParent();
	}
}

void HudLayer::clearSPCReport()
{
	if (reportSPCSprite)
	{
		reportSPCSprite->stopAllActions();
		reportSPCSprite->removeFromParent();
		reportSPCSprite = nullptr;
	}
}

void HudLayer::stopSPCReport()
{
	if (reportSPCSprite)
	{
		reportSPCSprite->stopAllActions();
		unschedule(schedule_selector(HudLayer::updateSPCReprot));
		reportSPCSprite->setPosition(Vec2(winSize.width / 2, winSize.height - 105));
		reportSPCSprite->setScale(1.0f);
		auto delay = DelayTime::create(1.6f);
		auto call = CallFunc::create(std::bind(&HudLayer::clearSPCReport, this));
		reportSPCSprite->runAction(newSequence(delay, call));
	}
}

void HudLayer::updateSPCReprot(float dt)
{
	if (reportSPCSprite)
	{
		reportSPCSprite->setPosition(Vec2(winSize.width / 2, winSize.height - 105));
	}
}

Sprite *HudLayer::createSPCReport(uint32_t killNum, int num)
{
	bool isBrocast = false;
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
	{
		isBrocast = true;
	}

	if (num == 1)
	{
		if (killNum < 10)
		{
			reportSPCSprite = Sprite::createWithSpriteFrameName("DoubleKill_rpf.png");
			if (isBrocast)
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill2_1.ogg");
		}
		else if (killNum < 20)
		{
			reportSPCSprite = Sprite::createWithSpriteFrameName("KillingSpree_rpf.png");
			if (isBrocast)
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill2_2.ogg");
		}
		else if (killNum < 30)
		{
			reportSPCSprite = Sprite::createWithSpriteFrameName("Unstoppable_rpf.png");
			if (isBrocast)
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill2_3.ogg");
		}
		else
		{
			reportSPCSprite = Sprite::createWithSpriteFrameName("Godlike_rpf.png");
			if (isBrocast)
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill2_4.ogg");
		}
	}
	else if (num == 2)
	{
		if (killNum < 10)
		{
			reportSPCSprite = Sprite::createWithSpriteFrameName("TripeKill_rpf.png");
			if (isBrocast)
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill3_1.ogg");
		}
		else if (killNum < 20)
		{
			reportSPCSprite = Sprite::createWithSpriteFrameName("Domination_rpf.png");
			if (isBrocast)
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill3_2.ogg");
		}
		else if (killNum < 30)
		{
			reportSPCSprite = Sprite::createWithSpriteFrameName("Rampage_rpf.png");
			if (isBrocast)
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill3_3.ogg");
		}
		else if (killNum >= 30)
		{
			reportSPCSprite = Sprite::createWithSpriteFrameName("Holyshit_rpf.png");
			if (isBrocast)
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill3_4.ogg");
		}
	}
	else
	{
		reportSPCSprite = Sprite::createWithSpriteFrameName("MonsterKill_rpf.png");
		if (isBrocast)
			SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill4.ogg");
	}

	return reportSPCSprite;
}

// ---- nama hero di laporan kill: teks, diatur di lua/hook/KillReport.lua (bagian rpf) ----
struct RpfConfig
{
	string frame = "{}_rpf.png";
	std::unordered_map<string, string> file, bind, names;
	std::unordered_map<string, float> scale;
	float defaultScale = 1;
	string font = "Fonts/Roboto-Medium.ttf";
	float size = 21;
	ccColor3B color = ccc3(255, 255, 255);
	bool glow = true;
	ccColor3B glowColor = ccc3(138, 90, 32);
	float blur = 5, intensity = 0.8f;
	std::vector<string> strip;
};

// semua pembaca di bawah bekerja pada tabel di puncak stack
static void readString(lua_State *L, const char *key, string &out)
{
	lua_getfield(L, -1, key);
	if (lua_isstring(L, -1))
		out = lua_tostring(L, -1);
	lua_pop(L, 1);
}

static void readNumber(lua_State *L, const char *key, float &out)
{
	lua_getfield(L, -1, key);
	if (lua_isnumber(L, -1))
		out = (float)lua_tonumber(L, -1);
	lua_pop(L, 1);
}

static void readColor(lua_State *L, const char *key, ccColor3B &out)
{
	lua_getfield(L, -1, key);
	if (lua_istable(L, -1))
	{
		int v[3] = {out.r, out.g, out.b};
		for (int i = 0; i < 3; ++i)
		{
			lua_rawgeti(L, -1, i + 1);
			if (lua_isnumber(L, -1))
				v[i] = (int)lua_tointeger(L, -1);
			lua_pop(L, 1);
		}
		out = ccc3(v[0], v[1], v[2]);
	}
	lua_pop(L, 1);
}

template <typename F>
static void readPairs(lua_State *L, const char *key, F each)
{
	lua_getfield(L, -1, key);
	if (lua_istable(L, -1))
	{
		lua_pushnil(L);
		while (lua_next(L, -2))
		{
			if (lua_type(L, -2) == LUA_TSTRING)
				each(string(lua_tostring(L, -2)));
			lua_pop(L, 1);
		}
	}
	lua_pop(L, 1);
}

static void readRpf(lua_State *L, RpfConfig &c)
{
	readString(L, "frame", c.frame);
	readPairs(L, "file", [&](const string &k) { if (lua_isstring(L, -1)) c.file[k] = lua_tostring(L, -1); });
	readPairs(L, "bind", [&](const string &k) { if (lua_isstring(L, -1)) c.bind[k] = lua_tostring(L, -1); });
	readNumber(L, "defaultScale", c.defaultScale);
	readPairs(L, "scale", [&](const string &k) { if (lua_isnumber(L, -1)) c.scale[k] = (float)lua_tonumber(L, -1); });

	lua_getfield(L, -1, "text");
	if (lua_istable(L, -1))
	{
		readString(L, "font", c.font);
		readNumber(L, "size", c.size);
		readColor(L, "color", c.color);

		lua_getfield(L, -1, "glow");
		if (lua_istable(L, -1))
		{
			readColor(L, "color", c.glowColor);
			readNumber(L, "blur", c.blur);
			readNumber(L, "intensity", c.intensity);
		}
		else if (lua_isboolean(L, -1) && !lua_toboolean(L, -1))
			c.glow = false;
		lua_pop(L, 1);

		lua_getfield(L, -1, "strip");
		if (lua_istable(L, -1))
		{
			const int n = (int)lua_objlen(L, -1);
			for (int i = 1; i <= n; ++i)
			{
				lua_rawgeti(L, -1, i);
				if (lua_isstring(L, -1))
					c.strip.push_back(lua_tostring(L, -1));
				lua_pop(L, 1);
			}
		}
		lua_pop(L, 1);

		readPairs(L, "names", [&](const string &k) { if (lua_isstring(L, -1)) c.names[k] = lua_tostring(L, -1); });
	}
	lua_pop(L, 1);
}

static RpfConfig sRpfConfig;

// Icons.setAll(config) dari Lua; hanya bagian `rpf` yang dipakai
static int iconsSetAll(lua_State *L)
{
	luaL_checktype(L, 1, LUA_TTABLE);
	lua_settop(L, 1);
	lua_getfield(L, 1, "rpf");
	if (lua_istable(L, -1))
	{
		sRpfConfig = RpfConfig();
		readRpf(L, sRpfConfig);
	}
	return 0;
}

// dibaca sekali; kalau file tidak ada / salah, dipakai nilai bawaan di atas
static const RpfConfig &rpfConfig()
{
	RpfConfig &cfg = sRpfConfig;
	static bool loaded = false;
	if (loaded)
		return cfg;
	loaded = true;

	const char *path = "lua/hook/KillReport.lua";
	auto engine = LuaEngine::defaultEngine();
	unsigned long len = 0;
	unsigned char *data = FileUtils::sharedFileUtils()->getFileData(path, "r", &len);
	if (!engine || !data)
	{
		delete[] data;
		return cfg;
	}

	lua_State *L = engine->getLuaStack()->getLuaState();
	const int top = lua_gettop(L);
	lua_newtable(L);
	lua_pushcfunction(L, iconsSetAll);
	lua_setfield(L, -2, "setAll");
	lua_setglobal(L, "Icons");
	if (luaL_loadbuffer(L, (const char *)data, len, "@lua/hook/KillReport.lua") != 0 ||
		lua_pcall(L, 0, 0, 0) != 0)
	{
		CCLOG("[Icons] %s gagal dimuat, dipakai gaya bawaan", path);
	}
	lua_settop(L, top);
	delete[] data;
	return cfg;
}

static void replaceAll(string &s, const string &from, const string &to)
{
	for (auto pos = s.find(from); !from.empty() && pos != string::npos; pos = s.find(from, pos + to.size()))
		s.replace(pos, from.size(), to);
}

// teks = nama frame hasil file / bind / frame, tanpa ".png" dan "_rpf", lalu kata `strip` dibuang
static string rpfName(const RpfConfig &c, const string &unit)
{
	auto custom = c.names.find(unit);
	if (custom != c.names.end())
		return custom->second;

	string name;
	auto file = c.file.find(unit);
	if (file != c.file.end())
		name = file->second;
	else
	{
		auto bind = c.bind.find(unit);
		name = c.frame;
		replaceAll(name, "{}", bind != c.bind.end() ? bind->second : unit);
	}
	replaceAll(name, ".png", "");
	replaceAll(name, "_rpf", "");

	for (const string &word : c.strip)
	{
		string cut = name;
		replaceAll(cut, word, "");
		if (!cut.empty())
			name = cut;
	}
	return name;
}

// teks + glow 3 lapis (1 + 8 + 12 salinan) supaya tepinya memudar, bukan seperti stroke
static Sprite *createGlowText(const string &text, float scale)
{
	const RpfConfig &c = rpfConfig();

	auto label = CCLabelTTF::create(text.c_str(), c.font.c_str(), c.size);
	label->setColor(c.color);

	if (c.glow && c.blur > 0 && c.intensity > 0)
	{
		const auto size = label->getContentSize();
		const int rings[3] = {1, 8, 12};
		const float radius[3] = {0.0f, c.blur * 0.5f, c.blur};
		const float intensity = std::min(c.intensity, 0.999f);
		const float perCopy = 1.0f - powf(1.0f - intensity, 1.0f / 21);
		auto src = CCLabelTTF::create(text.c_str(), c.font.c_str(), c.size);

		for (int r = 0; r < 3; ++r)
		{
			for (int k = 0; k < rings[r]; ++k)
			{
				const float angle = 6.2831853f * k / rings[r];
				auto copy = Sprite::createWithTexture(src->getTexture());
				copy->setColor(c.glowColor);
				copy->setOpacity((GLubyte)(perCopy * 255.0f + 0.5f));
				copy->setPosition(Vec2(size.width / 2 + cosf(angle) * radius[r], size.height / 2 + sinf(angle) * radius[r]));
				label->addChild(copy, -1);
			}
		}
	}

	label->setScale(scale);
	return label;
}

static float reportScale(const string &unit)
{
	const RpfConfig &c = rpfConfig();
	auto scale = c.scale.find(unit);
	return scale != c.scale.end() ? scale->second : c.defaultScale;
}

// Gambar banner kill (<Nama>_rp.png) boleh tidak ada: pakai sprite kosong, jangan force close.
static Sprite *createReportImage(const string &frame)
{
	Sprite *sprite = Sprite::createWithSpriteFrameName(frame.c_str());
	if (sprite)
		return sprite;
	CCLOG("[Report] gambar tidak ada: %s", frame.c_str());
	return Sprite::create();
}

static Sprite *createReportName(const string &unit)
{
	return createGlowText(" " + rpfName(rpfConfig(), unit) + " ", reportScale(unit));
}

Sprite *HudLayer::createReport(const string &slayer, const string &dead, float &length)
{
	Sprite *reportSprite = Sprite::create();

	Sprite *slain_p = createReportImage(format("{}_rp.png", slayer));
	slain_p->setAnchorPoint(Vec2(0, 0.5f));
	slain_p->setPosition(Vec2(0, 0));
	reportSprite->addChild(slain_p);

	Sprite *slain_pf = createReportName(slayer);
	slain_pf->setPosition(Vec2(slain_p->getContentSize().width, 0));
	slain_pf->setAnchorPoint(Vec2(0, 0.5f));
	reportSprite->addChild(slain_pf);

	// pengganti slain.png / destroy.png: teks dengan gaya dan skala yang sama dengan nama pembunuh
	Sprite *slain = createGlowText(dead != kRoleTower ? "has slain" : "has destroyed", reportScale(slayer));
	reportSprite->addChild(slain);
	slain->setAnchorPoint(Vec2(0, 0.5f));
	slain->setPosition(Vec2(slain_pf->getPositionX() + slain_pf->getContentSize().width * slain_pf->getScaleX(), 0));

	Sprite *death_pf = dead != kRoleTower ? createReportName(dead)
										: createReportImage(format("{}_rpf.png", dead));
	death_pf->setAnchorPoint(Vec2(0, 0.5f));
	death_pf->setPosition(Vec2(slain->getPositionX() + slain->getContentSize().width * slain->getScaleX(), 0));
	reportSprite->addChild(death_pf);
	Sprite *death_p;
	if (dead != kRoleTower)
	{
		death_p = createReportImage(format("{}_rp.png", dead));
		death_p->setAnchorPoint(Vec2(0, 0.5f));
		death_p->setPosition(Vec2(death_pf->getPositionX() + death_pf->getContentSize().width * death_pf->getScaleX(), 0));
		reportSprite->addChild(death_p);
	}

	if (dead != kRoleTower)
	{
		length = slain_p->getContentSize().width + slain_pf->getContentSize().width * slain_pf->getScaleX() + slain->getContentSize().width * slain->getScaleX() + death_pf->getContentSize().width * death_pf->getScaleX() + death_p->getContentSize().width;
	}
	else
	{
		length = slain_p->getContentSize().width + slain_pf->getContentSize().width * slain_pf->getScaleX() + slain->getContentSize().width * slain->getScaleX() + death_pf->getContentSize().width * death_pf->getScaleX();
	}

	return reportSprite;
}

void HudLayer::attackButtonClick(ABType type)
{
	if (type == NAttack)
		_atkHeld = true;
	onPlayerInput();
	if (_autoAIOn && s_aiDelay == 0)
		return;
	getGameLayer()->attackButtonClick(type);
}

void HudLayer::gearButtonClick(GearType type)
{
	getGameLayer()->gearButtonClick(type);
}

void HudLayer::attackButtonRelease()
{
	_atkHeld = false;
	onPlayerInput();
	if (_autoAIOn && s_aiDelay == 0)
		return;
	getGameLayer()->attackButtonRelease();
}

void HudLayer::pauseButtonClick(Ref *sender)
{
	getGameLayer()->onPause();
}

void HudLayer::gearButtonClick(Ref *sender)
{
	// AI Mode 0: toko gear lewat avatar juga dikunci
	auto player = getGameLayer()->currentPlayer;
	if (s_aiDelay == 0 && player && !player->_isControlled)
		return;

	if (!_isAllButtonLocked)
	{
		getGameLayer()->onGear();
	}
}

bool HudLayer::getSkillFinish()
{
	return getGameLayer()->getSkillFinish();
}

bool HudLayer::getOugisEnable(bool isCKR2)
{
	// Tanpa cooldown: ougis (skill04/05) tidak butuh CKR
	if (s_noCD[isCKR2 ? 4 : 3])
		return true;

	if (!isCKR2)
	{
		uint32_t ckr = getGameLayer()->currentPlayer->getCKR();
		return ckr >= 15000;
	}
	else
	{
		uint32_t ckr2 = getGameLayer()->currentPlayer->getCKR2();
		return ckr2 >= 25000;
	}
}

void HudLayer::costCKR(uint32_t value, bool isCKR2)
{
	// Tanpa cooldown: ougis tidak memotong CKR
	if (s_noCD[isCKR2 ? 4 : 3])
		return;

	if (!isCKR2)
	{
		uint32_t ckr = getGameLayer()->currentPlayer->getCKR();
		ckr = ckr >= value ? ckr - value : 0;

		getGameLayer()->currentPlayer->setCKR(ckr);
		setCKRLose(false);
	}
	else
	{
		uint32_t ckr2 = getGameLayer()->currentPlayer->getCKR2();
		ckr2 = ckr2 >= value ? ckr2 - value : 0;

		getGameLayer()->currentPlayer->setCKR2(ckr2);
		setCKRLose(true);
	}
}

void HudLayer::setOugis(const string &name, Group group)
{
	if (!ougisLayer)
	{
		Ref *pObject;
		CCArray *childArray = getChildren();
		CCARRAY_FOREACH(childArray, pObject)
		{
			Node *object = (Node *)pObject;
			object->pauseSchedulerAndActions();
		}

		ougisLayer = Layer::create();
		int startPosY = 0;
		int startPosX = 0;
		int endPosX = 0;
		Sprite *CutBg;
		const char *cutPath1;
		const char *cutPath2;
		if (getGameLayer()->playerGroup == Group::Konoha)
		{
			cutPath1 = "CutBg.png";
			cutPath2 = "CutBg2.png";
		}
		else
		{
			cutPath1 = "CutBg2.png";
			cutPath2 = "CutBg.png";
		}

		bool isKonohaGroup = group == Group::Konoha;
		if (isKonohaGroup)
		{
			startPosY = 0;
			startPosX = -48;
			endPosX = 0;
			CutBg = Sprite::createWithSpriteFrameName(cutPath1);
			CutBg->setAnchorPoint(Vec2(0, 0));
		}
		else
		{
			startPosY = winSize.height / 2;
			startPosX = winSize.width + 48;
			endPosX = winSize.width;
			CutBg = Sprite::createWithSpriteFrameName(cutPath2);
			CutBg->setFlipX(true);
			CutBg->setAnchorPoint(Vec2(1, 0.5f));
		}

		CutBg->setPosition(Vec2(startPosX, startPosY));
		CutBg->runAction(MoveTo::create(0.3f, Vec2(endPosX, startPosY)));
		ougisLayer->addChild(CutBg);

		Vector<SpriteFrame *> spriteFrames;
		for (int i = 1; i <= 8; i++)
		{
			auto frame = getSpriteFrame("CutLine_{:02d}.png", i);
			spriteFrames.pushBack(frame);
		}

		auto tempAnimation = Animation::createWithSpriteFrames(spriteFrames, 0.1f);
		auto tempAction = Animate::create(tempAnimation);

		Sprite *CutLine = Sprite::createWithSpriteFrameName("CutLine_01.png");
		if (isKonohaGroup)
		{
			CutLine->setAnchorPoint(Vec2(0, 0));
			CutLine->setPosition(Vec2(-48, 0));
			CutLine->runAction(tempAction);
			CutLine->runAction(MoveTo::create(0.3f, Vec2(0, 0)));
		}
		else
		{
			CutLine->setFlipX(true);
			CutLine->setAnchorPoint(Vec2(1, 0.5f));
			CutLine->setPosition(Vec2(winSize.width + 48, winSize.height / 2));
			CutLine->runAction(tempAction);
			CutLine->runAction(MoveTo::create(0.3f, Vec2(winSize.width, winSize.height / 2)));
		}

		ougisLayer->addChild(CutLine);

		Sprite *CutLineUP = Sprite::createWithSpriteFrameName("CutLineUP.png");
		if (isKonohaGroup)
		{
			CutLineUP->setAnchorPoint(Vec2(0, 0));
			CutLineUP->setPosition(Vec2(-48, 2));
			CutLineUP->runAction(MoveTo::create(0.3f, Vec2(-1, 1)));
		}
		else
		{
			CutLineUP->setFlipX(true);
			CutLineUP->setAnchorPoint(Vec2(1, 0.5f));
			CutLineUP->setPosition(Vec2(winSize.width + 48, winSize.height / 2 + 2));
			CutLineUP->runAction(MoveTo::create(0.3f, Vec2(winSize.width + 1, winSize.height / 2 + 1)));
		}

		ougisLayer->addChild(CutLineUP);

		// #Assets: <Nama>_CutIn boleh dialias / digeser / diskala
		Vec2 cutOffset = Vec2(0, 0);
		Sprite *CutIn = AiCompat::createAssetSprite(format("{}_CutIn", name), &cutOffset);
		// Gambar tidak ada / Null: ougis tetap jalan tanpa gambar karakter
		if (CutIn && isKonohaGroup)
		{
			CutIn->setAnchorPoint(Vec2(0, 0));
			CutIn->setPosition(Vec2(-200 + cutOffset.x, 10 + cutOffset.y));
			CutIn->runAction(MoveTo::create(0.3f, Vec2(0 + cutOffset.x, 10 + cutOffset.y)));
		}
		else if (CutIn)
		{
			CutIn->setAnchorPoint(Vec2(1, 0));
			CutIn->setPosition(Vec2(winSize.width + 200 + cutOffset.x, winSize.height / 2 + 10 - CutBg->getContentSize().height / 2 + cutOffset.y));
			CutIn->runAction(MoveTo::create(0.3f, Vec2(winSize.width + cutOffset.x, winSize.height / 2 + 10 - CutBg->getContentSize().height / 2 + cutOffset.y)));
		}
		if (CutIn)
			ougisLayer->addChild(CutIn);

		Sprite *CutLineDown = Sprite::createWithSpriteFrameName("CutLineDown.png");
		if (isKonohaGroup)
		{
			CutLineDown->setAnchorPoint(Vec2(0, 0));
			CutLineDown->setPosition(Vec2(-48, 0));
			CutLineDown->runAction(MoveTo::create(0.3f, Vec2(0, 0)));
		}
		else
		{
			CutLineDown->setFlipX(true);
			CutLineDown->setAnchorPoint(Vec2(1, 0));
			CutLineDown->setPosition(Vec2(winSize.width + 48, winSize.height / 2 - CutBg->getContentSize().height / 2));
			CutLineDown->runAction(MoveTo::create(0.3f, Vec2(winSize.width, winSize.height / 2 - CutBg->getContentSize().height / 2)));
		}

		ougisLayer->addChild(CutLineDown);

		ougisLayer->setPosition(Vec2(0, 0));
		addChild(ougisLayer, -100);

		auto delay = DelayTime::create(1.0f);
		auto call = CallFunc::create(std::bind(&HudLayer::removeOugis, this));
		ougisLayer->runAction(newSequence(delay, call));
	}
}

void HudLayer::removeOugis()
{
	ougisLayer->removeFromParent();
	ougisLayer = nullptr;

	Ref *pObject;
	CCArray *childArray = getChildren();
	CCARRAY_FOREACH(childArray, pObject)
	{
		Node *object = (Node *)pObject;
		object->resumeSchedulerAndActions();
	}

	getGameLayer()->removeOugis();
}

void HudLayer::initSkillButtons()
{
	// TODO: For Ino ougi2 (Player can control other character's skills)
}

void HudLayer::setSkillButtons(bool isVisable)
{
	// skills
	skill1Button->setVisible(isVisable);
	skill2Button->setVisible(isVisable);
	skill3Button->setVisible(isVisable);
	skill4Button->setVisible(isVisable);
	skill5Button->setVisible(isVisable);
	// items
	item1Button->setVisible(isVisable);
	item2Button->setVisible(isVisable);
	item3Button->setVisible(isVisable);
	item4Button->setVisible(isVisable);
}

void HudLayer::updateSkillButtons()
{
	auto player = getGameLayer()->currentPlayer;
	if (!player)
		return;
	auto charName = player->getName();
	if (charName.length() == 0)
		return;

	// update avator
	Vec2 avatorOffset = Vec2(0, 0);
	auto avator = AiCompat::createAssetSprite(charName + "_avator", &avatorOffset);
	// RockLee tanpa gambar avatar sendiri memakai avatar Lee (kecuali diset "RockLee_avator = Null").
	if (!avator && player->formName() == HeroEnum::RockLee && !AiCompat::isNullAsset(charName + "_avator"))
		avator = AiCompat::createAssetSprite("Lee_avator", &avatorOffset);
	if (!avator)
		avator = createEmptyAvator(); // jangan tinggalkan avatar karakter sebelumnya
	if (gearMenuSprite)
	{
		gearMenuSprite->setNormalImage(avator);
		// Tinggi avatar tiap karakter berbeda: posisi harus selalu dihitung ulang. Kalau tidak,
		// balik dari RockLee ke Lee memakai posisi avatar kosong dan gambarnya keluar layar.
		if (gearMenu)
			gearMenu->setPosition(Vec2(avatorOffset.x, winSize.height - gearMenuSprite->getContentSize().height + avatorOffset.y));
	}

	auto cache = SpriteFrameCache::sharedSpriteFrameCache();
	SpriteFrame *frame;

#define updateButtonInfo(index)                                                    \
	frame = cache->spriteFrameByName(AiCompat::assetFrame(charName + "_skill" #index).c_str()); \
	if (!frame)                                                                    \
		frame = cache->spriteFrameByName((charName + "_skill" #index ".png").c_str()); \
	if (skill##index##Button)                                                      \
	{                                                                              \
		if (frame != nullptr)                                                      \
			setButtonFrame(skill##index##Button, frame);                          \
		skill##index##Button->setCD(player->_sAttackCD##index * 1000);             \
		skill##index##Button->_isColdChanged = true;                               \
	}

#define updateOugiButtonInfo(index)                                                \
	frame = cache->spriteFrameByName(AiCompat::assetFrame(charName + "_skill" #index).c_str()); \
	if (!frame)                                                                    \
		frame = cache->spriteFrameByName((charName + "_skill" #index ".png").c_str()); \
	if (skill##index##Button)                                                      \
	{                                                                              \
		if (frame != nullptr)                                                      \
			setButtonFrame(skill##index##Button, frame);                          \
		skill##index##Button->_isColdChanged = true;                               \
	}

	updateButtonInfo(1);
	updateButtonInfo(2);
	updateButtonInfo(3);
	updateOugiButtonInfo(4);
	updateOugiButtonInfo(5);
	updateSpecialSkillButtons();
}

void HudLayer::syncSkillCooldowns()
{
	auto player = getGameLayer()->currentPlayer;
	if (!player)
		return;
	if (skill1Button)
		skill1Button->setRemainingCooldown(player->getSkillCooldownRemainMs(1));
	if (skill2Button)
		skill2Button->setRemainingCooldown(player->getSkillCooldownRemainMs(2));
	if (skill3Button)
		skill3Button->setRemainingCooldown(player->getSkillCooldownRemainMs(3));
}

void HudLayer::addUIButton(ActionButton *button)
{
	if (!button)
		return;
	if (button->getTexture() == uiBatch->getTexture())
		uiBatch->addChild(button);
	else
		addChild(button, 1); // PNG lepas: teksturnya sendiri, tidak bisa di dalam batch UI.png
}

void HudLayer::setButtonFrame(ActionButton *button, SpriteFrame *frame)
{
	if (!button || !frame)
		return;
	if (button->getParent() == uiBatch && frame->getTexture() != uiBatch->getTexture())
	{
		// keluarkan dari batch (jangan cleanup agar aksi/ukuran tetap), pasang langsung di layer
		button->retain();
		button->removeFromParentAndCleanup(false);
		addChild(button, 1);
		button->release();
	}
	button->setDisplayFrame(frame);
}

void HudLayer::updateSpecialSkillButtons()
{
	auto currentPlayer = getGameLayer()->currentPlayer;
	if (currentPlayer == nullptr)
	{
		CCLOGERROR("Current player is null.");
		return;
	}

	skill1Button->setDoubleSkill(currentPlayer->_sAttack1isDouble);
	skill2Button->setDoubleSkill(currentPlayer->_sAttack2isDouble);
	skill3Button->setDoubleSkill(currentPlayer->_sAttack3isDouble);
	skill1Button->setCD(currentPlayer->_sAttackCD1 * 1000);
	skill2Button->setCD(currentPlayer->_sAttackCD2 * 1000);
	skill3Button->setCD(currentPlayer->_sAttackCD3 * 1000);
	skill1Button->_isColdChanged = true;
	skill2Button->_isColdChanged = true;
	skill3Button->_isColdChanged = true;
	if (skill1Button->_isLock)
		skill1Button->unLock();
	if (skill2Button->_isLock)
		skill2Button->unLock();
	if (skill3Button->_isLock)
		skill3Button->unLock();
}

void HudLayer::resetSkillButtons()
{
	skill1Button->reset();
	skill2Button->reset();
	skill3Button->reset();
	skill4Button->reset();
	skill5Button->reset();
}

// ===================== Mode Menu =====================

void HudLayer::onModeMenuClick(Ref *sender)
{
	if (_modeMenuLayer)
	{
		closeModeMenu();
		return;
	}
	_modeMenuLayer = ModeMenuLayer::create(this);
	if (_modeMenuLayer)
		addChild(_modeMenuLayer, 20000);
}

void HudLayer::closeModeMenu()
{
	if (!_modeMenuLayer)
		return;
	auto layer = _modeMenuLayer;
	_modeMenuLayer = nullptr;
	// dilepas di frame berikutnya supaya aman dipanggil dari dalam callback sentuhnya sendiri
	layer->runAction(CallFunc::create([layer]() { layer->removeFromParent(); }));
}

void HudLayer::addCoins(uint32_t amount)
{
	auto gameLayer = getGameLayer();
	auto player = gameLayer->currentPlayer;
	if (!player || amount == 0)
		return;

	player->addCoin(amount);
	gameLayer->getHudLayer()->coinLabel->setString(to_cstr((int)player->getCoin()));
}

// HP: max HP & HP pemain jadi sebesar value (dikunci bila hpLock = true). 0 = kembali normal.
void HudLayer::applyHp(int choice)
{
	auto gameLayer = getGameLayer();
	auto player = gameLayer ? gameLayer->currentPlayer : nullptr;
	if (!player || player->getState() == State::DEAD)
		return;

	s_hpChoice = choice;
	if (choice <= 0)
	{
		// matikan dulu kuncinya, lalu kembalikan max HP asli kalau sebelumnya diubah
		s_hpPreset = 0;
		if (s_hpOldMax != 0)
		{
			player->setMaxHPValue(s_hpOldMax, false);
			player->setHPValue(MIN(player->getHP(), s_hpOldMax));
			s_hpOldMax = 0;
		}
		if (choice < 0) // GodMode: HP saat ini dikunci
		{
			s_hpLock = true;
			s_hpPreset = player->getHP() > 0 ? player->getHP() : 1;
		}
		return;
	}
	const uint32_t value = (uint32_t)choice;

	if (s_hpOldMax == 0)
		s_hpOldMax = player->getMaxHP();
	s_hpLock = modMenuConfig().hpLock;
	s_hpPreset = value;
	player->setMaxHPValue(value, false);
	player->setHPValue(value);
}

void HudLayer::disableAutoAI()
{
	auto player = getGameLayer()->currentPlayer;
	_autoAIOn = false;
	if (!player || !player->_isAI)
		return;
	player->unschedule(schedule_selector(CharacterBase::setAI));
	player->_isAI = false;
	if (player->getState() == State::WALK)
		player->idle();
	_isAllButtonLocked = false;
}

void HudLayer::applyAIDelay(int delay)
{
	auto hud = getGameLayer()->getHudLayer();
	s_aiDelay = delay;
	hud->_idleTime = 0;
	if (delay < 0 && hud->_autoAIOn)
		hud->disableAutoAI();
}

// Dipanggil setiap ada input pemain (joystick / tombol).
void HudLayer::onPlayerInput()
{
	_idleTime = 0;
	if (_autoAIOn && s_aiDelay > 0)
		disableAutoAI(); // pemain main lagi -> AI berhenti, hitung mundur dari awal
}

// Label "Ai Mode" di atas HpBar player, tampil hanya saat AI Mode (ModMenu) mengendalikan.
static void updateAiModeLabel(CharacterBase *player, bool show)
{
	const int kTag = 0xA1;
	auto bar = player->_hpBar;
	if (!bar)
		return;

	auto node = bar->getChildByTag(kTag);
	if (!node)
	{
		if (!show)
			return;

		const char *kText = "Ai Mode";
		const char *kFont = "Fonts/Roboto-Medium.ttf";
		const float kFontSize = 32; // digambar besar lalu diperkecil agar tajam
		static const int kOff[8][2] = {{2, 0}, {-2, 0}, {0, 2}, {0, -2}, {2, 2}, {-2, 2}, {2, -2}, {-2, -2}};

		auto text = CCLabelTTF::create(kText, kFont, kFontSize);
		const Size textSize = text->getContentSize();
		node = Node::create();
		for (auto &o : kOff)
		{
			auto stroke = CCLabelTTF::create(kText, kFont, kFontSize);
			stroke->setColor(ccc3(0, 0, 0));
			stroke->setPosition(Vec2(o[0], o[1]));
			node->addChild(stroke);
		}
		node->addChild(text);

		// ukuran mengikuti HpBar: maks. 80% lebar bar dan tinggi 11
		const Size barSize = bar->getHPBottom()->getContentSize();
		node->setScale(std::min(barSize.width * 0.8f / textSize.width, 11.0f / textSize.height));
		node->setPosition(Vec2(barSize.width / 2, barSize.height + 6));
		bar->addChild(node, 2, kTag);
	}
	node->setVisible(show);
}

void HudLayer::updateAutoAI(float dt)
{
	auto gameLayer = getGameLayer();
	auto player = gameLayer ? gameLayer->currentPlayer : nullptr;
	if (!player)
		return;

	if (_autoAIOn && !player->_isAI)
		_autoAIOn = false; // AI dihentikan oleh sistem lain

	updateAiModeLabel(player, _autoAIOn);
	updateTeamNoCD();

	if (s_aiDelay < 0 || gameLayer->_isPause || player->_isAI || player->_isControlled || player->getState() == State::DEAD)
		return;

	if (_joyHeld || _atkHeld)
	{
		_idleTime = 0;
		return;
	}

	_idleTime += dt;
	if (_idleTime >= (float)s_aiDelay)
	{
		player->unschedule(schedule_selector(CharacterBase::setAI)); // cegah jadwal ganda
		player->doAI();
		_isAllButtonLocked = false;
		_autoAIOn = true;
	}
}

vector<Hero *> HudLayer::modHeroes(bool enemy)
{
	vector<Hero *> list;
	auto gameLayer = getGameLayer();
	auto me = gameLayer ? gameLayer->currentPlayer : nullptr;
	if (!me)
		return list;
	for (auto hero : gameLayer->_CharacterArray)
	{
		if (hero != me && hero->isCom() && (hero->getGroup() != me->getGroup()) == enemy)
			list.push_back(hero);
	}
	return list;
}

void HudLayer::applyHeroHp(Hero *hero, int choice)
{
	hero->_modHpChoice = choice;
	hero->_modHpPreset = 0;
	if (hero->_modHpOldMax != 0)
	{
		hero->setMaxHPValue(hero->_modHpOldMax, false);
		hero->setHPValue(MIN(hero->getHP(), hero->_modHpOldMax));
		hero->_modHpOldMax = 0;
	}
	if (choice == 0)
		return;
	if (choice < 0) // GodMode: kunci HP sekarang (penuh bila sedang mati)
	{
		hero->_modHpLock = true;
		hero->_modHpPreset = hero->getState() == State::DEAD || hero->getHP() == 0 ? hero->getMaxHP() : hero->getHP();
		return;
	}
	hero->_modHpOldMax = hero->getMaxHP();
	hero->_modHpLock = modMenuConfig().hpLock;
	hero->_modHpPreset = (uint32_t)choice;
	hero->setMaxHPValue((uint32_t)choice, false);
	if (hero->getState() != State::DEAD)
		hero->setHPValue((uint32_t)choice);
}

// Dipanggil tiap tik: buka lagi skill / item rekan yang dibuat tanpa cooldown.
void HudLayer::updateTeamNoCD()
{
	for (auto hero : modHeroes(false))
	{
		const uint32_t mask = hero->_modNoCD;
		if (mask == 0)
			continue;
		if (mask & (1 << 0))
			hero->_isCanSkill1 = true;
		if (mask & (1 << 1))
			hero->_isCanSkill2 = true;
		if (mask & (1 << 2))
			hero->_isCanSkill3 = true;
		if (mask & (1 << 3))
		{
			hero->_isCanOugis1 = true;
			hero->setCKR(45000);
		}
		if (mask & (1 << 4))
		{
			hero->_isCanOugis2 = true;
			hero->setCKR2(50000);
		}
		if (mask & (1 << 5))
			hero->_isCanItem1 = true;
		// Item2-4 = gear ke-1 s/d ke-3 yang dimiliki rekan itu
		int slot = 0;
		for (auto gear : hero->getGearArray())
		{
			if (slot < 3 && (mask & (1 << (6 + slot))))
			{
				if (gear == GearType::Gear00)
					hero->_isCanGear00 = true;
				else if (gear == GearType::Gear03)
					hero->_isCanGear03 = true;
				else if (gear == GearType::Gear06)
					hero->_isCanGear06 = true;
			}
			++slot;
		}
	}
}

void HudLayer::applyNoCD(int idx, bool on)
{
	if (idx < 0 || idx >= 9)
		return;
	s_noCD[idx] = on;
	if (!on)
		return;

	auto gameLayer = getGameLayer();
	auto player = gameLayer->currentPlayer;
	auto hud = gameLayer->getHudLayer();
	ActionButton *buttons[9] = {hud->skill1Button, hud->skill2Button, hud->skill3Button, hud->skill4Button, hud->skill5Button,
								hud->item1Button, hud->getItem2Button(), hud->getItem3Button(), hud->getItem4Button()};

	if (player)
	{
		switch (idx)
		{
		case 0:
			player->unschedule(schedule_selector(CharacterBase::enableSkill1));
			player->_isCanSkill1 = true;
			break;
		case 1:
			player->unschedule(schedule_selector(CharacterBase::enableSkill2));
			player->_isCanSkill2 = true;
			break;
		case 2:
			player->unschedule(schedule_selector(CharacterBase::enableSkill3));
			player->_isCanSkill3 = true;
			break;
		case 3:
		case 4:
			// Buka kunci ougis walaupun level belum cukup (urutan sama dengan saat naik level)
			if (buttons[idx] && buttons[idx]->lockLabel1)
			{
				hud->setCKRLose(idx == 4);
				gameLayer->removeOugisMark(idx == 3 ? 1 : 2);
			}
			if (idx == 3)
				player->_isCanOugis1 = true;
			else
				player->_isCanOugis2 = true;

			// Chakra langsung diisi penuh. Saat opsi dimatikan tetap penuh, lalu berkurang seperti biasa.
			if (idx == 3)
				player->setCKR(45000);
			else
				player->setCKR2(50000);
			hud->setCKRLose(idx == 4);
			// Bila tombol baru saja terbuka, bar chakranya dibuat setelah animasi: perbarui sekali lagi
			hud->runAction(newSequence(DelayTime::create(0.6f),
									   CallFunc::create(std::bind(&HudLayer::setCKRLose, hud, idx == 4))));
			break;
		default:
			break;
		}
	}

	// buang cooldown yang sedang berjalan (skill01-03 & item)
	if (idx != 3 && idx != 4 && buttons[idx])
		buttons[idx]->reset();
}

void HudLayer::onScoreBoardClick()
{
	if (_scoreBoardLayer)
	{
		closeScoreBoard();
		return;
	}
	_scoreBoardLayer = ScoreBoardLayer::create(this);
	if (_scoreBoardLayer)
		addChild(_scoreBoardLayer, 20000);
}

void HudLayer::closeScoreBoard()
{
	if (!_scoreBoardLayer)
		return;
	auto layer = _scoreBoardLayer;
	_scoreBoardLayer = nullptr;
	layer->removeFromParent();
}
