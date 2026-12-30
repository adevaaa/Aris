#pragma once
#include "Core/Provider.hpp"
#include "Systems/AiCompat.hpp"
#include "Systems/BuffConfig.hpp"
#include "Systems/SkillLock.hpp"

/**
 * BuffSystem
 *
 * setBuff dengan id bebas lewat section #Buff di lua/class/AiCompat.lua.
 *
 * Titik sambung ke kode lama:
 *   CharacterBase::setBuff            -> BuffSystem::apply          (nilai <e type="setBuff">id</e>)
 *   CharacterBase::fireActionResume   -> BuffSystem::onActionResume (closing = setActionResume)
 *   CharacterBase::luaBuffTimeout     -> BuffSystem::onTimeout      (closing = timer [> skillNN])
 *   CharacterBase::acceptAttack       -> flag _luaImmune            (Imun)
 *   Hero::dealloc                     -> BuffSystem::end            (karakter mati)
 *
 * skillNN = aksi ke-(7 + NN) di XML karakter (skill01 = aksi ke-8). XML dibaca sekali per karakter
 * saat buff pertama dipasang.
 */
class BuffSystem
{
public:
	// true jika pemilik punya definisi #Buff untuk id ini (kode setBuff lama dilewati).
	static bool apply(CharacterBase *c, int id, float duration)
	{
		const BuffDef *def = AiCompat::buffDef(c->getName(), id);
		if (!def)
			return false;

		if (c->_luaBuff)
			end(c, false); // pasang ulang: pulihkan dulu, lalu terapkan dari awal

		CCArray *xml = ensureXml(c);
		if (!xml)
		{
			CCLOG("[BuffSystem] %s: XML karakter tidak bisa dibaca, buff %d dibatalkan", c->getName().c_str(), id);
			return true;
		}

		BuffSnapshot &snap = c->_luaBuffSnap;
		snap = BuffSnapshot();
		snap.armored = c->_isArmored;
		snap.gearCD = c->isGearCD;

		// animasi (aksi skillNN yang kosong / tidak ada dicatat di log agar mudah dicari)
		struct Slot
		{
			const char *name;
			int skill;
		};
		const Slot slots[] = {{"idle", def->idle}, {"walk", def->walk}, {"nAttack", def->nattack}, {"dead", def->dead}, {"hurt", def->hurt}};
		for (auto &sl : slots)
		{
			if (sl.skill <= 0)
				continue;
			CCArray *a = frames(xml, sl.skill);
			if (!a)
			{
				CCLOG("[BuffSystem] %s buff %d: %s = skill%02d TIDAK dipakai (aksi ke-%d kosong/tidak ada; XML punya %d aksi)",
					  c->getName().c_str(), id, sl.name, sl.skill, 7 + sl.skill, (int)xml->count());
				continue;
			}
			string why;
			if (!framesUsable(a, why))
			{
				CCLOG("[BuffSystem] %s buff %d: %s = skill%02d TIDAK dipakai (%s)", c->getName().c_str(), id, sl.name, sl.skill, why.c_str());
				continue;
			}
			if (sl.name == slots[0].name)
				c->setIdleAction(c->createAnimation(a, 5, true, false));
			else if (sl.name == slots[1].name)
				c->setWalkAction(c->createAnimation(a, 10, true, false));
			else if (sl.name == slots[2].name)
				c->setNAttackAction(c->createAnimation(a, 10, false, true));
			else if (sl.name == slots[3].name)
				c->setDeadAction(c->createAnimation(a, 10, false, false));
			else
				c->setHurtAction(c->createAnimation(a, 10, false, false));
			CCLOG("[BuffSystem] %s buff %d: %s = skill%02d dipakai", c->getName().c_str(), id, sl.name, sl.skill);
		}

		// skill baru: skill1 = skill10 membuka skill1_1 (aksi + jenis, damage, jarak, cooldown dari XML)
		for (int slot = 1; slot <= 5; ++slot)
		{
			if (def->skill[slot] <= 0)
				continue;
			auto *action = actionAt(xml, def->skill[slot]);
			CCArray *a = action ? (CCArray *)action->objectAtIndex(1) : nullptr;
			if (!a || a->count() == 0)
			{
				CCLOG("[BuffSystem] %s: skill%02d (untuk skill%d) kosong di XML, dilewati", c->getName().c_str(), def->skill[slot], slot);
				continue;
			}			string whySkill;
			if (!framesUsable(a, whySkill))
			{
				CCLOG("[BuffSystem] %s: skill%02d (untuk skill%d) dilewati (%s)", c->getName().c_str(), def->skill[slot], slot, whySkill.c_str());
				continue;
			}
			saveSkill(c, snap, slot);
			CCArray *data = (CCArray *)action->objectAtIndex(0);
			string type;
			uint32_t value = 0, cd = 0;
			int rx = 0, ry = 0, cp = 0;
			c->readData(data, type, value, rx, ry, cd, cp);
			if (c->isGearCD && slot <= 3) // Gear05: potongan CD juga berlaku untuk skill buff
				cd = cd > 5 ? cd - 5 : 0;
			writeSkill(c, slot, type, value, rx, ry, cd);
			setSkillAction(c, slot, c->createAnimation(a, 10, false, true));
			setSkillIcon(c, slot, true);
			if (def->noCd)
			{
				holdCooldown(c, snap, slot);
				clearCooldown(c, slot, cd);
			}
		}

		if (def->armored2)
			c->_isArmored = false; // Armored2: kebal hanya sebelum buff, selama buff aktif bisa kena crowd control
		if (def->armored)
			c->_isArmored = true;
		if (def->imun)
			c->_luaImmune = true;

		c->unschedule(schedule_selector(CharacterBase::luaBuffTimeout));
		if (def->closeTimer)
		{
			if (duration > 0)
				c->scheduleOnce(schedule_selector(CharacterBase::luaBuffTimeout), duration);
			else
				CCLOG("[BuffSystem] %s buff %d: closing = timer tetapi durasi (attackRangeY skill) 0, buff tidak dibatasi waktu", c->getName().c_str(), id);
		}

		c->_luaBuff = def;
		SkillLock::recompute(c);
		applyLuaStats(c, def, snap);
		refreshIdle(c);
		return true;
	}

