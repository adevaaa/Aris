#pragma once
#include "HudLayer.h"
#include "GameLayer.h"
#include "CharacterBase.h"
#include "Systems/AiCompat.hpp"

// Area sentuh transparan di atas angka total kill "Konoha : Akatsuki" di HUD.
// Tap pada area ini -> menjalankan onTap (buka papan skor). Di luar area, sentuhan tidak diganggu.
// Header-only supaya tidak perlu mengubah file build.
class ScoreTapArea : public Node, public CCTouchDelegate
{
public:
	static ScoreTapArea *create(const CCRect &rect, const std::function<void()> &onTap)
	{
		auto n = new ScoreTapArea();
		if (n && n->Node::init())
		{
			n->_rect = rect;
			n->_onTap = onTap;
			n->autorelease();
			return n;
		}
		delete n;
		return nullptr;
	}

	void onEnter()
	{
		Node::onEnter();
		// -129: lebih dulu dari Menu biasa (-128), di bawah popup (-200).
		Director::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -129, true);
	}

	void onExit()
	{
		Director::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
		Node::onExit();
	}

	bool ccTouchBegan(Touch *touch, Event *event)
	{
		if (!getParent() || !isVisible())
			return false;
		return _rect.containsPoint(getParent()->convertTouchToNodeSpace(touch));
	}

	void ccTouchEnded(Touch *touch, Event *event)
	{
		if (!getParent())
			return;
		if (_rect.containsPoint(getParent()->convertTouchToNodeSpace(touch)) && _onTap)
			_onTap();
	}

private:
	CCRect _rect;
	std::function<void()> _onTap;
};

