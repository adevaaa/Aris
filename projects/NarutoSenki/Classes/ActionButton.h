#pragma once
#include "Defines.h"

class HudLayer;

class ActionButton : public Sprite, public CCTouchDelegate
{
public:
	ActionButton();

	int _clickNum;
	float _clickTime;
	ProgressTimer *markSprite;
	Sprite *ougismarkSprite;
	Sprite *proressmarkSprite;
	Sprite *proressblinkSprite;
	Sprite *progressPointSprite;
	Sprite *proressblinkMask;
	const char *_cost;
	ClippingNode *clipper;
	bool _isLock;

	bool _isColdChanged;

	// true bila tombol diset tanpa cooldown dari Mod Menu
	bool isNoCD();

	bool init(const string &szImage);
	bool isCanClick();
	Rect getRect();

	void click();
	void setMarkSprite(const char *mark);
	void setOugisMark();
	void setProgressMark();
	void updateProgressMark();
	void reset();

	Sprite *gearSign;
	CCLabelBMFont *cdLabel;

	CCLabelBMFont *lockLabel1;
	CCLabelBMFont *lockLabel2;

	bool _isMarkVisable;

	// Hide (#Buff): sembunyikan tombol BESERTA semua elemen pendampingnya (lingkaran lock, mark ougis, progress chakra,
	// kedipan, label CD/LV), karena elemen itu anak HudLayer, bukan anak tombol. Tombol tersembunyi tidak bisa disentuh.
	bool _hidden;
	bool _blinkMaskWanted; // status logis proressblinkMask (tampil/tidak) terlepas dari _hidden
	void setHidden(bool hidden);
	bool isHidden() const { return _hidden; }

	PROP(ABType, _abType, ABType);
	GearType _gearType;

	PROP_UInt(_cooldown, CD);
	PROP(bool, _isDoubleSkill, DoubleSkill);
	PROP_UInt(_timeCount, TimeCount);

	void setLock();
	void unLock();
	void clearOugisMark();
	void setGearType(GearType type);

	PROP_PTR(Action, _freezeAction, FreezeAction);
	PROP(HudLayer *, _delegate, Delegate);
	void beganAnimation(bool isLock = false);
	// Pasang sisa cooldown (ms) dari hero lain: hitungan mundur + lingkaran gelap lanjut dari sisa waktu; 0 = hapus.
	void setRemainingCooldown(uint32_t ms);
	void updateCDLabel(float dt);

	static ActionButton *create(const string &szImage);

protected:
	void onEnter();
	void onExit();
	bool ccTouchBegan(Touch *touch, Event *event);
	void ccTouchEnded(Touch *touch, Event *event);

	void applyHidden();
	void showBlinkMask(bool show);
	void createFreezeAnimation();
	void resumeCooldownMark();
	void clearClick();

	bool containsTouchLocation(Touch *touch);
};