	// Dipanggil setActionResume di XML. true = buff ditutup olehnya (setActionResume bawaan dilewati).
	static bool onActionResume(CharacterBase *c)
	{
		if (!c->_luaBuff || !c->_luaBuff->closeResume)
			return false;
		end(c, false);
		return true;
	}

	// Dipanggil SummonSystem::onGone setelah clone dikeluarkan dari daftar pemilik. Buff ber-closing clone
	// (atau tanpa closing pada pemilik yang punya #Clone) berakhir saat clone terakhir mati, seperti Kiba/Akamaru.
	static void onSummonGone(CharacterBase *owner)
	{
		const BuffDef *def = owner->_luaBuff;
		if (!def || !def->closeClone || !owner->_luaSummons.empty())
			return;
		CCLOG("[BuffSystem] %s buff %d berakhir: clone mati", owner->getName().c_str(), def->id);
		end(owner, false);
	}

	static void onTimeout(CharacterBase *c)
	{
		if (!c->_luaBuff)
			return;
		// Sedang skill / kena hit: tunda penutupan sampai bebas, supaya "timer > skillNN" tetap jalan.
		if (c->_luaBuff->endSkill > 0 && c->_state != State::DEAD && !c->isFreeState())
		{
			c->schedule(schedule_selector(CharacterBase::luaBuffWait), 0.0f); // cek tiap frame
			return;
		}
		end(c, true);
	}

