#pragma once
#include "Defines.h"
#include "GameLayer.h"

// Geser map lewat minimap (di atas timer), lepas = kembali ke hero.
// Ketuk minimap tanpa digeser = pause, seperti sebelumnya.
class CameraPanLayer : public Layer
{
public:
	static CameraPanLayer *create(GameLayer *game)
	{
		auto layer = new CameraPanLayer();
		layer->_game = game;
		layer->init();
		layer->autorelease();
		return layer;
	}

protected:
	// ubah ke -1.0f kalau arah geser mau dibalik
	static constexpr float kDirection = 1.0f;
	static constexpr float kDragThreshold = 6.0f; // geser kurang dari ini = ketuk (pause)

	GameLayer *_game = nullptr;
	CCRect _miniRect;
	bool _touching = false;
	bool _dragging = false;
	float _startX = 0;
	float _lastX = 0;

	void onEnter()
	{
		Layer::onEnter();
		// minimap menempel di pojok kanan atas layar
		const Size sz = Sprite::createWithSpriteFrameName("minimap_bg.png")->getContentSize();
		_miniRect = CCRect(winSize.width - sz.width, winSize.height - sz.height, sz.width, sz.height);
		// -129: lebih dulu dari tombol pause minimap (Menu = -128)
		Director::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -129, true);
	}

	void onExit()
	{
		release_();
		Director::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
		Layer::onExit();
	}

	bool ccTouchBegan(Touch *touch, Event *event)
	{
		// getLocation = koordinat layar, tidak ikut zoom / posisi kamera
		if (_touching || !_miniRect.containsPoint(touch->getLocation()))
			return false;
		_touching = true;
		_dragging = false;
		_startX = _lastX = touch->getLocation().x;
		return true;
	}

	void ccTouchMoved(Touch *touch, Event *event)
	{
		const float x = touch->getLocation().x;
		if (!_dragging && fabsf(x - _startX) < kDragThreshold)
			return;
		_dragging = true;
		// geser selebar minimap = geser selebar map
		const float mapW = _game->currentMap->getMapSize().width * _game->currentMap->getTileSize().width;
		_game->_camPanX += (x - _lastX) * kDirection * mapW / _miniRect.size.width;
		_lastX = x;
	}

	void ccTouchEnded(Touch *touch, Event *event)
	{
		const bool tapped = !_dragging && _miniRect.containsPoint(touch->getLocation());
		release_();
		if (tapped)
			_game->onPause();
	}

	void ccTouchCancelled(Touch *touch, Event *event) { release_(); }

	void release_()
	{
		_touching = false;
		_dragging = false;
		_game->_camPanX = 0;
	}
};
