#pragma once
#include "Hero.hpp"

class Sakura : public Hero
{
	bool onCBuff(float buffStayTime) override
	{
		// hanya Sakura asli; karakter kustom ber-AI Sakura tetap seperti sebelumnya
		if (formName() != HeroEnum::Sakura)
			return false;

		if (_skillChangeBuffValue == 17)
		{
			scheduleOnce(schedule_selector(CharacterBase::resumeActionLua), buffStayTime);
		}
		else if (_skillChangeBuffValue == 18)
		{
			unschedule(schedule_selector(CharacterBase::resumeActionLua));
			setNAttackAction(createAnimation(nattackArray, 10, false, true));
			scheduleOnce(schedule_selector(CharacterBase::resumeActionLua), buffStayTime);
		}
		return true;
	}

	bool healsSelfOnBuff() override { return formName() == HeroEnum::Sakura; }
	bool isTowerPriorityTarget() override { return formName() == HeroEnum::Sakura; }

	void perform() override
	{
		_mainTarget = nullptr;
		findHeroHalf();

		tryBuyGear(GearType::Gear00, GearType::Gear04, GearType::Gear08);

		if (needBackToTowerToRestoreHP())
			return;

		if (_mainTarget && (battleCondiction >= 0 || _isCanOugis1 || _isCanOugis2))
		{
			Vec2 moveDirection;
			Vec2 sp = getDistanceToTarget();

			if (isFreeState())
			{
				if (_isCanOugis2 && !_isControlled && getGameLayer()->_isOugis2Game && !_skillChangeBuffValue && _mainTarget->getDEF() < 5000 && !_mainTarget->_isArmored && _mainTarget->getState() != State::KNOCKDOWN && !_mainTarget->_isSticking)
				{
					if (abs(sp.x) > 48 || abs(sp.y) > 16)
					{
						if (_isCanGear00)
							useGear(GearType::Gear00);

						moveDirection = sp.getNormalized();
						walk(moveDirection);
						return;
					}

					changeSide(sp);
					attack(OUGIS2);
					return;
				}
				else if (_isCanOugis1 && !_isControlled && _mainTarget->getDEF() < 5000 && !_skillChangeBuffValue)
				{
					if (abs(sp.x) > 48 || abs(sp.y) > 16)
					{
						if (_isCanGear00)
							useGear(GearType::Gear00);

						moveDirection = sp.getNormalized();
						walk(moveDirection);
						return;
					}

					changeSide(sp);
					attack(OUGIS1);
					return;
				}
				else if (enemyCombatPoint > friendCombatPoint && abs(enemyCombatPoint - friendCombatPoint) > 3000 && !_isHealing && !_isControlled)
				{
					if (abs(sp.x) < 160)
						stepBack2();
					else
						idle();
					return;
				}
				else if (getHpPercent() < 0.9 && _isCanSkill1)
				{
					attack(SKILL1);
					return;
				}
				else if (abs(sp.x) < 128)
				{
					if ((abs(sp.x) > 64 || abs(sp.y) > 32) && (!_isCanSkill2 || _mainTarget->getDEF() < 5000))
					{
						moveDirection = sp.getNormalized();
						walk(moveDirection);
						return;
					}
					else if (abs(sp.x) > 32 || abs(sp.y) > 32)
					{
						moveDirection = sp.getNormalized();
						walk(moveDirection);
						return;
					}

					if (_isCanSkill2 && !_skillChangeBuffValue && _mainTarget->getDEF() < 5000)
					{
						changeSide(sp);
						attack(SKILL2);
					}
					else if (_isCanSkill3 && !_skillChangeBuffValue && getHpPercent() > 0.5f)
					{
						changeSide(sp);
						attack(SKILL3);
					}
					else
					{
						changeSide(sp);
						attack(NAttack);
					}
					return;
				}
			}
		}

		if (battleCondiction >= 0)
		{
			_mainTarget = nullptr;
			if (notFindFlogHalf())
			{
				findTowerHalf();
			}
		}
		else
		{
			_mainTarget = nullptr;
			findTowerHalf();
		}

		if (_mainTarget)
		{
			Vec2 moveDirection;
			Vec2 sp = getDistanceToTarget();

			if (abs(sp.x) > 32 || abs(sp.y) > 32)
			{
				moveDirection = sp.getNormalized();
				walk(moveDirection);
				return;
			}

			if (isFreeState())
			{
				if (_isCanSkill1 && getHpPercent() < 0.9)
				{
					changeSide(sp);
					attack(SKILL1);
				}
				else if (_mainTarget->isFlog() && _isCanSkill2)
				{
					changeSide(sp);
					attack(SKILL2);
				}
				else if (_mainTarget->isTower() && _isCanSkill3 && !_skillChangeBuffValue)
				{
					changeSide(sp);
					attack(SKILL3);
				}
				else
				{
					changeSide(sp);
					attack(NAttack);
				}
			}

			return;
		}

		checkHealingState();
	}
	
	void changeAction() override
	{
		// bonus tidak ditumpuk bila buff dipasang lagi sebelum habis
		if (!_hasNAttackBonus)
		{
			setNAttackValue(getNAttackValue() + 200);
			_hasNAttackBonus = true;
		}
		_nAttackRangeX = 16;
		_nAttackRangeY = 48;

		setNAttackAction(createAnimation(skillSPC1Array, 10, false, true));
	}

	void resumeAction(float dt) override
	{
		removeNAttackBonus();
		setNAttackAction(createAnimation(nattackArray, 10, false, true));
		CharacterBase::resumeAction(dt);
	}

	void setActionResume() override
	{
		removeNAttackBonus();
		_skillChangeBuffValue = 0;
	}

	void removeNAttackBonus()
	{
		if (!_hasNAttackBonus)
			return;
		setNAttackValue(getNAttackValue() - 200);
		_nAttackRangeX = 16;
		_nAttackRangeY = 48;
		_hasNAttackBonus = false;
	}

	bool _hasNAttackBonus = false;
};