	// Akhiri buff: pulihkan animasi, skill, armored, imun, kunci. runEndSkill = jalankan "timer > skillNN".
	static void end(CharacterBase *c, bool runEndSkill)
	{
		const BuffDef *def = c->_luaBuff;
		if (!def)
			return;
		c->_luaBuff = nullptr;
		c->unschedule(schedule_selector(CharacterBase::luaBuffTimeout));
		c->unschedule(schedule_selector(CharacterBase::luaBuffWait));

		if (frames(c->_luaXml, def->idle))
			c->setIdleAction(c->createAnimation(c->idleArray, 5, true, false));
		if (frames(c->_luaXml, def->walk))
			c->setWalkAction(c->createAnimation(c->walkArray, 10, true, false));
		if (frames(c->_luaXml, def->nattack))
			c->setNAttackAction(c->createAnimation(c->nattackArray, 10, false, true));
		// Aksi penutup (timer > skillNN) bisa berisi setDead: animasi Dead buff harus tetap sampai aksi itu selesai.
		bool endRuns = runEndSkill && def->endSkill > 0 && c->_state != State::DEAD && c->isFreeState();
		bool deadSwapped = frames(c->_luaXml, def->dead);
		if (deadSwapped && !endRuns)
			c->setDeadAction(c->createAnimation(c->deadArray, 10, false, false));
		if (frames(c->_luaXml, def->hurt))
			c->setHurtAction(c->createAnimation(c->hurtArray, 10, false, false));

		BuffSnapshot &snap = c->_luaBuffSnap;
		for (int slot = 1; slot <= 5; ++slot)
		{
			if (!snap.has[slot])
				continue;
			uint32_t cd = snap.cd[slot];
			if (c->isGearCD && !snap.gearCD && slot <= 3) // Gear05 dibeli saat buff aktif
				cd = cd > 5 ? cd - 5 : 0;
			writeSkill(c, slot, snap.type[slot], snap.value[slot], snap.rangeX[slot], snap.rangeY[slot], cd);
			CCArray *base = baseArray(c, slot);
			if (base)
				setSkillAction(c, slot, c->createAnimation(base, 10, false, true));
			setSkillIcon(c, slot, false);
			if (def->noCd)
				resumeCooldown(c, snap, slot); // CD asli lanjut dari sisa waktu sejak buff dipasang
		}

		c->_isArmored = snap.armored || def->armored2; // Armored2: menyala lagi setelah buff mati
		c->_luaImmune = false;
		restoreStats(c, snap);
		snap = BuffSnapshot();
		if (def->lua)
			LuaAI::setActionResume(c); // setelah restoreStats, sebelum recompute supaya kunci #Buff tetap menang

		SkillLock::recompute(c);
		refreshIdle(c);

		bool endStarted = false;
		if (endRuns)
		{
			auto *action = actionAt(c->_luaXml, def->endSkill);
			CCArray *a = action ? (CCArray *)action->objectAtIndex(1) : nullptr;
			if (a && a->count() > 0)
			{
				string type;
				uint32_t value = 0, cd = 0;
				int rx = 0, ry = 0, cp = 0;
				c->readData((CCArray *)action->objectAtIndex(0), type, value, rx, ry, cd, cp);
				c->_attackType = type;
				c->_attackValue = value ? value : c->getNAttackValue();
				c->_attackRangeX = rx;
				c->_attackRangeY = ry;
				c->stopAllActions();
				c->_state = State::SATTACK;
				auto anim = c->createAnimation(a, 10, false, true);
				if (deadSwapped)
				{
					// pulihkan Dead biasa setelah aksi penutup selesai (bila setDead tidak mematikan karakter)
					auto restore = CallFunc::create([c]()
													{ c->setDeadAction(c->createAnimation(c->deadArray, 10, false, false)); });
					c->runAction(newSequence(anim, restore));
				}
				else
					c->runAction(anim);
				endStarted = true;
			}
		}
		// aksi penutup tidak jadi jalan (kosong / tidak ada): pulihkan Dead sekarang
		if (deadSwapped && endRuns && !endStarted)
			c->setDeadAction(c->createAnimation(c->deadArray, 10, false, false));
	}

