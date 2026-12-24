#pragma once
#include "Hero.hpp"

class Ino : public Hero
{
	void dead() override
	{
		CharacterBase::dead();

		// TODO: Support Ino controlled by the player can control other characters
		// if (isPlayer())
		// {
		// 	// Has controlled other hero
		// 	if (getGameLayer()->currentPlayer != this)
		// 	{
		// 		auto other = getGameLayer()->currentPlayer;
		// 		other->changeGroup();
		// 		other->doAI();

		// 		getGameLayer()->currentPlayer = this;
		// 		getGameLayer()->getHudLayer()->updateSkillButtons();
		// 	}
		// }
	}

	void perform() override
	{
		_mainTarget = nullptr;
		findHeroHalf();

		if (_skillChangeBuffValue)
		{
			return;
		}

		tryUseGear6();
		tryBuyGear(GearType::Gear06, GearType::Gear05, GearType::Gear01);

		if (needBackToTowerToRestoreHP() ||
			needBackToDefendTower())
			return;

		if (getMaxHP() - getHP() >= 3000 &&
			getCoin() >= 50 && !_isHealing && _isCanItem1 && _isArmored)
		{
			setItem(Item1);
		}

		if (_mainTarget && _mainTarget->isNotFlog())
		{
			Vec2 moveDirection;
			Vec2 sp = getDistanceToTarget();

			if (isFreeState())
			{
				if (_isCanOugis2 && !_isControlled && getGameLayer()->_isOugis2Game)
				{
					if (abs(sp.x) > 96 || abs(sp.y) > 16)
					{
						moveDirection = sp.getNormalized();
						walk(moveDirection);
						return;
					}
					else
					{
						changeSide(sp);
						attack(OUGIS2);
					}

					return;
				}
				else if (_mainTarget->getDEF() < 5000 && (_isCanSkill3 || _isCanSkill2))
				{
					if (abs(sp.x) > 96 || abs(sp.y) > 16)
					{
						moveDirection = sp.getNormalized();
						walk(moveDirection);
						return;
					}

					if (_isCanSkill3)
					{
						changeSide(sp);
						attack(SKILL3);
					}
					else if (_isCanSkill2)
					{
						changeSide(sp);
						attack(SKILL2);
					}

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
				else if (abs(sp.x) < 128)
				{
					if (abs(sp.x) > 32 || abs(sp.y) > 32)
					{
						moveDirection = sp.getNormalized();
						walk(moveDirection);
						return;
					}

					if (_isCanOugis1 && !_isControlled && _mainTarget->getDEF() < 5000)
					{
						changeSide(sp);
						attack(OUGIS1);
					}
					else if (_isCanSkill1)
					{
						changeSide(sp);
						attack(SKILL1);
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
		_mainTarget = nullptr;
		if (notFindFlogHalf())
			findTowerHalf();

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
				if (_mainTarget->isFlog() && _isCanSkill1)
				{
					changeSide(sp);
					attack(SKILL1);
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

	// Lepaskan hero yang dikendalikan unit ini, lalu kembalikan kendali (currentPlayer, tombol skill, kamera) ke Ino.
	int releaseControlled()
	{
		auto gameLayer = getGameLayer();
		const bool inoIsPlayer = isPlayer();
		int released = 0;

		for (auto hero : gameLayer->_CharacterArray)
		{
			if (!hero->_isControlled || hero->getController() != this)
				continue;

			++released;

			hero->_isControlled = false;
			hero->setController(nullptr);

			// currentPlayer harus kembali ke Ino sebelum changeGroup() (warna HP bar dihitung dari group currentPlayer)
			if (inoIsPlayer)
			{
				gameLayer->controlChar = nullptr;
				gameLayer->currentPlayer = this;
			}

			hero->changeGroup();

			if (hero->isPlayer())
			{
				hero->unschedule(schedule_selector(Ino::setAI));
				hero->_isAI = false;
				gameLayer->getHudLayer()->_isAllButtonLocked = false;
			}
			else if (inoIsPlayer && hero->getState() != State::DEAD)
			{
				// Saat dikendalikan pemain, AI hero ini dimatikan (lihat onHit Shintenshin): nyalakan lagi.
				hero->unschedule(schedule_selector(Ino::setAI));
				hero->doAI();
			}
		}

		if (inoIsPlayer && released > 0)
		{
			gameLayer->currentPlayer = this;
			gameLayer->getHudLayer()->updateSkillButtons();
			gameLayer->getHudLayer()->syncSkillCooldowns();
		}

		return released;
	}

	void resumeAction(float dt) override
	{
		// tetap lepaskan korban walau unit sudah tidak armored
		const int released = releaseControlled();
		if ((released > 0 || _isArmored) && _state != State::DEAD)
			idle();

		if (!_isArmored && released == 0)
			return;

		_isArmored = false;
		CharacterBase::resumeAction(dt);
	}

	void setActionResume() override
	{
		unschedule(schedule_selector(CharacterBase::resumeActionLua));
		unschedule(schedule_selector(Ino::resumeAction));

		releaseControlled();

		_isArmored = false;
	}
};
