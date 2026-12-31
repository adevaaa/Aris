#pragma once
#include "Defines.h"
#include "GameLayer.h"

// Geser map dengan jari di area kosong (bukan joystick / tombol), lepas = kembali ke hero.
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
	static constexpr float kSpeed = 1.5f;

	GameLayer *_game = nullptr;
	bool _dragging = false;
	float _lastX = 0;

	void onEnter()
	{
		Layer::onEnter();
		// prioritas paling belakang: joystick dan tombol menerima sentuhan lebih dulu
		Director::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, 100, true);
	}

	void onExit()
	{
		release_();
		Director::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
		Layer::onExit();
	}

	bool ccTouchBegan(Touch *touch, Event *event)
	{
		if (_dragging)
			return false;
		_dragging = true;
		_lastX = touch->getLocation().x;
		return true;
	}

	void ccTouchMoved(Touch *touch, Event *event)
	{
		const float x = touch->getLocation().x;
		_game->_camPanX += (x - _lastX) * kDirection * kSpeed / _game->getScale();
		_lastX = x;
	}

	void ccTouchEnded(Touch *touch, Event *event) { release_(); }
	void ccTouchCancelled(Touch *touch, Event *event) { release_(); }

	void release_()
	{
		_dragging = false;
		_game->_camPanX = 0;
	}
};