	// "Attack = skillNN" di #Summon untuk skill04 ke atas: jalankan aksi skillNN dari XML unit itu sendiri
	// (animasi, jenis, damage, jarak, CD dari aksi itu). Slot skill01..03 tidak diubah.
	// false = aksi tidak ada / tidak bisa dipakai, masih CD, atau musuh di luar jarak.
	static bool playSkill(CharacterBase *c, int skillNN, const Vec2 &sp)
	{
		if (c->_state != State::IDLE && c->_state != State::WALK && c->_state != State::NATTACK)
			return false;
		if (skillNN <= 5 && c->_luaSkillLock[skillNN])
			return false;

		const double now = CharacterBase::nowSeconds();
		auto ready = c->_luaSkillReadyAt.find(skillNN);
		if (ready != c->_luaSkillReadyAt.end() && now < ready->second)
			return false;

		auto *xml = ensureXml(c);
		CCArray *arr = frames(xml, skillNN);
		string why;
		if (!arr || !framesUsable(arr, why))
		{
			CCLOG("[SummonSystem] %s: skill%02d TIDAK dipakai (%s)", c->getName().c_str(), skillNN,
				  arr ? why.c_str() : "aksi tidak ada atau kosong");
			c->_luaSkillReadyAt[skillNN] = now + 3600; // jangan dicek / dicatat lagi tiap tik
			return false;
		}

		string type;
		uint32_t value = 0, cd = 0;
		int rx = 0, ry = 0, cp = 0;
		c->readData((CCArray *)actionAt(xml, skillNN)->objectAtIndex(0), type, value, rx, ry, cd, cp);
		if (std::abs(sp.x) > std::max(rx, 16) || std::abs(sp.y) > std::max(ry, 32))
			return false;

		c->changeSide(sp);
		c->_attackType = type;
		c->_attackValue = value ? value : c->getNAttackValue();
		c->_attackRangeX = rx;
		c->_attackRangeY = ry;
		c->stopAllActions();
		c->_state = State::SATTACK;
		c->_luaSkillReadyAt[skillNN] = now + cd;
		c->runAction(c->createAnimation(arr, 10, false, true));
		return true;
	}

private:
	// Untuk #Buff ber-flag Lua: panggil <Nama>.changeAction(self) dan catat damage/speed/range yang diubahnya, agar dipulihkan di end().
	static void applyLuaStats(CharacterBase *c, const BuffDef *def, BuffSnapshot &snap)
	{
		if (!def->lua)
			return;

		const int64_t nAtk = c->getNAttackValue();
		const int walk = c->_walkSpeed;
		const int origin = c->_originSpeed;
		snap.originSpeed = origin;
		snap.nRangeX = c->_nAttackRangeX;
		snap.nRangeY = c->_nAttackRangeY;

		LuaAI::changeAction(c);

		snap.nAtkDelta = (int64_t)c->getNAttackValue() - nAtk;
		snap.speedChanged = c->_walkSpeed != walk || c->_originSpeed != origin;
		snap.rangeChanged = c->_nAttackRangeX != snap.nRangeX || c->_nAttackRangeY != snap.nRangeY;
	}

	static void restoreStats(CharacterBase *c, const BuffSnapshot &snap)
	{
		if (snap.nAtkDelta != 0)
		{
			const int64_t value = (int64_t)c->getNAttackValue() - snap.nAtkDelta;
			c->setNAttackValue((uint32_t)(value > 0 ? value : 0));
		}
		if (snap.speedChanged)
		{
			c->_originSpeed = snap.originSpeed;
			c->_walkSpeed = snap.originSpeed;
		}
		if (snap.rangeChanged)
		{
			c->_nAttackRangeX = snap.nRangeX;
			c->_nAttackRangeY = snap.nRangeY;
		}
	}

	// XML karakter dibaca sekali dan disimpan di CharacterBase::_luaXml (dilepas di ~Hero).
	static CCArray *ensureXml(CharacterBase *c)
	{
		if (c->_luaXml)
			return c->_luaXml;
		static const char *kDirs[] = {"Ninja", "Kuchiyose", "Kugutsu", "Guardian"};
		auto fileUtils = FileUtils::sharedFileUtils();
		const string &name = c->getName();
		for (auto dir : kDirs)
		{
			string path = fileUtils->fullPathForFilename(format("Unit/{}/{}/{}.xml", dir, name, name).c_str());
			if (!fileUtils->isFileExist(path))
				continue;
			CCArray *arr = CCArray::create();
			if (!KTools::readXMLToArray(path, arr))
				return nullptr;
			arr->retain();
			c->_luaXml = arr;
			return arr;
		}
		return nullptr;
	}

