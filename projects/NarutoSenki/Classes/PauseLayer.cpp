#include "PauseLayer.h"
#include "GameLayer.h"

namespace
{
// Teks dengan gradasi atas-bawah (warna diset langsung di titik sudut sprite)
class GradientLabel : public CCLabelTTF
{
public:
	static GradientLabel *create(const char *text, float size, const ccColor3B &top, const ccColor3B &bottom)
	{
		auto label = new GradientLabel();
		if (!label->initWithString(text, "Fonts/njNaruto.ttf", size))
		{
			delete label;
			return nullptr;
		}
		label->autorelease();
		label->m_sQuad.tl.colors = label->m_sQuad.tr.colors = ccc4(top.r, top.g, top.b, 255);
		label->m_sQuad.bl.colors = label->m_sQuad.br.colors = ccc4(bottom.r, bottom.g, bottom.b, 255);
		return label;
	}
};

// Gaya tulisan seperti Resume: blur tipis, stroke gelap, lalu isi bergradasi
CCNode *createAiText(const char *text, bool isOn)
{
	const float kSize = 18;
	auto node = CCNode::create();
	auto fill = isOn ? GradientLabel::create(text, kSize, ccc3(255, 238, 150), ccc3(240, 118, 35))
					 : GradientLabel::create(text, kSize, ccc3(255, 255, 255), ccc3(160, 160, 160));
	const auto size = fill->getContentSize();
	node->setContentSize(CCSizeMake(size.width + 8, size.height + 8));
	const Vec2 center = Vec2(size.width / 2 + 4, size.height / 2 + 4);

	static const float kDirs[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {0.7f, 0.7f}, {-0.7f, 0.7f}, {0.7f, -0.7f}, {-0.7f, -0.7f}};
	auto addRing = [&](float radius, const ccColor3B &color, GLubyte opacity) {
		for (const auto &d : kDirs)
		{
			auto copy = CCLabelTTF::create(text, "Fonts/njNaruto.ttf", kSize);
			copy->setColor(color);
			copy->setOpacity(opacity);
			copy->setPosition(Vec2(center.x + d[0] * radius, center.y + d[1] * radius));
			node->addChild(copy);
		}
	};
	addRing(2.6f, ccc3(0, 0, 0), 50);	 // blur
	addRing(1.3f, ccc3(45, 18, 8), 255); // stroke

	fill->setPosition(center);
	node->addChild(fill);
	return node;
}
} // namespace

