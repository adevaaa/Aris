#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "CharacterBase.h"

// ---------------------------------------------------------------------------
// Shadow Mirror (pantulan cermin di bawah kaki)
//
// - Tombol "Shadows ON" di PauseLayer menggeser mode (lihat kModeMask di bawah).
// - Pantulan adalah node MANDIRI (MirrorSprite) yang punya update() sendiri dan membaca
//   langsung frame / posisi / visibilitas unit sumbernya. Jadi tidak bergantung pada
//   CharacterBase::update() unit yang berhenti ketika unit mati / di-unschedule
//   (penyebab bug pantulan "nyangkut" di frame terakhir).
// ---------------------------------------------------------------------------
namespace MirrorShadow
{
	enum Category : uint8_t
	{
		Karakter = 1 << 0, // Player, Com, Clone
		Mon = 1 << 1,
		Bullet = 1 << 2,
		Kugutsu = 1 << 3,
		Kuchiyose = 1 << 4, // Role::Summon
		Flog = 1 << 5,
		All = Karakter | Mon | Bullet | Kugutsu | Kuchiyose | Flog
	};

	// Satu tombol di PauseLayer: 0 = mati, 1..6 = mode, lalu kembali ke 0.
	inline constexpr int kModeCount = 6;
	inline constexpr uint8_t kModeMask[kModeCount + 1] = {
		0,											  // mati
		All,										  // Semua
		Karakter,
		Karakter | Mon | Bullet,
		Karakter | Mon | Bullet | Kugutsu | Kuchiyose,
		Karakter | Kugutsu | Kuchiyose | Flog,
		Karakter | Flog,
	};

	inline int &modeRef()
	{
		static int s_mode = -1;
		if (s_mode < 0)
		{
			s_mode = UserDefault::sharedUserDefault()->getIntegerForKey("mirrorShadowMode", 0);
			if (s_mode < 0 || s_mode > kModeCount)
				s_mode = 0;
		}
		return s_mode;
	}

	inline int mode() { return modeRef(); }

	inline int nextMode()
	{
		int &m = modeRef();
		m = (m + 1) % (kModeCount + 1);
		UserDefault::sharedUserDefault()->setIntegerForKey("mirrorShadowMode", m);
		return m;
	}

	inline uint8_t categoryOf(CharacterBase *c)
	{
		if (c->isGuardian())
			return 0;

		switch (c->getRole())
		{
		case Role::Com:
		case Role::Player:
		case Role::Hero:
		case Role::Clone:
			return Karakter;
		case Role::Mon:
			return Mon;
		case Role::Bullet:
			return Bullet;
		case Role::Kugutsu:
			return Kugutsu;
		case Role::Summon:
			return Kuchiyose;
		case Role::Flog:
			return Flog;
		default: // Tower dll. tidak dipantulkan
			return 0;
		}
	}

	// Apakah unit ini dipantulkan pada mode sekarang?
	inline bool applies(CharacterBase *c)
	{
		return (kModeMask[mode()] & categoryOf(c)) != 0;
	}
} // namespace MirrorShadow

class MirrorSprite : public Sprite
{
public:
	static MirrorSprite *create(CharacterBase *src)
	{
		auto m = new MirrorSprite();
		if (m && m->initWith(src))
		{
			m->autorelease();
			return m;
		}
		delete m;
		return nullptr;
	}

	~MirrorSprite()
	{
		CC_SAFE_RELEASE_NULL(_src);
	}

	void update(float dt) override
	{
		// Sumber sudah dilepas dari scene (mati / dealloc) -> pantulan ikut hilang.
		if (!_src || !_src->getParent())
		{
			if (_src)
				_src->_mirrorAttached = false; // kalau unit dipasang lagi nanti, buat pantulan baru
			removeFromParentAndCleanup(true);
			return;
		}

		const bool show = MirrorShadow::applies(_src) && _src->isVisible() && _src->getOpacity() > 0;
		setVisible(show);
		if (!show)
			return;

		// Ikuti frame yang sedang tampil (idle / walk / dead / ...), apa pun state unitnya.
		if (_src->getTexture() != getTexture() || !_src->getTextureRect().equals(getTextureRect()))
		{
			setDisplayFrame(_src->displayFrame());
		}
		if (isFlipX() != _src->isFlipX())
			setFlipX(_src->isFlipX());
		if (!isFlipY())
			setFlipY(true);

		setScaleX(_src->getScaleX());
		setScaleY(_src->getScaleY());
		setRotation(-_src->getRotation());
		setColor(_src->getColor());
		setOpacity((GLubyte)(_src->getOpacity() * 110 / 255));

		// Cermin terhadap garis "tanah" = sisi bawah sprite saat berada di tanah.
		// Saat lompat/melayang (_originY terisi) garis tetap di tanah, jadi pantulan turun
		// sejauh tinggi lompatan.
		const Vec2 anchor = _src->getAnchorPoint();
		setAnchorPoint(Vec2(anchor.x, 1.0f - anchor.y));

		const float h = _src->getContentSize().height * _src->getScaleY();
		const float py = _src->getPositionY();
		const float ground = _src->_originY ? _src->_originY : py;
		const float mirrorLine = ground - anchor.y * h;
		setPosition(Vec2(_src->getPositionX(), 2.0f * mirrorLine - py));
	}

private:
	bool initWith(CharacterBase *src)
	{
		if (!Sprite::init())
			return false;

		_src = src;
		CC_SAFE_RETAIN(_src); // jaga supaya pointer tidak dangling sampai pantulan sendiri dilepas

		setVisible(false);
		scheduleUpdate();
		return true;
	}

	CharacterBase *_src = nullptr;
};