	// Aksi skillNN = urutan ke-(7 + NN). Null jika tidak ada.
	static CCArray *actionAt(CCArray *xml, int skillNN)
	{
		if (!xml || skillNN <= 0)
			return nullptr;
		const int index = 7 + skillNN;
		if ((int)xml->count() <= index)
			return nullptr;
		return (CCArray *)xml->objectAtIndex(index);
	}

	// Aksi dipakai hanya jika punya minimal satu frame dan semua frame ada di cache. Aksi tanpa frame membuat
	// animasi selesai seketika (serangan dasar terasa "tidak jalan"); frame yang hilang membuat sprite kosong.
	static bool framesUsable(CCArray *a, string &why)
	{
		bool any = false;
		Ref *obj = nullptr;
		CCARRAY_FOREACH(a, obj)
		{
			auto dic = (CCDictionary *)obj;
			CCDictElement *ele = nullptr;
			CCDICT_FOREACH(dic, ele)
			{
				const string key(ele->getStrKey());
				if (key != "f")
					continue;
				const string name(dic->valueForKey(key)->m_sString);
				any = true;
				if (!getSpriteFrame(name))
				{
					why = "frame '" + name + "' tidak ada di cache";
					return false;
				}
			}
		}
		if (!any)
			why = "aksi tidak punya frame";
		return any;
	}

	// Array frame untuk skillNN; null jika kosong / tidak ada.
	static CCArray *frames(CCArray *xml, int skillNN)
	{
		auto *action = actionAt(xml, skillNN);
		if (!action || action->count() < 2)
			return nullptr;
		CCArray *a = (CCArray *)action->objectAtIndex(1);
		return (a && a->count() > 0) ? a : nullptr;
	}

	static CCArray *baseArray(CharacterBase *c, int slot)
	{
		switch (slot)
		{
		case 1:
			return c->skill1Array;
		case 2:
			return c->skill2Array;
		case 3:
			return c->skill3Array;
		case 4:
			return c->skill4Array;
		case 5:
			return c->skill5Array;
		}
		return nullptr;
	}

	static void setSkillAction(CharacterBase *c, int slot, FiniteTimeAction *a)
	{
		switch (slot)
		{
		case 1:
			c->setSkill1Action(a);
			break;
		case 2:
			c->setSkill2Action(a);
			break;
		case 3:
			c->setSkill3Action(a);
			break;
		case 4:
			c->setSkill4Action(a);
			break;
		case 5:
			c->setSkill5Action(a);
			break;
		}
	}

	static void saveSkill(CharacterBase *c, BuffSnapshot &snap, int slot)
	{
		snap.has[slot] = true;
		switch (slot)
		{
		case 1:
			snap.type[1] = c->_sAttackType1;
			snap.value[1] = c->getSAttackValue1();
			snap.rangeX[1] = c->_sAttackRangeX1;
			snap.rangeY[1] = c->_sAttackRangeY1;
			snap.cd[1] = c->_sAttackCD1;
			break;
		case 2:
			snap.type[2] = c->_sAttackType2;
			snap.value[2] = c->getSAttackValue2();
			snap.rangeX[2] = c->_sAttackRangeX2;
			snap.rangeY[2] = c->_sAttackRangeY2;
			snap.cd[2] = c->_sAttackCD2;
			break;
		case 3:
			snap.type[3] = c->_sAttackType3;
			snap.value[3] = c->getSAttackValue3();
			snap.rangeX[3] = c->_sAttackRangeX3;
			snap.rangeY[3] = c->_sAttackRangeY3;
			snap.cd[3] = c->_sAttackCD3;
			break;
		case 4:
			snap.type[4] = c->_sAttackType4;
			snap.value[4] = c->getSAttackValue4();
			snap.rangeX[4] = c->_sAttackRangeX4;
			snap.rangeY[4] = c->_sAttackRangeY4;
			snap.cd[4] = c->_sAttackCD4;
			break;
		case 5:
			snap.type[5] = c->_sAttackType5;
			snap.value[5] = c->getSAttackValue5();
			snap.rangeX[5] = c->_sAttackRangeX5;
			snap.rangeY[5] = c->_sAttackRangeY5;
			snap.cd[5] = c->_sAttackCD5;
			break;
		}
	}