bool PauseLayer::init(RenderTexture *snapshoot)
{
	if (!Layer::init())
		return false;

	SimpleAudioEngine::sharedEngine()->stopAllEffects();
	SimpleAudioEngine::sharedEngine()->pauseAllEffects();
	SimpleAudioEngine::sharedEngine()->pauseBackgroundMusic();

	Texture2D *bgTexture = snapshoot->getSprite()->getTexture();
	Sprite *bg = Sprite::createWithTexture(bgTexture);
	bg->setAnchorPoint(Vec2(0, 0));
	bg->setFlipY(true);
	addChild(bg, 0);

	Layer *blend = LayerColor::create(ccc4(0, 0, 0, 150), winSize.width, winSize.height);
	addChild(blend, 1);

	//produce the menu_bar
	Sprite *menu_bar_b = Sprite::create("menu_bar2.png");
	menu_bar_b->setAnchorPoint(Vec2(0, 0));
	FULL_SCREEN_SPRITE(menu_bar_b);
	addChild(menu_bar_b, 2);

	Sprite *menu_bar_t = Sprite::create("menu_bar3.png");
	menu_bar_t->setAnchorPoint(Vec2(0, 0));
	menu_bar_t->setPosition(Vec2(0, winSize.height - menu_bar_t->getContentSize().height));
	FULL_SCREEN_SPRITE(menu_bar_t);
	addChild(menu_bar_t, 2);

	Sprite *pause_title = Sprite::createWithSpriteFrameName("pause_title.png");
	pause_title->setAnchorPoint(Vec2(0, 0));
	pause_title->setPosition(Vec2(2, winSize.height - pause_title->getContentSize().height - 2));
	addChild(pause_title, 3);

	MenuItem *resume_btn = MenuItemSprite::create(Sprite::createWithSpriteFrameName("resume.png"), nullptr, nullptr, this, menu_selector(PauseLayer::onResume));
	MenuItem *btm_btn = MenuItemSprite::create(Sprite::createWithSpriteFrameName("btm.png"), nullptr, nullptr, this, menu_selector(PauseLayer::onBackToMenu));

	pauseMenu = Menu::create(resume_btn, btm_btn, nullptr);
	pauseMenu->alignItemsVerticallyWithPadding(26);
	pauseMenu->setPosition(Vec2(winSize.width / 2, winSize.height / 2 + 30));
	addChild(pauseMenu, 3);

	Sprite *surrender_text = Sprite::createWithSpriteFrameName("surrender_tips.png");
	surrender_text->setPosition(Vec2(winSize.width / 2, winSize.height / 2 - 23));
	addChild(surrender_text, 4);

	bgm_btn = MenuItemSprite::create(Sprite::createWithSpriteFrameName("bgm_on.png"), Sprite::createWithSpriteFrameName("bgm_off.png"), nullptr, this, menu_selector(PauseLayer::onBGM));
	voice_btn = MenuItemSprite::create(Sprite::createWithSpriteFrameName("voice_on.png"), Sprite::createWithSpriteFrameName("voice_off.png"), nullptr, this, menu_selector(PauseLayer::onVoice));
	soundMenu = Menu::create(bgm_btn, voice_btn, nullptr);
	soundMenu->alignItemsHorizontallyWithPadding(25);
	soundMenu->setPosition(Vec2(pauseMenu->getPositionX(), pauseMenu->getPositionY() - 80));
	addChild(soundMenu, 4);

	pre_btn = MenuItemSprite::create(Sprite::createWithSpriteFrameName("preload_on.png"), Sprite::createWithSpriteFrameName("preload_off.png"), nullptr, this, menu_selector(PauseLayer::onPreload));
	preMenu = Menu::create(pre_btn, nullptr);
	preMenu->alignItemsHorizontallyWithPadding(25);
	preMenu->setPosition(Vec2(pauseMenu->getPositionX(), preMenu->getPositionY() - 84));
	addChild(preMenu, 4);

	// AI Enemy di kiri Preload, AI Team di kanannya
	enemyAi_btn = MenuItemSprite::create(createAiText("AI Enemy", true), createAiText("AI Enemy", false), nullptr, this, menu_selector(PauseLayer::onEnemyAi));
	teamAi_btn = MenuItemSprite::create(createAiText("AI Team", true), createAiText("AI Team", false), nullptr, this, menu_selector(PauseLayer::onTeamAi));
	const float preHalf = pre_btn->getContentSize().width / 2 + 14;
	enemyAi_btn->setPosition(Vec2(pre_btn->getPositionX() - preHalf - enemyAi_btn->getContentSize().width / 2, pre_btn->getPositionY()));
	teamAi_btn->setPosition(Vec2(pre_btn->getPositionX() + preHalf + teamAi_btn->getContentSize().width / 2, pre_btn->getPositionY()));
	preMenu->addChild(enemyAi_btn);
	preMenu->addChild(teamAi_btn);
	if (!getGameLayer()->_isEnemyAiOn)
		enemyAi_btn->selected();
	if (!getGameLayer()->_isTeamAiOn)
		teamAi_btn->selected();

	if (UserDefault::sharedUserDefault()->getBoolForKey("isBGM") == false)
	{
		bgm_btn->selected();
	}
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice") == false)
	{
		voice_btn->selected();
	}

	if (UserDefault::sharedUserDefault()->getBoolForKey("isPreload") == false)
	{
		pre_btn->selected();
	}

	return true;
}

void PauseLayer::onBGM(Ref *sender)
{
	if (UserDefault::sharedUserDefault()->getBoolForKey("isBGM") == true)
	{
		UserDefault::sharedUserDefault()->setBoolForKey("isBGM", false);
		bgm_btn->selected();
	}
	else
	{
		UserDefault::sharedUserDefault()->setBoolForKey("isBGM", true);
		bgm_btn->unselected();
	}
}

