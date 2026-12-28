#include "PauseLayer.h"
#include "GameLayer.h"
#include "Systems/MirrorShadowSystem.hpp"

namespace
{
	const char *kShadowFont = "Fonts/njNaruto.ttf";

	struct ShadowStyle
	{
		ccColor3B top, bottom, stroke;
		const char *line1, *line2;
	};

	// urutan sama dengan MirrorShadow::kModeMask
	const ShadowStyle kStyles[] = {
		{ccc3(220, 220, 220), ccc3(110, 110, 110), ccc3(35, 35, 35), nullptr, nullptr},
		{ccc3(255, 232, 140), ccc3(240, 105, 45), ccc3(65, 22, 5), "Semua", nullptr},
		{ccc3(215, 255, 150), ccc3(40, 165, 60), ccc3(8, 50, 15), "Karakter", nullptr},
		{ccc3(180, 240, 255), ccc3(40, 110, 230), ccc3(8, 25, 70), "Karakter, Mon, Bullet", nullptr},
		{ccc3(235, 200, 255), ccc3(140, 60, 210), ccc3(40, 8, 65), "Karakter, Mon, Bullet,", "Kugutsu, Kuchiyose"},
		{ccc3(255, 185, 150), ccc3(215, 35, 35), ccc3(65, 5, 5), "Karakter, Kugutsu,", "Kuchiyose, Flog"},
		{ccc3(255, 210, 235), ccc3(230, 60, 150), ccc3(70, 5, 40), "Karakter, Flog", nullptr},
	};

	void addCopy(Node *parent, const char *text, float size, const Vec2 &pos, const ccColor3B &color, GLubyte opacity)
	{
		auto label = CCLabelTTF::create(text, kShadowFont, size);
		label->setColor(color);
		label->setOpacity(opacity);
		label->setPosition(pos);
		parent->addChild(label);
	}

	// glow lembut + stroke gelap + gradasi atas-bawah (seperti gambar "Resume")
	void addFancyText(Node *parent, const char *text, float size, const Vec2 &pos, const ShadowStyle &st)
	{
		const float stroke = size > 20 ? 2.0f : 1.2f;
		static const float kDir[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {.7f, .7f}, {-.7f, .7f}, {.7f, -.7f}, {-.7f, -.7f}};

		for (auto &d : kDir)
			addCopy(parent, text, size, Vec2(pos.x + d[0] * stroke * 2, pos.y + d[1] * stroke * 2), st.bottom, 35);
		for (auto &d : kDir)
			addCopy(parent, text, size, Vec2(pos.x + d[0] * stroke, pos.y + d[1] * stroke), st.stroke, 255);

		// gradasi: teks dipotong menjadi pita mendatar, tiap pita punya warna sendiri
		const int kBands = 12;
		for (int i = 0; i < kBands; i++)
		{
			auto band = CCLabelTTF::create(text, kShadowFont, size);
			const Size full = band->getContentSize();
			const float h = full.height / kBands;
			band->setTextureRect(Rect(0, h * i, full.width, h));

			const float t = (float)i / (kBands - 1);
			band->setColor(ccc3((GLubyte)(st.top.r + (st.bottom.r - st.top.r) * t),
								(GLubyte)(st.top.g + (st.bottom.g - st.top.g) * t),
								(GLubyte)(st.top.b + (st.bottom.b - st.top.b) * t)));
			band->setPosition(Vec2(pos.x, pos.y + full.height / 2 - h * (i + 0.5f)));
			parent->addChild(band);
		}
	}
}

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

	auto probe = CCLabelTTF::create("Shadows ON", kShadowFont, 19);
	auto hit = Sprite::create(); // area sentuh seukuran teks
	hit->setContentSize(Size(probe->getContentSize().width + 12, probe->getContentSize().height + 8));
	shadow_btn = MenuItemSprite::create(hit, nullptr, nullptr, this, menu_selector(PauseLayer::onShadows));
	shadowMenu = Menu::create(shadow_btn, nullptr);
	shadowMenu->setPosition(Vec2(pauseMenu->getPositionX(), winSize.height / 2 - 80));
	addChild(shadowMenu, 4);
	refreshShadowButton();

	if (UserDefault::sharedUserDefault()->getBoolForKey("isBGM") == false)
	{
		bgm_btn->selected();
	}
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice") == false)
	{
		voice_btn->selected();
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

void PauseLayer::onShadows(Ref *sender)
{
	MirrorShadow::nextMode();
	refreshShadowButton();
}

void PauseLayer::refreshShadowButton()
{
	const ShadowStyle &st = kStyles[MirrorShadow::mode()];
	const Size sz = shadow_btn->getContentSize();
	const float x = sz.width / 2;

	// JANGAN removeAllChildren(): gambar "hit" (normal image) juga child tombol ini.
	// Kalau ikut terhapus, menekan tombol mengakses pointer mati -> force close.
	const int kTextTag = 100;
	shadow_btn->removeChildByTag(kTextTag, true);

	auto text = Node::create();
	shadow_btn->addChild(text, 1, kTextTag);

	addFancyText(text, "Shadows ON", 19, Vec2(x, sz.height / 2), st);
	if (st.line1)
		addFancyText(text, st.line1, 11, Vec2(x, -4), st);
	if (st.line2)
		addFancyText(text, st.line2, 11, Vec2(x, -16), st);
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
	shadowMenu->setVisible(false);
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
	shadowMenu->setVisible(true);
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