	static void writeSkill(CharacterBase *c, int slot, const string &type, uint32_t value, int rx, int ry, uint32_t cd)
	{
		switch (slot)
		{
		case 1:
			c->_sAttackType1 = type;
			c->setSAttackValue1(value);
			c->_sAttackRangeX1 = rx;
			c->_sAttackRangeY1 = ry;
			c->_sAttackCD1 = cd;
			break;
		case 2:
			c->_sAttackType2 = type;
			c->setSAttackValue2(value);
			c->_sAttackRangeX2 = rx;
			c->_sAttackRangeY2 = ry;
			c->_sAttackCD2 = cd;
			break;
		case 3:
			c->_sAttackType3 = type;
			c->setSAttackValue3(value);
			c->_sAttackRangeX3 = rx;
			c->_sAttackRangeY3 = ry;
			c->_sAttackCD3 = cd;
			break;
		case 4:
			c->_sAttackType4 = type;
			c->setSAttackValue4(value);
			c->_sAttackRangeX4 = rx;
			c->_sAttackRangeY4 = ry;
			c->_sAttackCD4 = cd;
			break;
		case 5:
			c->_sAttackType5 = type;
			c->setSAttackValue5(value);
			c->_sAttackRangeX5 = rx;
			c->_sAttackRangeY5 = ry;
			c->_sAttackCD5 = cd;
			break;
		}
	}

	// Tombol HUD pemain untuk slot 1..3 (slot 4/5 = ougis, cooldown-nya tidak disentuh).
	static ActionButton *cdButton(CharacterBase *c, int slot)
	{
		auto layer = getGameLayer();
		if (!c->isPlayer() || !layer || !layer->isHUDInit() || !layer->getHudLayer())
			return nullptr;
		auto hud = layer->getHudLayer();
		switch (slot)
		{
		case 1:
			return hud->skill1Button;
		case 2:
			return hud->skill2Button;
		case 3:
			return hud->skill3Button;
		}
		return nullptr;
	}

	// CDSkill: skill buff siap dipakai pertama kali tanpa CD (sisa CD lama dibuang); setelah dipakai CD dari XML berlaku.
	static void clearCooldown(CharacterBase *c, int slot, uint32_t newCd)
	{
		switch (slot)
		{
		case 1:
			c->unschedule(schedule_selector(CharacterBase::enableSkill1));
			c->_isCanSkill1 = true;
			break;
		case 2:
			c->unschedule(schedule_selector(CharacterBase::enableSkill2));
			c->_isCanSkill2 = true;
			break;
		case 3:
			c->unschedule(schedule_selector(CharacterBase::enableSkill3));
			c->_isCanSkill3 = true;
			break;
		}
		if (slot >= 1 && slot <= 3)
			c->_skillReadyAt[slot - 1] = 0;
		if (auto *btn = cdButton(c, slot))
		{
			btn->setCD(newCd * 1000); // CD skill buff (XML) berlaku mulai pemakaian pertama
			btn->setRemainingCooldown(0);
			btn->_isColdChanged = true;
		}
	}

	// CDSkill (seperti Minato): CD asli skill mulai berjalan sejak buff dipasang, diam-diam selama buff.
	// Bila skill pemicu sudah sedang CD, sisa CD itulah yang dipakai.
	static void holdCooldown(CharacterBase *c, BuffSnapshot &snap, int slot)
	{
		if (slot < 1 || slot > 3)
			return;
		const double now = CharacterBase::nowSeconds();
		const double remain = c->_skillReadyAt[slot - 1] - now;
		snap.cdReadyAt[slot] = remain > 0 ? now + remain : now + snap.cd[slot];
	}