// Papan skor di tengah layar saat game berjalan: list_bg Konoha (kiri) dan list_bg Akatsuki (kanan),
// masing-masing berisi avatar kecil, Kills, Dead, Frogs, dan gear -- sama seperti layar Result,
// tetapi datanya diperbarui langsung selama pertandingan.
// Tap icon karakter -> kamera melihat karakter itu (kontrol tidak pindah), lalu papan skor menutup.
// Tap di tempat lain -> menutup.
class ScoreBoardLayer : public Layer
{
public:
	static ScoreBoardLayer *create(HudLayer *hud)
	{
		auto layer = new ScoreBoardLayer();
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

		auto dim = LayerColor::create(ccc4(0, 0, 0, 140), winSize.width, winSize.height);
		addChild(dim, 0);

		auto probe = Sprite::createWithSpriteFrameName("list_bg.png");
		_listW = probe->getContentSize().width;
		_listH = probe->getContentSize().height;

		// Satu list_bg = 5 baris. Chaos (10 VS 10): tiap tim punya DUA list_bg (Konoha + Konoha2 di kiri,
		// Akatsuki + Akatsuki2 di kanan) dan semuanya diskalakan supaya muat di layar.
		int konohaTotal = 0, akatsukiTotal = 0;
		if (auto gameLayer = getGameLayer())
		{
			for (auto hero : gameLayer->_CharacterArray)
			{
				if (hero->isClone() || hero->isSummon() || hero->isKugutsu() || hero->isGuardian())
					continue;
				if (hero->isKonohaGroup())
					konohaTotal++;
				else
					akatsukiTotal++;
			}
		}
		_listsPerTeam = std::max(konohaTotal, akatsukiTotal) > kRowsPerList ? 2 : 1;

		const float gap = 12.0f;
		const float innerGap = 2.0f;
		_scale = 1.0f;
		if (_listsPerTeam > 1)
		{
			// list ditumpuk ke bawah (Konoha di atas Konoha2, Akatsuki di atas Akatsuki2)
			const float usableH = winSize.height - 16.0f - innerGap * (_listsPerTeam - 1);
			_scale = std::max(0.4f, std::min(1.0f, usableH / (_listH * _listsPerTeam)));
		}
		const float scaledW = _listW * _scale;
		const float scaledH = _listH * _scale;
		const float totalW = scaledW * 2 + gap;
		const float konohaX = winSize.width / 2 - totalW / 2;
		const float akatsukiX = konohaX + scaledW + gap;
		const float stackH = scaledH * _listsPerTeam + innerGap * (_listsPerTeam - 1);
		const float bottomY = winSize.height / 2 - stackH / 2;

		for (int team = 0; team < 2; team++)
		{
			for (int k = 0; k < _listsPerTeam; k++)
			{
				const float x = team == 0 ? konohaX : akatsukiX;
				const float y = bottomY + (_listsPerTeam - 1 - k) * (scaledH + innerGap);
				auto bg = Sprite::createWithSpriteFrameName("list_bg.png");
				bg->setAnchorPoint(Vec2(0, 0));
				bg->setScale(_scale);
				bg->setPosition(Vec2(x, y));
				addChild(bg, 1);
				_listX[team][k] = x;
				_listY[team][k] = y;
			}
		}

		_content = Node::create();
		addChild(_content, 2);
		refresh(0);
		schedule(schedule_selector(ScoreBoardLayer::refresh), 0.5f); // data hidup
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

	// Popup menelan semua sentuhan; tap di mana saja menutup (tap icon juga memindah POV).
	bool ccTouchBegan(Touch *touch, Event *event) { return !_closing; }

	void ccTouchEnded(Touch *touch, Event *event)
	{
		if (_closing)
			return;
		_closing = true;
		selectView(convertTouchToNodeSpace(touch));
		SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/select.ogg");
		_hud->closeScoreBoard();
	}

private:
	HudLayer *_hud = nullptr;
	Node *_content = nullptr;
	bool _closing = false;
	static constexpr int kRowsPerList = 5;
	float _listW = 0, _listH = 0;
	float _scale = 1.0f;
	int _listsPerTeam = 1;
	float _listX[2][2] = {{0, 0}, {0, 0}}; // [tim 0 Konoha / 1 Akatsuki][list atas / list bawah]
	float _listY[2][2] = {{0, 0}, {0, 0}};
	std::vector<std::pair<CCRect, CharacterBase *>> _iconAreas; // area sentuh icon, koordinat layer

	void selectView(const Vec2 &p)
	{
		auto gameLayer = getGameLayer();
		if (!gameLayer)
			return;
		for (auto &area : _iconAreas)
		{
			if (!area.first.containsPoint(p))
				continue;
			for (auto hero : gameLayer->_CharacterArray)
			{
				if (hero == area.second)
				{
					gameLayer->setViewChar(hero);
					return;
				}
			}
			return;
		}
	}

	// Gambar ulang isi kedua list (urutan sama seperti layar Result).
	void refresh(float)
	{
		_content->removeAllChildren();
		_iconAreas.clear();
		auto gameLayer = getGameLayer();
		if (!gameLayer)
			return;

		int konohaIndex = 0, akatsukiIndex = 0;
		for (auto hero : gameLayer->_CharacterArray)
		{
			if (hero->isClone() || hero->isSummon() || hero->isKugutsu() || hero->isGuardian())
				continue;

			const bool konoha = hero->isKonohaGroup();
			int &teamIndex = konoha ? konohaIndex : akatsukiIndex;
			const int listIdx = std::min(teamIndex / kRowsPerList, _listsPerTeam - 1);
			const int row = teamIndex - listIdx * kRowsPerList;
			teamIndex++;

			// Isi tiap list: koordinat lokal dalam Node berskala (baris pertama sama seperti Result:
			// 104 di atas dasar list, tiap baris turun 25)
			auto listNode = Node::create();
			listNode->setPosition(Vec2(_listX[konoha ? 0 : 1][listIdx], _listY[konoha ? 0 : 1][listIdx]));
			listNode->setScale(_scale);
			_content->addChild(listNode, 1);

			const float posX = 0;
			const float posY = 104 - row * 25;

			auto avatar = AiCompat::createAssetSprite(format("{}_small", hero->getName()));
			if (!avatar)
				avatar = Sprite::createWithSpriteFrameName(format("{}_small.png", hero->getName()).c_str());
			if (!avatar)
				avatar = Sprite::create(); // gambar tidak ada: kosong, jangan crash
			avatar->setAnchorPoint(Vec2(0, 0));
			avatar->setPosition(Vec2(posX, posY));
			listNode->addChild(avatar, 1);

			const float iconW = avatar->getContentSize().width * avatar->getScale() * _scale;
			const float iconH = avatar->getContentSize().height * avatar->getScale() * _scale;
			_iconAreas.push_back({CCRect(listNode->getPositionX() + posX * _scale,
										 listNode->getPositionY() + posY * _scale, iconW, iconH),
								  hero});

			const float midY = posY + avatar->getContentSize().height * avatar->getScale() / 2;
			addNum(listNode, to_cstr(hero->getKillNum()), posX + 44, midY);
			addNum(listNode, to_cstr(hero->_deadNum), posX + 68, midY);
			addNum(listNode, to_cstr(hero->_flogNum), posX + 94, midY);

			int j = 0;
			for (auto gear : hero->getGearArray())
			{
				auto icon = Sprite::createWithSpriteFrameName(format("gear_{:02d}.png", (int)gear).c_str());
				icon->setPosition(Vec2(posX + 94 + 22 + j * 19, midY - 1));
				icon->setScale(0.5f);
				listNode->addChild(icon, 1);
				j++;
			}
		}
	}

	void addNum(Node *parent, const char *text, float x, float y)
	{
		auto label = CCLabelBMFont::create(text, Fonts::Default);
		label->setScale(0.3f);
		label->setPosition(Vec2(x, y));
		parent->addChild(label, 1);
	}
};