void PauseLayer::onVoice(Ref *sender)
{
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice") == true)
	{
		UserDefault::sharedUserDefault()->setBoolForKey("isVoice", false);
		voice_btn->selected();
	}
	else
	{
		UserDefault::sharedUserDefault()->setBoolForKey("isVoice", true);
		voice_btn->unselected();
	}
}

void PauseLayer::onPreload(Ref *sender)
{
	if (UserDefault::sharedUserDefault()->getBoolForKey("isPreload") == true)
	{
		UserDefault::sharedUserDefault()->setBoolForKey("isPreload", false);
		pre_btn->selected();
	}
	else
	{
		UserDefault::sharedUserDefault()->setBoolForKey("isPreload", true);
		pre_btn->unselected();
	}
}

void PauseLayer::onEnemyAi(Ref *sender)
{
	bool &isOn = getGameLayer()->_isEnemyAiOn;
	isOn = !isOn;
	if (isOn)
		enemyAi_btn->unselected();
	else
		enemyAi_btn->selected();
}

void PauseLayer::onTeamAi(Ref *sender)
{
	bool &isOn = getGameLayer()->_isTeamAiOn;
	isOn = !isOn;
	if (isOn)
		teamAi_btn->unselected();
	else
		teamAi_btn->selected();
}

void PauseLayer::onResume(Ref *sender)
{
	if (UserDefault::sharedUserDefault()->getBoolForKey("isBGM"))
	{
		SimpleAudioEngine::sharedEngine()->resumeBackgroundMusic();
	}
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
	{
		SimpleAudioEngine::sharedEngine()->resumeAllEffects();
	}

	Director::sharedDirector()->popScene();
	getGameLayer()->_isPause = false;
}

void PauseLayer::onBackToMenu(Ref *sender)
{
	pauseMenu->setVisible(false);
	soundMenu->setVisible(false);
	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/select.ogg");
	exitLayer = Layer::create();

	Sprite *exit_bg = Sprite::createWithSpriteFrameName("confirm_bg.png");
	exit_bg->setPosition(Vec2(winSize.width / 2, winSize.height / 2));

	Sprite *comfirm_title = Sprite::createWithSpriteFrameName("confirm_title.png");
	comfirm_title->setPosition(Vec2(winSize.width / 2, winSize.height / 2 + 38));

	Sprite *surrender_text = Sprite::createWithSpriteFrameName("surrender_text.png");
	surrender_text->setPosition(Vec2(winSize.width / 2, winSize.height / 2 + 8));

	MenuItem *yes_btn = MenuItemSprite::create(Sprite::createWithSpriteFrameName("yes_btn1.png"), Sprite::createWithSpriteFrameName("yes_btn2.png"), this, menu_selector(PauseLayer::onLeft));
	MenuItem *no_btn = MenuItemSprite::create(Sprite::createWithSpriteFrameName("no_btn1.png"), Sprite::createWithSpriteFrameName("no_btn2.png"), this, menu_selector(PauseLayer::onCancel));

	Menu *confirm_menu = Menu::create(yes_btn, no_btn, nullptr);
	confirm_menu->alignItemsHorizontallyWithPadding(24);
	confirm_menu->setPosition(Vec2(winSize.width / 2, winSize.height / 2 - 30));

	exitLayer->addChild(exit_bg, 1);
	exitLayer->addChild(confirm_menu, 2);
	exitLayer->addChild(comfirm_title, 2);
	exitLayer->addChild(surrender_text, 2);
	addChild(exitLayer, 500);
}

void PauseLayer::onLeft(Ref *sender)
{
	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/confirm.ogg");
	getGameLayer()->_isSurrender = true;
	Director::sharedDirector()->popScene();

	getGameLayer()->_isPause = false;
}

void PauseLayer::onCancel(Ref *sender)
{
	pauseMenu->setVisible(true);
	soundMenu->setVisible(true);
	SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/cancel.ogg");
	exitLayer->removeFromParent();
}

PauseLayer *PauseLayer::create(RenderTexture *snapshoot)
{
	PauseLayer *pl = new PauseLayer();
	if (pl && pl->init(snapshoot))
	{
		pl->autorelease();
		return pl;
	}
	else
	{
		delete pl;
		return nullptr;
	}
}
