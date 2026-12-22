#pragma once
#include <cmath>
#include "Hero.hpp"
#include "Systems/SummonConfig.hpp"

/**
 * LuaSummon
 *
 * AI generik untuk unit yang dideklarasikan di AiCompat.lua (#Kugutsu / #Kuchiyose / #Ninja)
 * tetapi tidak punya kelas AI sendiri, mis. "Rhino", "Puppet", "MotoiOwl".
 *
 * Perilaku:
 *   - cari musuh sesuai target / untarget dan Area dari definisi #Clone
 *   - ada musuh   -> dekati lalu nattack (skill otomatis ditangani SummonSystem::tick lewat Attack = ...)
 *   - tidak ada   -> ikuti owner selama Area bukan Free; dengan Stride -> stepOn (maju seperti Kurama) sampai batas Area dari owner lalu kembali (seperti Akamaru)
 */
class LuaSummon : public Hero
{
	void perform() override
	{
		const SummonDef *def = _luaDef;
		const bool free = def && def->isFree();
		const bool stride = def && def->stride;
		// Stride tanpa Area (atau Area = Free) -> maju tanpa batas. Stride + Area -> maju sampai batas Area dari owner lalu kembali (seperti Akamaru).
		const bool leashed = stride && _master && def->hasArea();
		const bool useMaster = _master && !free && (!stride || leashed);
		const int range = def ? (free ? 288 : def->radius() + 32) : 256;

		// Stride + Area (seperti Akamaru): terlalu jauh dari owner -> kembali dulu, bahkan saat ada musuh.
		if (leashed && isFreeState() && std::abs((_master->getPosition() - getPosition()).x) > (float)def->radius() + 16)
		{
			walk(getDirByMoveTo(_master));
			return;
		}

		_mainTarget = nullptr;
		if (!findHero(range, useMaster))
			if (!findFlog(range, useMaster))
				findTower(range, useMaster);

		if (_mainTarget)
		{
			Vec2 sp = getDistanceToTargetAndIgnoreOriginY();
			const float reachX = _nAttackRangeX > 32 ? _nAttackRangeX : 32;
			if (std::abs(sp.x) > reachX || std::abs(sp.y) > 24)
			{
				if (isFreeState())
					walk(sp.getNormalized());
			}
			else if (isFreeState())
			{
				changeSide(sp);
				attack(NAttack);
			}
			return;
		}

		// Stride: tanpa musuh, maju menyusuri lane (sama seperti AI Kurama), tidak mengikuti owner.
		// Jika Area diatur, perilakunya seperti Akamaru: maju sampai batas Area dari owner, lalu kembali
		// ke owner, lalu maju lagi.
		if (stride)
		{
			if (isFreeState())
			{
				if (leashed && std::abs((_master->getPosition() - getPosition()).x) > (float)def->radius())
					walk(getDirByMoveTo(_master));
				else
					stepOn();
			}
			return;
		}

		if (useMaster)
		{
			const float follow = def && def->hasArea() ? (def->radius() / 2 > 24 ? def->radius() / 2 : 24) : 64;
			if (std::abs((_master->getPosition() - getPosition()).x) > follow)
			{
				if (isFreeState())
					walk(getDirByMoveTo(_master));
				return;
			}
		}

		if (_state == State::WALK || _state == State::NATTACK)
			idle();
	}
};