	// Buff selesai: CD asli lanjut dari sisa waktunya (bila sudah habis, skill langsung siap).
	static void resumeCooldown(CharacterBase *c, const BuffSnapshot &snap, int slot)
	{
		auto *btn = cdButton(c, slot);
		const uint32_t cd = slot == 1 ? c->_sAttackCD1 : slot == 2 ? c->_sAttackCD2 : c->_sAttackCD3;
		if (btn)
		{
			btn->setCD(cd * 1000);
			btn->_isColdChanged = true;
		}
		if (slot < 1 || slot > 3 || c->_state == State::DEAD)
			return;
		const double remain = snap.cdReadyAt[slot] - CharacterBase::nowSeconds();
		if (remain <= 0)
			return;
		switch (slot)
		{
		case 1:
			c->_isCanSkill1 = false;
			c->unschedule(schedule_selector(CharacterBase::enableSkill1));
			c->scheduleOnce(schedule_selector(CharacterBase::enableSkill1), (float)remain);
			break;
		case 2:
			c->_isCanSkill2 = false;
			c->unschedule(schedule_selector(CharacterBase::enableSkill2));
			c->scheduleOnce(schedule_selector(CharacterBase::enableSkill2), (float)remain);
			break;
		case 3:
			c->_isCanSkill3 = false;
			c->unschedule(schedule_selector(CharacterBase::enableSkill3));
			c->scheduleOnce(schedule_selector(CharacterBase::enableSkill3), (float)remain);
			break;
		}
		c->_skillReadyAt[slot - 1] = snap.cdReadyAt[slot];
		if (btn)
			btn->setRemainingCooldown((uint32_t)(remain * 1000));
	}

	// Ikon tombol HUD pemain: skill baru memakai "<Nama>_skill<N>_1.png", dikembalikan ke "<Nama>_skill<N>.png".
	// Frame yang tidak ada dilewati (ikon lama tetap). Folder Img/UI/ di dalam NarutoAris.zip boleh berisi PNG lepas untuk ini.
	static void setSkillIcon(CharacterBase *c, int slot, bool alternate)
	{
		auto layer = getGameLayer();
		if (!c->isPlayer() || !layer || !layer->isHUDInit() || !layer->getHudLayer())
			return;
		auto hud = layer->getHudLayer();
		ActionButton *btn = nullptr;
		switch (slot)
		{
		case 1:
			btn = hud->skill1Button;
			break;
		case 2:
			btn = hud->skill2Button;
			break;
		case 3:
			btn = hud->skill3Button;
			break;
		case 4:
			btn = hud->skill4Button;
			break;
		case 5:
			btn = hud->skill5Button;
			break;
		}
		if (!btn)
			return;
		const string name = format("{}_skill{}{}.png", c->getName(), slot, alternate ? "_1" : "");
		// #Assets: ikon bisa dialias (mis. Guy_skill5 = Asuma_skill4, Guy_skill5_1 = ...)
		SpriteFrame *frame = SpriteFrameCache::sharedSpriteFrameCache()->spriteFrameByName(AiCompat::assetFrame(name.substr(0, name.size() - 4)).c_str());
		if (!frame)
			frame = SpriteFrameCache::sharedSpriteFrameCache()->spriteFrameByName(name.c_str());
		if (frame)
			hud->setButtonFrame(btn, frame);
		else
			CCLOG("[BuffSystem] %s: ikon %s tidak ditemukan, ikon tombol tidak diganti", c->getName().c_str(), name.c_str());
	}

	// Ganti animasi idle/walk yang sedang jalan agar perubahan langsung terlihat.
	static void refreshIdle(CharacterBase *c)
	{
		if (c->isFreeState())
		{
			c->_state = State::WALK;
			c->idle();
		}
	}
};
