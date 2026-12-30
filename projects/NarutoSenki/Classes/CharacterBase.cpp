#include "CharacterBase.h"
#include "Core/Provider.hpp"
#include "HudLayer.h"
#include "GameLayer.h"
#include "LoadLayer.h"
#include "GameMode/GameModeImpl.h"
#include "MyUtils/CCShake.h"
#include "Systems/AiCompat.hpp"
#include "Systems/CommandSystem.hpp"
#include "Systems/BuffSystem.hpp"
#include "Systems/SummonSystem.hpp"
#include "Systems/LuaAI.hpp"
#include "Systems/MirrorShadowSystem.hpp"
#include "Utils/Debug/UnitDebug.hpp"

CharacterBase::CharacterBase()
{
	_state = State::WALK;

	_idleAction = nullptr;
	_nAttackAction = nullptr;
	_walkAction = nullptr;
	_hurtAction = nullptr;
	_airHurtAction = nullptr;
	_knockDownAction = nullptr;
	_floatAction = nullptr;
	_deadAction = nullptr;
	_skill1Action = nullptr;
	_skill2Action = nullptr;
	_skill3Action = nullptr;
	_skill4Action = nullptr;
	_skill5Action = nullptr;

	gearCKRValue = 0;
	gearRecoverValue = 0;
	isAttackGainCKR = false;
	isGearCD = false;
	hasArmorBroken = false;
	hasArmor = false;
	battleCondiction = 0;
	hearts = 0;
	isHurtingTower = false;
	damageEffectCount = 0;

	_isSuicide = false;

	_charId = 0;
	_backY = 0;
	_diretionY = 0;

	_isAllAttackLocked = false;
	_isOnlySkillLocked = false;
	_sAttack1isDouble = false;
	_sAttack2isDouble = false;
	_sAttack3isDouble = false;
	_sAttack4isDouble = false;

	_moveAction = nullptr;
	_jumpUPAction = nullptr;
	_floatUPAction = nullptr;

	_hurtFromLeft = false;
	_hurtFromRight = false;
	_isFlipped = false;
	_isHitOne = false;
	_isCatchOne = false;
	_isHealing = false;
	_isVisable = true;
	_isSticking = false;
	_isControlled = false;

	_isCanSkill1 = true;
	_isCanSkill2 = true;
	_isCanSkill3 = true;
	_isCanItem1 = true;
	_isCanOugis1 = false;
	_isCanOugis2 = false;

	_isCanGear00 = false;
	_isCanGear03 = false;
	_isCanGear06 = false;
	_gearBoostBase = 0;

	enemyCombatPoint = 0;
	// totalCombatPoint = 0;
	friendCombatPoint = 0;

	isBaseDanger = false;

	_sAttackCombatPoint1 = 0;
	_sAttackCombatPoint2 = 0;
	_sAttackCombatPoint3 = 0;
	_sAttackCombatPoint4 = 0;
	_sAttackCombatPoint5 = 0;

	_master = nullptr;
	_controller = nullptr;
	_secmaster = nullptr;
	_slayer = nullptr;
	_sticker = nullptr;

	_mainTarget = nullptr;

	_deadNum = 0;
	_flogNum = 0;

	_knockLength = 0;
	_knockDirection = false;

	_originY = 0;

	_tempAttackValue1 = nullptr;

	_healBuffEffect = nullptr;
	_powerBuffEffect = nullptr;
	_skillBuffEffect = nullptr;
	_healItemEffect = nullptr;
	_speedItemEffect = nullptr;
	_dehealBuffEffect = nullptr;

	_buffStartTime = 0;
	_debuffStartTime = 0;
	_heartEffect = nullptr;

	_shadow = nullptr;

	_healBuffValue = 0;
	_skillUPBuffValue = 0;
	_skillChangeBuffValue = 0;
	_dehealBuffValue = 0;
	_powerUPBuffValue = 0;
	_hpBar = nullptr;

	_defense = 0;
	_exp = 0;
	_level = 1;

	_isInvincible = false;
	_isTaunt = false;
	_isArmored = false;

	_rebornTime = 5;

	_markPoint = Vec2(0, 0);
	_startPoint = Vec2(0, 0);

	rebornLabelTime = 0;

	_isAI = false;

	_actionFlag = ActionFlag::None;

	_affectedByTower = false;
}

void CharacterBase::setID(const string &name, Role role, Group group)
{
}

void CharacterBase::setHPbar()
{
}

void CharacterBase::setShadows()
{
}

void CharacterBase::onEnter()
{
	Sprite::onEnter();
	// Tunda satu frame: menambah child saat GameLayer sedang me-loop child-nya bisa crash.
	if (!_mirrorAttached)
		scheduleOnce(schedule_selector(CharacterBase::deferAttachMirror), 0.0f);
}

void CharacterBase::deferAttachMirror(float)
{
	attachMirrorShadow();
}

void CharacterBase::attachMirrorShadow()
{
	if (_mirrorAttached)
		return;

	auto layer = getGameLayer();
	if (!layer || getParent() != static_cast<Node *>(layer))
		return;
	if (isTower() || isGuardian())
		return;

	if (auto mirror = MirrorSprite::create(this))
	{
		_mirrorAttached = true;
		layer->addChild(mirror, kShadowOrder);
	}
}

void CharacterBase::changeHPbar()
{
}

void CharacterBase::updateDataByLVOnly()
{
	uint32_t maxHP = getMaxHP();
	uint32_t nAtkValue = getNAttackValue();
	if (_level >= 2)
	{
		_isCanOugis1 = true;
		if (isPlayer())
		{
			getGameLayer()->setCKRLose(false);
			getGameLayer()->removeOugisMark(1);
		}
		maxHP += 500;
		nAtkValue += 9;
		_rebornTime += 1;
	}
	if (_level >= 3)
	{
		maxHP += 1000;
		nAtkValue += 18;
		_rebornTime += 2;
	}
	if (_level >= 4)
	{
		_isCanOugis2 = true;
		if (isPlayer())
		{
			getGameLayer()->setCKRLose(true);
			getGameLayer()->removeOugisMark(2);
		}
		maxHP += 2000;
		nAtkValue += 27;
		_rebornTime += 3;
	}
	if (_level >= 5)
	{
		maxHP += 2500;
		nAtkValue += 36;
		_rebornTime += 4;
	}
	if (_level >= 6)
	{
		maxHP += 3000;
		nAtkValue += 45;
		_rebornTime += 5;
	}
	setMaxHPValue(maxHP, false);
	setNAttackValue(nAtkValue);
}

void CharacterBase::readData(CCArray *tmpData, string &attackType, uint32_t &attackValue, int &attackRangeX, int &attackRangeY, uint32_t &cooldown, int &combatPoint)
{
	CCDictionary *tmpDict;
	// data dibaca berdasarkan urutan, jadi displaySize tidak ikut dihitung
	uint32_t index = 0;

	for (uint32_t i = 0; i < tmpData->count(); ++i)
	{
		tmpDict = (CCDictionary *)(tmpData->objectAtIndex(i));
		if (tmpDict->objectForKey("displaySize"))
			continue;
		switch (index++)
		{
		case 0:
			attackType = tmpDict->valueForKey("attackType")->m_sString;
			break;
		case 1:
			attackValue = tmpDict->valueForKey("attackValue")->uintValue();
			break;
		case 2:
			attackRangeX = tmpDict->valueForKey("attackRangeX")->intValue();
			break;
		case 3:
			attackRangeY = tmpDict->valueForKey("attackRangeY")->intValue();
			break;
		case 4:
			cooldown = tmpDict->valueForKey("cd")->uintValue();
		case 5:
			combatPoint = tmpDict->valueForKey("combatPoint")->intValue();
		}
	}
}

void CharacterBase::applyDisplaySize(CCArray *animationArray)
{
	constexpr float kStep = 0.1f;	 // besar perubahan per 1 angka
	constexpr float kMinScale = 0.1f; // supaya unit tidak hilang / terbalik

	_displayScale = 1.0f;
	_eventScale = 1.0f;
	if (animationArray && animationArray->count() > 0)
	{
		auto idleAction = (CCArray *)(animationArray->objectAtIndex(0));
		auto data = (CCArray *)(idleAction->objectAtIndex(0));
		for (uint32_t i = 0; i < data->count(); ++i)
		{
			auto dict = (CCDictionary *)(data->objectAtIndex(i));
			if (dict->objectForKey("displaySize"))
				_displayScale = std::max(kMinScale, 1.0f + dict->valueForKey("displaySize")->floatValue() * kStep);
		}
	}
	setScale(_displayScale);
}

void CharacterBase::setEventSize(float value)
{
	const float factor = std::max(0.1f, 1.0f + value * 0.1f);
	// lepas faktor lama dulu supaya tidak menumpuk (skala bullet 0.8 tetap terjaga)
	setScale(getScale() / _eventScale * factor);
	_eventScale = factor;
}

void CharacterBase::setRotated(float degrees)
{
	_eventDegrees = degrees;
	const float rotation = isFlipX() ? -degrees : degrees;
	// hanya ganti bagian dari event, rotasi dari kode lain tetap terjaga
	setRotation(getRotation() - _eventRotation + rotation);
	_eventRotation = rotation;
}

void CharacterBase::visit()
{
	if (_eventDegrees != 0.0f)
		setRotated(_eventDegrees);
	Sprite::visit();
}

void CharacterBase::update(float dt)
{
	updateControl();

	// Armored2 (#Buff): kebal crowd control selama buff TIDAK aktif; dijaga tiap frame supaya reset _isArmored lain tidak menghapusnya.
	if (_luaArmored2 < 0)
	{
		_luaArmored2 = 0;
		if (const auto *bdefs = AiCompat::buffDefs(getName()))
			for (auto &d : *bdefs)
				if (d.armored2)
					_luaArmored2 = 1;
	}
	if (_luaArmored2 > 0 && !_luaBuff && _state != State::DEAD)
		_isArmored = true;

	if (_healBuffEffect)
	{
		_healBuffEffect->setPositionX(getContentSize().width / 2 + (_isFlipped ? 2 : -2));
	}
	if (_powerBuffEffect)
	{
		_powerBuffEffect->setPositionX(getContentSize().width / 2 + (_isFlipped ? 2 : -2));
	}
	if (_skillBuffEffect)
	{
		_skillBuffEffect->setPositionX(getContentSize().width / 2);
	}

	if (_heartEffect)
	{
		_heartEffect->setPositionX(getContentSize().width / 2 + (_isFlipped ? 22 : -22));
	}

	if (_healItemEffect)
	{
		_healItemEffect->setPosition(Vec2(_isFlipped ? getContentSize().width / 2 + 16 : getContentSize().width / 2 - 16,
										  _height));
	}

	if (_speedItemEffect)
	{
		_speedItemEffect->setPosition(Vec2(_isFlipped ? getContentSize().width / 2 + 16 : getContentSize().width / 2 - 16,
										   _height));
	}

	/*if(_kaguraEffect){
		_kaguraEffect->setPosition(Vec2(getPositionX(),getPositionY()+getContentSize().height/2));
	}*/

	if (_dehealBuffEffect)
	{
		_dehealBuffEffect->setPositionX(getContentSize().width / 2);
	}

	if (_shadow)
	{
		_shadow->setPosition(Vec2(getPositionX(), _originY ? _originY : getPositionY()));
		// bayangan biasa disembunyikan untuk unit yang sedang dipantulkan
		_shadow->setOpacity(MirrorShadow::applies(this) ? 0 : 255);
	}

	if (!_isControlled && _state != State::DEAD)
	{
		if (isPlayerOrCom())
		{
			if (isNotGuardian())
			{
				if (isKonohaGroup() && getPositionX() <= 11 * 32)
				{
					_isHealing = true;
					if (getHpPercent() < 1.0f)
					{
						scheduleOnce(schedule_selector(CharacterBase::setRestore), 1.0f);
					}
				}
				else if (isAkatsukiGroup() && getPositionX() >= 85 * 32)
				{
					_isHealing = true;
					if (getHpPercent() < 1.0f)
					{
						scheduleOnce(schedule_selector(CharacterBase::setRestore), 1.0f);
					}
				}
				else
				{
					_isHealing = false;
				}
			}
		}
	}

	if (_state == State::WALK)
	{
		_desiredPosition = getPosition() + (_velocity * dt);

		if (isPlayer() && !_isAI && !_isInvincible && !_isArmored)
		{
			// save the stop Area
			for (auto tower : getGameLayer()->_TowerArray)
			{
				if (tower)
				{
					int metaWidth = 96;
					int metaHeight = 128;
					int metaX = tower->getPositionX() - metaWidth / 2;
					int metaY = tower->getPositionY() - metaHeight / 2;
					Rect rect = Rect(metaX, metaY + 32, metaWidth, metaHeight - 64);

					if (rect.containsPoint(_desiredPosition))
					{
						_affectedByTower = true;

						float anchorYpoint = metaY + metaHeight / 2;
						if (getPositionY() > anchorYpoint)
						{
							_velocity = Vec2(0, 1 * _walkSpeed * kSpeedBase);
						}
						else
						{
							_velocity = Vec2(0, -1 * _walkSpeed * kSpeedBase);
						}
						_desiredPosition = getPosition() + (_velocity * dt);
					}
				}
			}

			if (_affectedByTower && checkHasMovement())
			{
				_affectedByTower = false;
			}
		}

		float posX = MIN(getGameLayer()->currentMap->getMapSize().width * getGameLayer()->currentMap->getTileSize().width,
						 MAX(0, _desiredPosition.x));

		// map height		: 10
		// backgroud height	: 4.5
		// floor height		: 5.5
		float poxY = MIN(getGameLayer()->currentMap->getTileSize().height * 5.5, MAX(0, _desiredPosition.y));

		setPosition(Vec2(posX, poxY));
		getGameLayer()->reorderChild(this, -getPositionY());
		if (isPlayerOrCom())
		{
			CCNotificationCenter::sharedNotificationCenter()->postNotification("updateMap", this);
		}
	}

	if (_hpBar)
	{
		_hpBar->setPositionX(getContentSize().width / 2 - _hpBar->getHPBottom()->getContentSize().width / 2);
	}
}

void CharacterBase::updateHpBarPosition(float dt)
{
	if (_hpBar)
	{
		_hpBar->setPositionX(getContentSize().width / 2 - _hpBar->getHPBottom()->getContentSize().width / 2);
		_hpBar->setPositionY(getHeight());
	}
}

void CharacterBase::acceptAttack(Ref *object)
{
	auto attacker = (CharacterBase *)object;
	bool isCannotMiss = false;

	if (_state == State::SPAWN) // kebal selama animasi Spawn
		return;

	if (!onAcceptAttack(attacker))
		return;

	if (attacker->formName() == HeroEnum::Hiruzen && attacker->_state == State::O2ATTACK)
	{
		isCannotMiss = true; // TODO: Add this as a parameter of CharacterBase::acceptAttack
	}

	if (getGroup() != attacker->getGroup() &&
		_isVisable &&
		(!_isInvincible || isCannotMiss) &&
		!_luaImmune && // AiCompat.lua (#Buff): Imun
		_state != State::DEAD)
	{
		// Tower
		if (isTower())
		{
			bool isHit = false;
			if (attacker->_attackType == "nAttack" &&
				attacker->_effectType != "f_hit" &&
				attacker->_effectType != "c_hit" &&
				attacker->_effectType != "o_hit" &&
				attacker->_effectType != "b_hit" &&
				attacker->_effectType != "bc_hit")
			{
				if (setHitBox().intersectsRect(attacker->setHalfBox()))
				{
					isHit = true;
				}
			}
			else if (attacker->_effectType == "n_hit")
			{
				bool isHitX = false;
				float distanceX = (attacker->getPosition() - getPosition()).x;

				float atkRangeX = attacker->_attackRangeX + attacker->getContentSize().width / 2 + getContentSize().width / 2;

				if (!attacker->_isFlipped && distanceX < 0 && -distanceX < atkRangeX)
				{
					_hurtFromLeft = true;
					isHitX = true;
				}
				else if (attacker->_isFlipped && distanceX > 0 && distanceX < atkRangeX)
				{
					_hurtFromRight = true;
					isHitX = true;
				}

				if (isHitX)
				{
					if (abs(getPositionY() - attacker->getPositionY()) <= attacker->_attackRangeY)
					{
						isHit = true;
					}
				}
			}

			if (isHit)
			{
				setDamage(attacker);

				if (!_isHitOne)
				{
					_isHitOne = true;
					auto call = CallFunc::create(std::bind(&CharacterBase::disableShack, this));
					auto delay = DelayTime::create(0.5f);
					auto seq = newSequence(CCShake::createWithStrength(0.1f, 2, 0), delay, call);
					runAction(seq);
				}
			}

			return;
		}
		// Bullet
		else if (attacker->isBullet())
		{
			if (setHitBox().intersectsRect(attacker->setHitBox()))
			{
				if (!onBulletHit(attacker))
					return;
				setDamage(attacker);

				if (AiCompat::behaviorIs(attacker->getName(), ProjectileEnum::HiraishinKunai) ||
					AiCompat::behaviorIs(attacker->getName(), ProjectileEnum::Shintenshin))
				{
					if (isPlayerOrCom() && isNotGuardian() && _state != State::DEAD)
					{
						attacker->stopAllActions();
						attacker->dealloc();

						if (AiCompat::behaviorIs(attacker->getName(), ProjectileEnum::Shintenshin) && !attacker->_isCatchOne)
						{
							attacker->_isCatchOne = true;
							if (attacker->_master)
							{
								_isControlled = true;
								_controller = attacker->_master;

								if (attacker->_master->_state == State::O2ATTACK)
								{
									attacker->_master->stopAllActions();
									attacker->_master->runAction(createAnimation(attacker->_master->skillSPC1Array, 10, false, false));
									attacker->_master->scheduleOnce(schedule_selector(CharacterBase::resumeActionLua), 15);
									attacker->_master->_isArmored = true;
									attacker->_master->_isInvincible = false;
								}

								if (_controller->isPlayer())
								{
									unschedule(schedule_selector(CharacterBase::setAI));
									_isAI = false;
									// Set controlled character to player
									getGameLayer()->controlChar = this;
									getGameLayer()->currentPlayer = this;
									// Ougis2 Ino menandai skill belum selesai (SkillFinish = false) dan tidak pernah di-reset selama
									// Ino diam mengendalikan hero ini -> tombol skill hero yang dikendalikan terkunci. Buka kuncinya.
									getGameLayer()->setSkillFinish(true);
									getGameLayer()->getHudLayer()->updateSkillButtons();
									getGameLayer()->getHudLayer()->syncSkillCooldowns();
									idle();
								}

								if (isPlayer())
								{
									doAI();
									getGameLayer()->getHudLayer()->_isAllButtonLocked = true;
								}
								changeGroup();
							}
						}
					}
				}
			}

			return;
		}
		else
		{
			bool isHitX = false;

			float distanceX = (attacker->getPosition() - getPosition()).x;

			float atkRangeX = attacker->_attackRangeX + attacker->getContentSize().width / 2 + getContentSize().width / 2;

			if (attacker->_attackType == "aAttack")
			{
				if (abs(distanceX) <= atkRangeX)
				{
					isHitX = true;
				}
			}
			else
			{
				if (!attacker->_isFlipped && distanceX < 0 && -distanceX < atkRangeX)
				{
					_hurtFromLeft = true;
					isHitX = true;
				}
				else if (attacker->_isFlipped && distanceX > 0 && distanceX < atkRangeX)
				{
					_hurtFromRight = true;
					isHitX = true;
				}
			}

			if (isHitX)
			{
				float attackerPosY;
				float currentPosY;
				if (attacker->_state == State::JUMP)
					attackerPosY = attacker->_originY;
				else
					attackerPosY = attacker->getPositionY();

				if (_state == State::FLOAT || _state == State::JUMP || _state == State::AIRHURT)
					currentPosY = _originY;
				else
					currentPosY = getPositionY();

				if (abs(currentPosY - attackerPosY) <= attacker->_attackRangeY)
				{
					auto hitType = attacker->_effectType;

					// hit or not !
					attacker->_isHitOne = true;

					// record the slayer
					_slayer = attacker;

					// flog hurt
					if (isFlog())
					{
						if (hitType == "o_hit")
						{
							setKnockLength(48);
							setKnockDirection(attacker->_isFlipped);
							hurt();
						}
						else if (hitType == "ac_hit")
						{
							airHurt();
						}
						else if (hitType == "f_hit" || hitType == "bf_hit")
						{
							autoFlip(attacker);
							floatUP(64, true);
						}
						else if (hitType == "f2_hit")
						{
							autoFlip(attacker);
							floatUP(128, true);
						}
						else if (hitType == "b_hit")
						{
							autoFlip(attacker);
							floatUP(16, false);
						}
						else if (hitType == "ab_hit")
						{
							absorb(attacker->getPosition(), true);
						}
						else if (hitType == "s_hit")
						{
							absorb(attacker->getPosition(), false);
						}
					}
					// hero hurt
					else if (isPlayerOrCom() || isClone())
					{
						if (hitType == "l_hit")
						{
							if (!_isArmored)
							{
								setKnockLength(32);
							}
							hurt();
						}
						else if (hitType == "c_hit" ||
								 hitType == "bc_hit")
						{
							if (!_isArmored)
							{
								setKnockLength(1);
							}

							if (attacker->formName() == HeroEnum::Kakuzu && _sticker)
							{
								CharacterBase *stHero = _sticker;
								if (stHero->formName() == HeroEnum::Kakuzu && stHero->hearts <= 4)
								{
									attacker->hearts += 1;

									if (attacker->_heartEffect)
									{
										auto frame = getSpriteFrame("Heart_Effect_{:02d}", attacker->hearts);
										attacker->_heartEffect->setDisplayFrame(frame);
									}
								}

								if (attacker->isPlayer() && attacker->hearts > 0)
								{
									int monCount = 0;
									for (auto mo : attacker->getMonsterArray())
									{
										if (!AiCompat::behaviorIs(mo->getName(), "Traps"))
										{
											monCount++;
										}
									}

									if (monCount < 3 && attacker->getLV() >= 2)
									{
										getGameLayer()->getHudLayer()->skill4Button->unLock();
									}
								}
							}
							else if (attacker->formName() == HeroEnum::Nagato && _sticker)
							{
								CharacterBase *stHero = _sticker;
								if (stHero->formName() == HeroEnum::Nagato && stHero->hearts <= 2)
									attacker->hearts += 1;
							}

							hurt();
						}
						else if (hitType == "ts_hit")
						{
							if (!_isArmored)
							{
								setKnockLength(1);
							}
							if (hurt() &&
								(!attacker->_isCatchOne || AiCompat::behaviorIs(attacker->getName(), SkillEnum::FakeMinato)))
							{
								attacker->_isCatchOne = true;
								if (attacker->_master)
								{
									if (AiCompat::behaviorIs(attacker->getName(), SkillEnum::FakeMinato))
									{
										setPosition(Vec2(attacker->_master->_isFlipped ? attacker->_master->getPositionX() - 64 : attacker->_master->getPositionX() + 64,
														 attacker->_master->getPositionY() + 2));
									}
									else
									{
										setPosition(Vec2(attacker->_master->_isFlipped ? attacker->_master->getPositionX() - 48 : attacker->_master->getPositionX() + 48,
														 attacker->_master->getPositionY()));
									}

									CCNotificationCenter::sharedNotificationCenter()->postNotification("updateMap", this);
									getGameLayer()->reorderChild(this, -getPositionY());
								}
							}
						}
						else if (hitType == "sl_hit")
						{
							if (!_isArmored)
							{
								setKnockLength(1);
							}
							hurt();
							if (getWalkSpeed() == 224)
							{
								setWalkSpeed(112);
								schedule(schedule_selector(CharacterBase::disableDebuff), 3);
							}
						}
						else if (hitType == "ac_hit")
						{
							if (_state == State::FLOAT || _state == State::AIRHURT)
							{
								airHurt();
							}
							else
							{
								if (!_isArmored)
								{
									setKnockLength(1);
								}
								hurt();
							}
						}
						else if (hitType == "o_hit")
						{
							if (_state != State::OATTACK ||
								(_state == State::OATTACK &&
								 (attacker->_state == State::O2ATTACK ||
								  attacker->_state == State::OATTACK)))
							{
								if (!_isArmored)
								{
									setKnockLength(48);
								}
								setKnockDirection(attacker->_isFlipped);
								hardHurt(500, true, false, false, false);
							}
						}
						else if (hitType == "o2_hit")
						{
							if (!_isArmored)
							{
								setKnockLength(1);
							}
							setKnockDirection(attacker->_isFlipped);
							hardHurt(1000, true, false, false, true);
						}
						else if (hitType == "ob_hit")
						{
							if (!_isArmored)
							{
								setKnockLength(1);
							}
							setKnockDirection(attacker->_isFlipped);
							hardHurt(2000, true, false, false, true);

							if (_dehealBuffEffect)
							{
								_dehealBuffValue += 1000;
							}
							else
							{
								_dehealBuffValue = 1000;
								setBuffEffect("dhBuff");
								schedule(schedule_selector(CharacterBase::dehealBuff), 1);
							}
							scheduleOnce(schedule_selector(CharacterBase::disableBuff), 5);
						}
						else if (hitType == "ct_hit")
						{
							// AiCompat.lua (#Catch): "Rashomon = SandBall" -> reaksi tangkap mengikuti donor, bukan nama penyerang.
							const string ctDonor = AiCompat::catchDonor(attacker->getName(), attacker->aliasOrName());
							const bool ctHasDonor = !ctDonor.empty();
							const string ctName = ctHasDonor ? ctDonor : attacker->getName();
							// donor bergaya hero (Lee, Kakuzu, Tobi) memakai cabang "tanpa master" walau penyerang punya master
							const bool ctUseMaster = attacker->_master && !(ctHasDonor && AiCompat::catchIsHeroStyle(ctDonor));
							auto ctMasterIs = [&](const char *heroName)
							{
								if (ctHasDonor)
									return AiCompat::catchOwner(ctDonor) == heroName;
								return AiCompat::masterIs(attacker->_master->getName(), heroName, attacker->aliasOrName());
							};
							if (_state != State::OATTACK ||
								(_state == State::OATTACK &&
								 (attacker->_state == State::O2ATTACK ||
								  attacker->_state == State::OATTACK)))
							{
								if (attacker->_isCatchOne == false ||
									AiCompat::behaviorIs(ctName, SkillEnum::Shenwei))
								{
									if (ctUseMaster)
									{
										if (AiCompat::behaviorIs(ctName, SkillEnum::Kuroari) ||
											AiCompat::behaviorIs(ctName, SkillEnum::Shenwei) ||
											AiCompat::behaviorIs(ctName, SkillEnum::Sabaku) ||
											AiCompat::behaviorIs(ctName, SkillEnum::Shenwei2))
										{
											if (hardHurt(3000, false, true, false, false))
											{
												attacker->_isCatchOne = true;
												scheduleOnce(schedule_selector(CharacterBase::reCatched), 2.9f);
											}
										}
										else if (AiCompat::behaviorIs(ctName, SkillEnum::SandBall))
										{
											if (hardHurt(1000, false, true, false, false))
											{
												attacker->_isCatchOne = true;
												scheduleOnce(schedule_selector(CharacterBase::reCatched), 0.9f);
											}
										}
										else if (AiCompat::behaviorIs(ctName, SkillEnum::Monkey2))
										{
											if (hardHurt(1500, false, false, true, false))
											{
												attacker->_isCatchOne = true;
												setPosition(Vec2(attacker->getPositionX(), attacker->getPositionY() + 1));
												getGameLayer()->reorderChild(this, -getPositionY());
											}
										}
										else if (ctMasterIs(HeroEnum::Shikamaru))
										{
											bool underAttack = false;
											if (AiCompat::behaviorIs(ctName, SkillEnum::KageHand))
											{
												underAttack = hardHurt(6000, false, false, true, false);
												if (underAttack)
												{
													attacker->stopAllActions();
													attacker->schedule(schedule_selector(CharacterBase::getSticker), 0.1f);
													lbAttackerId = attacker->_master->getCharId();
													schedule(schedule_selector(CharacterBase::lostBlood), 1.0f);
													lostBloodValue = 400;
													scheduleOnce(schedule_selector(CharacterBase::removeLostBlood), 6.0f);
												}
											}
											else if (AiCompat::behaviorIs(ctName, SkillEnum::QuanRen) ||
													 AiCompat::behaviorIs(ctName, SkillEnum::KageBom))
											{
												underAttack = hardHurt(3000, false, false, true, false);
											}

											if (underAttack)
											{
												attacker->_isCatchOne = true;
												setPosition(Vec2(attacker->getPositionX(), attacker->getPositionY() + 1));
												getGameLayer()->reorderChild(this, -getPositionY());
											}
										}
										else if (ctMasterIs(HeroEnum::Itachi) ||
												 ctMasterIs(HeroEnum::Chiyo))
										{
											bool underAttack = false;

											if (ctMasterIs(HeroEnum::Chiyo))
											{
												underAttack = hardHurt(2000, false, false, true, false);
											}
											else
											{
												underAttack = hardHurt(3000, false, false, true, false);
											}
											if (underAttack)
											{
												attacker->_isCatchOne = true;
												setPosition(Vec2(attacker->getPositionX() + 2, attacker->getPositionY() - 2));
												getGameLayer()->reorderChild(this, -getPositionY());
											}
										}
										else if (ctMasterIs(HeroEnum::Nagato))
										{
											bool underAttack = false;

											if (ctName == HeroEnum::NarakaPath)
												underAttack = hardHurt(2000, false, false, true, false);

											if (underAttack)
											{
												attacker->_isCatchOne = true;
												setPosition(Vec2(getPositionX() + (_isFlipped ? -30 : 30), getPositionY() - 10));
												getGameLayer()->reorderChild(this, -getPositionY());
											}
										}
									}
									else
									{
										if (ctName == HeroEnum::Lee ||
											ctName == HeroEnum::RockLee)
										{
											if (hardHurt(1000, false, true, false, false))
											{
												attacker->_isCatchOne = true;
												scheduleOnce(schedule_selector(CharacterBase::reCatched), 1.1f);
											}
										}
										else if (ctName == HeroEnum::Kakuzu)
										{
											bool underAttack = false;

											if (!_isArmored)
											{
												setKnockLength(1);
											}
											underAttack = hardHurt(1500, false, false, true, true);

											if (underAttack)
											{
												attacker->_isCatchOne = true;
												setPosition(Vec2(attacker->getPositionX() + (attacker->_isFlipped ? -28 : 28), attacker->getPositionY() - 1));
												setFlipX(attacker->_isFlipped ? false : true);
												getGameLayer()->reorderChild(this, -getPositionY());
											}
										}
										else if (ctName == HeroEnum::Tobi)
										{
											if (!_isArmored)
											{
												setKnockLength(1);
											}
											hardHurt(1000, true, false, false, false);
										}
									}
								}
							}
						}
						else if (hitType == "f_hit" || hitType == "bf_hit")
						{
							autoFlip(attacker);
							if (_state != State::OATTACK ||
								(_state == State::OATTACK &&
								 (attacker->_state == State::O2ATTACK ||
								  attacker->_state == State::OATTACK)))
							{
								floatUP(64, true);
							}
						}
						else if (hitType == "f2_hit")
						{
							autoFlip(attacker);
							if (_state != State::OATTACK ||
								(_state == State::OATTACK &&
								 (attacker->_state == State::O2ATTACK ||
								  attacker->_state == State::OATTACK)))
							{
								floatUP(128, true);
							}
						}
						else if (hitType == "b_hit")
						{
							autoFlip(attacker);

							if (_state != State::OATTACK ||
								(_state == State::OATTACK &&
								 (attacker->_state == State::O2ATTACK ||
								  attacker->_state == State::OATTACK)))
							{
								floatUP(16, false);
							}
						}
						else if (hitType == "ab_hit")
						{
							absorb(attacker->getPosition(), true);
						}
						else if (hitType == "s_hit")
						{
							absorb(attacker->getPosition(), false);
						}
					}

					if (onHit(attacker))
						setDamage(attacker);
				}
			}
		}
	}
}

FiniteTimeAction *CharacterBase::createAnimation(CCArray *ationArray, uint8_t fps, bool isLoop, bool isReturnToIdle)
{
	if (ationArray == nullptr || ationArray->count() == 0)
		return nullptr;

	Vector<SpriteFrame *> spriteFrames;
	Vector<FiniteTimeAction *> list;
	Animation *tempAnimation;
	FiniteTimeAction *tempAction;
	FiniteTimeAction *seq;
	Ref *tObject;
	bool hasContinue = false; // action ini punya <e type="setContinue">
	bool hasControl = false;  // action ini punya <e type="setControl">


	CCARRAY_FOREACH(ationArray, tObject)
	{
		auto dic = (CCDictionary *)tObject;
		CCDictElement *ele = nullptr;

		CCDICT_FOREACH(dic, ele)
		{
			const string key(ele->getStrKey());
			const string keyValue(dic->valueForKey(key)->m_sString);
			if (key == "f")
			{
				auto frame = getSpriteFrame(keyValue);
				if (frame)
					spriteFrames.pushBack(frame);
				else
					CCLOG("[createAnimation] %s: frame '%s' tidak ada di cache (plist belum dimuat?), dilewati", getName().c_str(), keyValue.c_str());
			}
			else
			{
				tempAnimation = Animation::createWithSpriteFrames(spriteFrames, 1.0f / fps);
				tempAction = Animate::create(tempAnimation);

				list.pushBack(tempAction);
				if (key == "setAttackBox")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setAttackBox, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setSound")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setSound, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setDSound")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setDSound, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setDelay")
				{
					float delayTime = dic->valueForKey(key)->intValue();
					auto delay = DelayTime::create(delayTime / 100.0f);
					list.pushBack(delay);
				}
				else if (key == "setDisplaySize")
				{
					float value = dic->valueForKey(key)->floatValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::setEventSize, this, value));
					list.pushBack(call);
				}
				else if (key == "setRotated")
				{
					float degrees = dic->valueForKey(key)->floatValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::setRotated, this, degrees));
					list.pushBack(call);
				}
				else if (key == "setContinue")
				{
					list.pushBack(CallFunc::create(std::bind(&CharacterBase::setContinue, this, keyValue)));
					hasContinue = true;
				}
				else if (key == "setSpawn")
				{
					list.pushBack(CallFunc::create(std::bind(&CharacterBase::setSpawn, this, keyValue)));
				}
				else if (key == "setShake") // kiri-kanan
				{
					list.pushBack(CallFunc::create(std::bind(&CharacterBase::setShake, this, keyValue, true, false)));
				}
				else if (key == "setShake2") // atas-bawah
				{
					list.pushBack(CallFunc::create(std::bind(&CharacterBase::setShake, this, keyValue, false, true)));
				}
				else if (key == "setShake3") // acak X/Y
				{
					list.pushBack(CallFunc::create(std::bind(&CharacterBase::setShake, this, keyValue, true, true)));
				}
				else if (key == "setDShake")
				{
					list.pushBack(CallFunc::create(std::bind(&CharacterBase::setDShake, this, keyValue, true, false)));
				}
				else if (key == "setDShake2")
				{
					list.pushBack(CallFunc::create(std::bind(&CharacterBase::setDShake, this, keyValue, false, true)));
				}
				else if (key == "setDShake3")
				{
					list.pushBack(CallFunc::create(std::bind(&CharacterBase::setDShake, this, keyValue, true, true)));
				}
				else if (key == "setRandomMon")
				{
					list.pushBack(CallFunc::create(std::bind(&CharacterBase::setRandomMon, this, keyValue)));
				}
				else if (key == "setRandomBullet")
				{
					list.pushBack(CallFunc::create(std::bind(&CharacterBase::setRandomBullet, this, keyValue)));
				}
				else if (key == "setRandomSpawn")
				{
					list.pushBack(CallFunc::create(std::bind(&CharacterBase::setRandomSpawn, this, keyValue)));
				}
				else if (key == "setRandomSound")
				{
					list.pushBack(CallFunc::create(std::bind(&CharacterBase::setRandomSound, this, keyValue)));
				}
				else if (key == "setZoomIn")
				{
					list.pushBack(CallFunc::create(std::bind(&CharacterBase::setZoomIn, this, dic->valueForKey(key)->intValue())));
				}
				else if (key == "setZoomOut")
				{
					list.pushBack(CallFunc::create(std::bind(&CharacterBase::setZoomOut, this, dic->valueForKey(key)->intValue())));
				}
				else if (key == "setMove")
				{
					int moveLength = dic->valueForKey(key)->intValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::setMove, this, moveLength));
					list.pushBack(call);
				}
				else if (key == "setSkillEffect")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setSkillEffect, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setJump")
				{
					bool jumpDirection = dic->valueForKey(key)->boolValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::setJump, this, jumpDirection));
					list.pushBack(call);
				}
				else if (key == "setCharge")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::getCollider, this));
					list.pushBack(call);
					int moveLength = dic->valueForKey(key)->intValue();
					call = CallFunc::create(std::bind(&CharacterBase::setCharge, this, moveLength));
					list.pushBack(call);
				}
				else if (key == "setChargeB")
				{
					int moveLength = dic->valueForKey(key)->intValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::setChargeB, this, moveLength));
					list.pushBack(call);
				}
				else if (key == "setClone")
				{
					int cloneTime = dic->valueForKey(key)->intValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::setClone, this, cloneTime));
					list.pushBack(call);
				}
				else if (key == "setMon")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setMon, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setFont")
				{
					// const char *split = ",";
					// char *p;
					// char str[] = char[strlen(keyValue)];
					// strcpy(str, keyValue);
					// p = strtok(str, split);
					// vector<string> valueVector;
					// while (p != nullptr)
					// {
					// 	valueVector.push_back(p);
					// 	p = strtok(nullptr, split);
					// }

					// auto call = CallFunc::create(std::bind(&CharacterBase::setFontEffect, this, valueVector));
					// list.pushBack(call);
				}
				else if (key == "setControl")
				{
					hasControl = true;
					auto call = CallFunc::create(std::bind(&CharacterBase::setControl, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setBuff")
				{
					int buffValue = dic->valueForKey(key)->intValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::setBuff, this, buffValue));
					list.pushBack(call);
				}
				else if (key == "setCommand")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setCommand, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setDetonation")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::dealloc, this));
					list.pushBack(call);
				}
				else if (key == "setBullet")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setBullet, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setMonAttack")
				{
					int skillNum = dic->valueForKey(key)->intValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::setMonAttack, this, skillNum));
					list.pushBack(call);
				}
				else if (key == "setTrap")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setTrap, this, keyValue));
					list.pushBack(call);
				}
				else if (key == "setActionResume")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::fireActionResume, this));
					list.pushBack(call);
				}
				else if (key == "setActionResume2")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setActionResume2, this));
					list.pushBack(call);
				}
				else if (key == "setShadow")
				{
					auto frame = spriteFrames.at(spriteFrames.size() - 1);
					auto call = CallFunc::create(std::bind(&CharacterBase::setShadow, this, frame));
					list.pushBack(call);
				}
				else if (key == "setTransform")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setTransform, this));
					list.pushBack(call);
				}
				else if (key == "setOugis")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setOugis, this));
					list.pushBack(call);
				}
				else if (key == "stopJump")
				{
					int stopTime = dic->valueForKey(key)->intValue();
					auto call = CallFunc::create(std::bind(&CharacterBase::stopJump, this, stopTime));
					list.pushBack(call);
				}
				else if (key == "setFlipped")
				{
					auto call = CallFunc::create(std::bind(&CharacterBase::setCharFlip, this));
					list.pushBack(call);
				}

				spriteFrames.clear();
			}
		}
	}
	if (!spriteFrames.empty())
	{
		tempAnimation = Animation::createWithSpriteFrames(spriteFrames, 1.0f / fps);
		tempAction = Animate::create(tempAnimation);
		list.pushBack(tempAction);
	}

	// kunci lagi saat action selesai (sebelum idle / aksi lanjutan)
	if (hasControl && !isLoop)
		list.pushBack(CallFunc::create([this]() { _controlUnlocked = false; }));

	if (isLoop)
	{
		seq = RepeatForever::create(Sequence::create(list));
	}
	else
	{
		if (isReturnToIdle)
		{
			auto call = hasContinue
				? CallFunc::create([this]() {
					// sudah lompat lewat setContinue: jangan timpa aksi tujuan dengan idle()
					if (_justContinued)
						_justContinued = false;
					else
						idle();
				})
				: CallFunc::create(std::bind(&CharacterBase::idle, this));
			list.pushBack(call);
		}

		seq = Sequence::create(list);
	}

	return seq;
}

void CharacterBase::setCharFlip()
{
	if (_isFlipped)
	{
		setFlipX(false);
		_isFlipped = false; // TODO: Upgrade to V4 then use Sprite::_isFlippedX instead
	}
	else
	{
		setFlipX(true);
		_isFlipped = true;
	}
}

void CharacterBase::setShadow(SpriteFrame *frame)
{
	auto charN = Sprite::createWithSpriteFrame(frame);
	charN->setVisible(false);
	if (isKonohaGroup())
	{
		charN->setColor(ccGREEN);
	}
	else
	{
		charN->setColor(ccRED);
	}

	charN->setOpacity(180);
	charN->setAnchorPoint(Vec2(0.5, 0));
	charN->setFlipX(_isFlipped);
	charN->setPosition(getPosition());
	auto delay = DelayTime::create(0.1f);
	auto call = CallFunc::create(std::bind(&CharacterBase::enableShadow, this, charN));
	auto seq = newSequence(delay, call);
	charN->runAction(seq);
	getGameLayer()->addChild(charN, -getPositionY() - 1);
}

void CharacterBase::enableShadow(Sprite *charN)
{
	charN->setVisible(true);
	auto delay = DelayTime::create(0.1f);
	auto call = CallFunc::create(std::bind(&CharacterBase::disableShadow, this, charN));
	auto seq = newSequence(delay, call);
	charN->runAction(seq);
}

void CharacterBase::disableShadow(Sprite *charN)
{
	charN->stopAllActions();
	charN->removeFromParent();
}

void CharacterBase::setOugis()
{
	getGameLayer()->setOugis(this);
}

Rect CharacterBase::setHalfBox()
{
	Rect halfbox = Rect(_isFlipped ? getPositionX() - getContentSize().width / 2 : getPositionX(),
						getPositionY() + getContentSize().height / 2,
						getContentSize().width / 2,
						getContentSize().height / 2);
	return halfbox;
}

Rect CharacterBase::setHitBox()
{
	Rect hitbox = boundingBox();
	return hitbox;
}

void CharacterBase::disableHpBar(float dt)
{
	if (_hpBar)
		_hpBar->setVisible(false);
}

void CharacterBase::setDamage(CharacterBase *attacker)
{
	attacker->_boxHit = true;
	setDamage(attacker, attacker->_effectType, attacker->_attackValue + attacker->_inheritTrueDmg, _isFlipped);
}

void CharacterBase::setDamage(CharacterBase *attacker, const string &effectType, int attackValue, bool isFlipped)
{
	if (isTower())
	{
		if (_hpBar)
			_hpBar->setVisible(true);

		unschedule(schedule_selector(CharacterBase::disableHpBar));
		scheduleOnce(schedule_selector(CharacterBase::disableHpBar), 2.0f);
	}

	int criticalValue;
	uint32_t realValue;

	_slayer = attacker;
	CharacterBase *currentAttacker;
	if (attacker->_master)
		currentAttacker = attacker->_master;
	else
		currentAttacker = attacker;

	if (attacker->isGearCD || (attacker->_master && attacker->_master->isGearCD))
		criticalValue = rand() % 60 + 10;
	else
		criticalValue = rand() % 50;

	if (attacker->formName() == HeroEnum::Hidan && attacker->_skillChangeBuffValue)
	{
		realValue = attackValue + criticalValue;
	}
	else
	{
		bool isCannotMiss = false; // is this attack has 100 percent accuracy
		if (attacker->formName() == HeroEnum::Hiruzen && attacker->_state == State::O2ATTACK)
		{
			isCannotMiss = true;
		}

		if (isCannotMiss)
		{
			realValue = attackValue + criticalValue;
		}
		else if ((attacker->_master ||
				  attacker->_state == State::NATTACK) &&
				 attacker->hasArmorBroken)
		{
			realValue = attackValue + criticalValue;
		}
		else
		{
			if (attackValue <= _defense)
			{
				realValue = criticalValue;
			}
			else
			{
				realValue = attackValue - _defense + criticalValue;
				float decreaseRating = 0;
				if (hasArmor)
					decreaseRating += 0.25f;

				if (formName() == HeroEnum::Kakuzu && _skillChangeBuffValue)
					decreaseRating += 0.25f;

				if (formName() == HeroEnum::Chiyo)
				{
					for (auto mo : _monsterArray)
					{
						if (AiCompat::behaviorIs(mo->getName(), KugutsuEnum::Parents) && !mo->_skillChangeBuffValue && mo->_state != State::SATTACK)
						{
							Vec2 sp = mo->getPosition() - getPosition();
							if (sp.x <= 48)
								decreaseRating += 0.25f;
						}
					}
				}

				if (realValue < realValue * decreaseRating)
					realValue = 0;
				else
					realValue -= realValue * decreaseRating;
			}
		}
	}

#if COCOS2D_DEBUG
	Debug::PrintDamgeInfo(this, attacker, currentAttacker, attackValue, realValue, effectType);
#endif
	setHPValue(getHP() <= realValue ? 0 : getHP() - realValue);

	if (isClone() && _master && !_master->_isControlled)
	{
		uint32_t boundValue = 0;
		if (formName() == HeroEnum::Naruto)
			boundValue = realValue * 15 / 100;
		else if (formName() == HeroEnum::SageNaruto)
			boundValue = realValue * 25 / 100;
		else if (formName() == HeroEnum::RikudoNaruto)
			boundValue = realValue * 35 / 100;

		// 4v4
		if (Cheats >= kMaxCheats)
			boundValue = boundValue / 2;

		if (currentAttacker->isAttackGainCKR)
		{
			if (boundValue > boundValue * 25 / 100)
				boundValue -= boundValue * 25 / 100;
			else
				boundValue = 0;
		}

		_master->increaseAllCkrs(boundValue);
	}
	else if (!_isControlled)
	{
		uint32_t boundValue;

		if (_level == 5)
			boundValue = realValue + realValue * 5 / 100;
		else if (_level == 6)
			boundValue = realValue + realValue * 10 / 100;
		else
			boundValue = realValue;

		boundValue += realValue * gearCKRValue / 100;

		// 4v4
		if (Cheats >= kMaxCheats)
			boundValue = boundValue / 2;

		if (currentAttacker->isAttackGainCKR)
		{
			if (boundValue > boundValue * 25 / 100)
				boundValue -= boundValue * 25 / 100;
			else
				boundValue = 0;
		}

		bool isGainable = true;
		if (formName() == HeroEnum::Tsunade && _skillChangeBuffValue)
			isGainable = false;
		if (attacker->formName() == HeroEnum::Hinata && attacker->_skillUPBuffValue)
			isGainable = false;

		if (isGainable)
			increaseAllCkrs(boundValue);
	}

	if (isPlayerOrCom() && !currentAttacker->_isControlled)
	{
		uint32_t gainValue = 0;

		if (attacker->formName() == HeroEnum::Kisame && attacker->_skillChangeBuffValue)
		{
			if (currentAttacker->isAttackGainCKR)
				gainValue = realValue * 80 / 100;
			else
				gainValue = realValue * 65 / 100;
		}
		else if (currentAttacker->isAttackGainCKR)
		{
			gainValue = realValue * 15 / 100;
		}

		if (gainValue != 0)
			currentAttacker->increaseAllCkrs(gainValue);
	}

	if (isPlayer() || (isNotTower() &&
					   abs((getPosition() - getGameLayer()->currentPlayer->getPosition()).x) < winSize.width / 2))
	{
		// create damage value display
		bool _isDisplay = false;

		if (attacker->isPlayer() || isPlayer())
		{
			_isDisplay = true;
		}
		if (attacker->_master)
		{
			if (attacker->_master->isPlayer())
				_isDisplay = true;
		}

		if (_isDisplay)
		{
			if (criticalValue <= 20)
				setDamgeDisplay(realValue, Fonts::White);
			else if (criticalValue <= 40)
				setDamgeDisplay(realValue, Fonts::Yellow);
			else
				setDamgeDisplay(realValue, Fonts::Red);
		}

		// create damage effect
		if (isFlog() && attacker->isNotFlog())
		{
			if (effectType == "a_hit")
			{
				setDamgeEffect("a_hit");
			}
		}
		else if (attacker->isNotFlog())
		{
			setDamgeEffect(effectType);
		}
	}
}

void CharacterBase::setCoinDisplay(int num)
{
	Sprite *coinDisplay = Sprite::create();

	Sprite *coinSprite = Sprite::createWithSpriteFrameName("coin");
	coinSprite->setPosition(Vec2(14, 0));
	coinDisplay->addChild(coinSprite);

	auto rewardLabel = CCLabelBMFont::create(format("+{}", num).c_str(), Fonts::Yellow);
	rewardLabel->setPosition(Vec2(0, 0));
	rewardLabel->setScale(0.3f);
	coinDisplay->addChild(rewardLabel);

	coinDisplay->setPosition(Vec2(getPositionX(), getPositionY() + getContentSize().height / 2));
	getGameLayer()->addChild(coinDisplay, 5000);

	auto mv = MoveBy::create(0.5f, Vec2(0, 12));
	auto fadeOut = FadeOut::create(0.8f);
	auto call = CallFunc::create(std::bind(&CharacterBase::removeCoinDisplay, this, coinDisplay));
	auto sp = Spawn::create(fadeOut, mv, nullptr);
	auto seq = newSequence(sp, call);
	coinDisplay->runAction(seq);
}

void CharacterBase::removeCoinDisplay(Sprite *coinDisplay)
{
	coinDisplay->removeFromParent();
}

void CharacterBase::setDamgeDisplay(int value, const char *font)
{
	if (_damageArray.size() < 6)
	{
		auto damageFont = CCLabelBMFont::create(to_cstr(value), font);
		damageFont->setAnchorPoint(Vec2(0.5, 0.5));

		if (isFlog())
		{
			damageFont->setScale(0.6f);
			damageFont->setPosition(Vec2(getPositionX() + rand() % 16, getPositionY() + getHeight() + rand() % 4));
		}
		else
		{
			damageFont->setScale(0.8f);
			damageFont->setPosition(Vec2(getPositionX() + rand() % 16, getPositionY() + getHeight() + rand() % 16));
		}

		getGameLayer()->addChild(damageFont, kNumberOrder);
		_damageArray.push_back(damageFont);

		auto sd = ScaleBy::create(0.2f, 0.5f);
		auto call = CallFunc::create(std::bind(&CharacterBase::removeDamageDisplay, this));
		auto mv = MoveBy::create(0.4f, Vec2(0, 12));
		auto fadeOut = FadeOut::create(0.4f);
		auto sp = Spawn::create(fadeOut, mv, nullptr);
		auto seq = newSequence(sd, sp, call);
		damageFont->runAction(seq);
	}
}

void CharacterBase::removeDamageDisplay()
{
	if (_damageArray.size() > 0)
	{
		auto damageFont = _damageArray.at(0);
		damageFont->removeFromParent();
		_damageArray.erase(_damageArray.begin());
	}
}

void CharacterBase::setDamgeEffect(const string &type)
{
	if (isPlayer() || abs((getPosition() - getGameLayer()->currentPlayer->getPosition()).x) < winSize.width / 2)
	{
		if (damageEffectCount < 2)
		{
			if (isNotFlog())
			{
				Effect *ef = Effect::create(type, this);
				getGameLayer()->damageEffectBatch->addChild(ef, 5000);
			}
			else
			{
				Effect *ef = Effect::create(type, this);
				getGameLayer()->damageEffectBatch->addChild(ef);
			}

			damageEffectCount++;
		}
	}
}

void CharacterBase::setSkillEffect(const string &type)
{
	if (isPlayer() ||
		abs((getPosition() - getGameLayer()->currentPlayer->getPosition()).x) < winSize.width / 2)
	{
		const EffectDef *def = AiCompat::effectDef(getName(), type);
		const string behavior = def ? def->behavior : type;
		// lewat setSkillEffect, alias hanya untuk tampilan sekali putar
		if (def && behavior != "Bagua" && behavior != "Kagura" && behavior != "Hupo" &&
			behavior != "hp_restore" && behavior != "speedUp")
		{
			CCLOG("[EffectsBuff] %s: tampilan berulang dipakai lewat setBuff, bukan setSkillEffect", type.c_str());
			return;
		}

		Effect *ef = Effect::create(type, this, def);
		if (!ef)
			return;
		if (def && behavior != "Bagua")
			ef->setPosition(Vec2(getPositionX(), getPositionY() + getContentSize().height / 2));

		if (behavior == "Bagua" ||
			behavior == "Kujiyose")
		{
			getGameLayer()->addChild(ef, -500);
		}
		else if (type == "DarkFlame")
		{
			getGameLayer()->addChild(ef, -ef->getPositionY());
		}
		else if (def && ef->getTexture() != getGameLayer()->skillEffectBatch->getTexture())
		{
			// atlas sendiri tidak boleh masuk batch SkillEffect
			getGameLayer()->addChild(ef, kSkillEffectOrder);
		}
		else
		{
			getGameLayer()->skillEffectBatch->addChild(ef);
		}
	}
}

void CharacterBase::setItem(ABType type)
{
	if (_isControlled || _state == State::SPAWN)
		return;

	if (formName() == HeroEnum::Kankuro ||
		formName() == HeroEnum::Chiyo ||
		formName() == HeroEnum::Kiba ||
		formName() == HeroEnum::Kakuzu)
	{
		if (hasMonsterArrayAny())
		{
			for (auto mo : _monsterArray)
			{
				// unit ShareItem ditangani SummonSystem::shareItem, jangan dobel
				if (!AiCompat::behaviorIs(mo->getName(), "Traps") && !(mo->_luaDef && mo->_luaDef->shareItem))
				{
					mo->setItem(Item1);
				}
			}
		}
	}
	_isCanItem1 = false;
	if (isPlayer())
	{
		if (_isAI)
		{
			getGameLayer()->getHudLayer()->offCoin(to_cstr(50));
			getGameLayer()->getHudLayer()->item1Button->beganAnimation();
		}
	}
	else
	{
		minusCoin(50);
	}
	scheduleOnce(schedule_selector(Hero::enableItem1), 5.0f);

	const uint32_t hpRestore = 3000 + gearRecoverValue;
	if (_hpBar)
		restoreHpByItem(hpRestore);

	SummonSystem::shareItem(this, hpRestore);
}

void CharacterBase::restoreHpByItem(uint32_t value)
{
	increaseHpAndUpdateUI(value);

	if (!_isHealing && !_healItemEffect)
	{
		_healItemEffect = Effect::create("hp_restore", this);
		_healItemEffect->setPosition(Vec2(_isFlipped ? getContentSize().width / 2 + 16 : getContentSize().width / 2 - 16,
										  _height));
		addChild(_healItemEffect);
		//_isHealing=true;
	}
}

bool CharacterBase::setGear(GearType type)
{
	uint32_t gearCost;
	// The cost of [ 00 03 06 ] is 500
	if (static_cast<uint32_t>(type) % 3 == 0)
		gearCost = 500;
	else
		gearCost = 1000;

	if (getGearArray().size() <= 2 && getCoin() >= gearCost)
	{
		getGearArray().push_back(type);

		if (isPlayer())
			getGameLayer()->getHudLayer()->offCoin(to_cstr(gearCost));
		else
			minusCoin(gearCost);

		switch (type)
		{
		case GearType::Gear00:
			_isCanGear00 = true;
			break;
		case GearType::Gear01:
			gearCKRValue = 25;
			break;
		case GearType::Gear02:
			isAttackGainCKR = true;
			break;
		case GearType::Gear03:
			_isCanGear03 = true;
			break;
		case GearType::Gear04:
			if (hasTempAttackValue1())
			{
				setTempAttackValue1(getTempAttackValue1() + 160);
			}
			setNAttackValue(getNAttackValue() + 160);
			hasArmorBroken = true;
			break;
		case GearType::Gear05:
			isGearCD = true;
			_sAttackCD1 -= 5;
			_sAttackCD2 -= 5;
			_sAttackCD3 -= 5;

			if (isPlayer())
			{
				getGameLayer()->getHudLayer()->skill1Button->setCD(_sAttackCD1 * 1000);
				getGameLayer()->getHudLayer()->skill2Button->setCD(_sAttackCD2 * 1000);
				getGameLayer()->getHudLayer()->skill3Button->setCD(_sAttackCD3 * 1000);

				getGameLayer()->getHudLayer()->skill1Button->_isColdChanged = true;
				getGameLayer()->getHudLayer()->skill2Button->_isColdChanged = true;
				getGameLayer()->getHudLayer()->skill3Button->_isColdChanged = true;
			}
			break;
		case GearType::Gear06:
			_isCanGear06 = true;
			break;
		case GearType::Gear07:
			gearRecoverValue = 3000;
			getGameLayer()->getHudLayer()->item1Button->setCD(3000);
			getGameLayer()->getHudLayer()->item1Button->_isColdChanged = true;
			break;
		case GearType::Gear08:
			setMaxHPValue(getMaxHP() + 6000);
			hasArmor = true;
			break;
		}

		// Perbarui ikon gear & tombol item (juga saat dibeli oleh AI Mode)
		if (isPlayer())
			getGameLayer()->getHudLayer()->updateGears();

		return true;
	}
	else
	{
		return false;
	}
}

void CharacterBase::useGear(GearType type)
{
	if (_isControlled || _state == State::SPAWN)
		return;

	if (type == GearType::Gear00)
	{
		if (_state == State::NATTACK ||
			_state == State::WALK ||
			_state == State::IDLE)
		{
			if (getWalkSpeed() == 224)
			{
				_isCanGear00 = false;
				scheduleOnce(schedule_selector(CharacterBase::enableGear00), 15.0f);
				applyGearSpeed();
				if (isPlayer() && _isAI)
					getGameLayer()->getHudLayer()->getItem3Button()->beganAnimation();
				SummonSystem::shareGear(this, type);
			}
		}
	}
	else if (type == GearType::Gear03)
	{
		_isCanGear03 = false;
		if (isPlayer() && _isAI)
			getGameLayer()->getHudLayer()->getItem4Button()->beganAnimation();
		setMon("Traps");
		scheduleOnce(schedule_selector(CharacterBase::enableGear03), 15.0f);
	}
	else if (type == GearType::Gear06)
	{
		_isCanGear06 = false;
		if (isPlayer() && _isAI)
			getGameLayer()->getHudLayer()->getItem2Button()->beganAnimation();
		scheduleOnce(schedule_selector(CharacterBase::enableGear06), 15.0f);

		applyGearSubstitution();
	}
}

void CharacterBase::applyGearSpeed()
{
	_gearBoostBase = getWalkSpeed();
	setWalkSpeed(_gearBoostBase + 96);

	_speedItemEffect = Effect::create("speedUp", this);
	addChild(_speedItemEffect);

	if (isPlayer() || getGroup() == getGameLayer()->currentPlayer->getGroup())
		setOpacity(150);
	else
		setVisible(false);

	if (_hpBar)
		_hpBar->setVisible(false);
	if (_shadow)
		_shadow->setVisible(false);

	_isVisable = false;

	setSound("Audio/Effect/suzou_effect.ogg");
	schedule(schedule_selector(CharacterBase::disableGear1), 3.0f);
}

void CharacterBase::applyGearSubstitution()
{
	if (_isInvincible || _isArmored)
		return;
	if (_state != State::IDLE &&
		_state != State::WALK &&
		_state != State::FLOAT &&
		_state != State::AIRHURT &&
		_state != State::HURT &&
		_state != State::KNOCKDOWN)
		return;

	if (_isSticking)
		_isSticking = false;
	if (_state == State::FLOAT ||
		_state == State::AIRHURT)
	{
		setPositionY(_originY);
		_originY = 0;
		getGameLayer()->reorderChild(this, -getPositionY());
	}

	idle();

	setSkillEffect("tishen");
	scheduleOnce(schedule_selector(CharacterBase::disableGear2), 1.0f);
	setSound("Audio/Effect/poof2.ogg");

	if (isPlayer() || getGroup() == getGameLayer()->currentPlayer->getGroup())
		setOpacity(150);
	else
		setVisible(false);

	if (_hpBar)
		_hpBar->setVisible(false);
	if (_shadow)
		_shadow->setVisible(false);

	_isVisable = false;
}

// Gear aktif milik pemilik yang diteruskan ke summon ShareItem (tanpa cooldown/biaya sendiri).
void CharacterBase::applySharedGear(GearType type)
{
	if (_isControlled)
		return;

	if (type == GearType::Gear00)
	{
		if (_gearBoostBase == 0 && isFreeState())
			applyGearSpeed();
	}
}

void CharacterBase::disableGear1(float dt)
{
	if (!_isVisable && _state != State::HURT)
	{
		setOpacity(255);
		setVisible(true);
		_isVisable = true;

		if (_hpBar)
			_hpBar->setVisible(true);
		if (_shadow)
			_shadow->setVisible(true);
	}
	else
	{
		unschedule(schedule_selector(CharacterBase::disableGear1));
		const uint32_t base = _gearBoostBase ? _gearBoostBase : 224;
		if (getWalkSpeed() == base + 96)
		{
			setWalkSpeed(base);
		}
		_gearBoostBase = 0;
	}
}

void CharacterBase::disableGear2(float dt)
{
	setOpacity(255);
	setVisible(true);
	_isVisable = true;

	if (_hpBar)
		_hpBar->setVisible(true);
	if (_shadow)
		_shadow->setVisible(true);
}

void CharacterBase::disableGear3(float dt)
{
}

void CharacterBase::enableGear00(float dt)
{
	_isCanGear00 = true;
}

void CharacterBase::enableGear03(float dt)
{
	_isCanGear03 = true;
}

void CharacterBase::enableGear06(float dt)
{
	_isCanGear06 = true;
}

void CharacterBase::addCoin(uint32_t num)
{
	setCoin(getCoin() + num);
}

void CharacterBase::minusCoin(uint32_t num)
{
	if (getCoin() > num)
		setCoin(getCoin() - num);
	else
		setCoin(0);
}

void CharacterBase::setRestore(float dt)
{
	if (_hpBar)
	{
		increaseHpAndUpdateUI(800);

		_healItemEffect = Effect::create("hp_restore", this);
		_healItemEffect->setPosition(Vec2(_isFlipped ? getContentSize().width / 2 + 16 : getContentSize().width / 2 - 16,
										  _height));
		addChild(_healItemEffect);
	}
}

void CharacterBase::setRestore2(float dt)
{
	if (_hpBar)
	{
		bool isZone = false;
		if (isAkatsukiGroup() && getPositionX() <= getGameLayer()->currentMap->getTileSize().width * 2)
			isZone = true;
		else if (isKonohaGroup() && getPositionX() >= (getGameLayer()->currentMap->getMapSize().width - 2) * getGameLayer()->currentMap->getTileSize().width)
			isZone = true;

		if (isZone)
			setHPValue(getHP() > 1000 ? getHP() - 1000 : 100);

		if (_state == State::IDLE && getHpPercent() < 1)
		{
			increaseHpAndUpdateUI(300);
		}
	}
}

void CharacterBase::disableEffect()
{
	if (_healItemEffect)
	{
		_healItemEffect->removeFromParent();
		_healItemEffect = nullptr;
	}

	if (_speedItemEffect)
	{
		_speedItemEffect->removeFromParent();
		_speedItemEffect = nullptr;
	}
}

void CharacterBase::setSound(const string &file)
{
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
	{
		bool _isPlayable = false;
		if (isPlayer() ||
			abs((getPosition() - getGameLayer()->currentPlayer->getPosition()).x) < winSize.width / 2)
		{
			_isPlayable = true;
		}
		if (getGameLayer()->controlChar)
		{
			if (abs((getPosition() - getGameLayer()->controlChar->getPosition()).x) < winSize.width / 2)
			{
				_isPlayable = true;
			}
		}

		if (_isPlayable)
		{
			SimpleAudioEngine::sharedEngine()->preloadEffect(file.c_str());
			SimpleAudioEngine::sharedEngine()->playEffect(file.c_str());
		}
	}
}

void CharacterBase::setDSound(const string &file)
{
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
	{
		bool _isPlayable = false;
		if (isPlayer() ||
			abs((getPosition() - getGameLayer()->currentPlayer->getPosition()).x) < winSize.width / 2)
		{
			_isPlayable = true;
		}
		if (getGameLayer()->controlChar)
		{
			if (abs((getPosition() - getGameLayer()->controlChar->getPosition()).x) < winSize.width / 2)
			{
				_isPlayable = true;
			}
		}

		if (_isPlayable && _isHitOne)
		{
			SimpleAudioEngine::sharedEngine()->preloadEffect(file.c_str());
			SimpleAudioEngine::sharedEngine()->playEffect(file.c_str());
		}
	}
}

void CharacterBase::setAttackBox(const string &effectType)
{
	_effectType = effectType;
	_boxHit = false; // diisi true oleh setDamage kalau ada lawan yang kena

	if (_state == State::HURT)
	{
		if (formName() == HeroEnum::Sasuke ||
			formName() == HeroEnum::ImmortalSasuke ||
			formName() == HeroEnum::NarakaPath)
		{
			increaseHpAndUpdateUI(260);

			if (isPlayer())
			{
				getGameLayer()->setHPLose(getHpPercent());
			}

			_attackType = _spcAttackType1;
			_attackValue = getSpcAttackValue1();
			_attackRangeX = _spcAttackRangeX1;
			_attackRangeY = _spcAttackRangeY1;
		}
		// else if (formName() == HeroEnum::Nagato)
		// {
		// 	uint realValue;

		// 	CharacterBase *attacker = _slayer;
		// 	CharacterBase *currentAttacker = attacker->_master ? attacker->_master : attacker;
		// 	float gainValue = 0;

		// 	if (attacker->formName() == HeroEnum::Nagato)
		// 	{
		// 		if (currentAttacker->isAttackGainCKR)
		// 			gainValue = realValue * 80 / 100;
		// 		else
		// 			gainValue = realValue * 65 / 100;
		// 	}
		// 	else if (currentAttacker->isAttackGainCKR)
		// 	{
		// 		gainValue = realValue * 15 / 100;
		// 	}
		// }
	}

	CCNotificationCenter::sharedNotificationCenter()->postNotification("acceptAttack", this);

	if (isPlayer())
	{
		if ((_state == State::OATTACK || _state == State::O2ATTACK) && _isHitOne == true && !getGameLayer()->_isShacking)
		{
			getGameLayer()->_isShacking = true;
			Scene *f = Director::sharedDirector()->getRunningScene();
			auto call = CallFunc::create(std::bind(&CharacterBase::disableShack, this));
			f->runAction(newSequence(CCShake::create(0.05f, 12), call));
		}
		if (getGameLayer()->_isAttackButtonRelease && _state == State::NATTACK && !_isOnlySkillLocked && !_isAI)
		{
			idle();
			return;
		}
	}
}

void CharacterBase::getSticker(float dt)
{
	for (auto hero : getGameLayer()->_CharacterArray)
	{
		CharacterBase *tempSticker = nullptr;
		if (hero->_sticker)
		{
			tempSticker = hero->_sticker;
		}
		if (tempSticker && tempSticker->getName() == getName() && hero->_isSticking)
		{
			return;
		}
	}

	unschedule(schedule_selector(CharacterBase::getSticker));
	dealloc();
}

void CharacterBase::disableShack()
{
	getGameLayer()->_isShacking = false;
	if (isTower())
	{
		_isHitOne = false;
	}
}

void CharacterBase::setMove(int moveLength)
{
	if (getKnockLength())
	{
		if (getKnockLength() == 1)
			return;

		moveLength = getKnockLength();
	}

	if (getPositionX() > getGameLayer()->currentMap->getTileSize().width &&
		getPositionX() < (getGameLayer()->currentMap->getMapSize().width - 1) * getGameLayer()->currentMap->getTileSize().width)
	{
		ActionInterval *mv;
		if (_state == State::HURT)
		{
			if (!_knockDirection)
				mv = MoveBy::create(0.1f, Vec2(_hurtFromRight ? -moveLength : moveLength, 0));
			else
				mv = MoveBy::create(0.1f, Vec2(_knockDirection ? -moveLength : moveLength, 0));
			runAction(mv);
		}
		else
		{
			mv = MoveBy::create(0.1f, Vec2(_isFlipped ? -moveLength : moveLength, 0));
			runAction(mv);
		}
	}
}

void CharacterBase::setJump(bool jumpDirection)
{
	if (_state != State::FLOAT &&
		_state != State::AIRHURT &&
		_state != State::HURT &&
		_state != State::DEAD)
	{
		_state = State::JUMP;

		float posX = getPositionX();
		float posY = getPositionY();
		_originY = posY;

		if (jumpDirection) // Jump forward
		{
			_jumpUPAction = JumpTo::create(0.8f, Vec2(posX + (_isFlipped ? -64 : 64), posY), 64, 1);
		}
		else // Jump back
		{
			_jumpUPAction = JumpTo::create(0.8f, Vec2(posX + (_isFlipped ? 64 : -64), posY), 64, 1);
		}

		runAction(_jumpUPAction);
	}
}

void CharacterBase::setCharge(int moveLength)
{
	if ((getPositionX() < getGameLayer()->currentMap->getTileSize().width && _isFlipped) ||
		(getPositionX() > (getGameLayer()->currentMap->getMapSize().width - 1) * getGameLayer()->currentMap->getTileSize().width && !_isFlipped))
	{
		return;
	}
	else
	{
		_moveAction = MoveBy::create(0.1f, Vec2(_isFlipped ? -moveLength * kSpeedBase : moveLength * kSpeedBase, 0));
		runAction(_moveAction);
	}
}

// without getCollider
void CharacterBase::setChargeB(int moveLength)
{
	if ((getPositionX() < getGameLayer()->currentMap->getTileSize().width && _isFlipped) ||
		(getPositionX() > (getGameLayer()->currentMap->getMapSize().width - 1) * getGameLayer()->currentMap->getTileSize().width && !_isFlipped))
	{
		return;
	}
	else
	{
		float delay = (_state == State::OATTACK || _state == State::O2ATTACK)
						  ? 0.4f
						  : 0.1f;
		_moveAction = MoveBy::create(delay, Vec2(_isFlipped ? -moveLength * kSpeedBase : moveLength * kSpeedBase, 0));
		runAction(_moveAction);
	}
}

void CharacterBase::setCommand(const string &cmd)
{
	CommandSystem::invoke(cmd, this);
}

void CharacterBase::setBuff(int buffValue)
{
	float buffStayTime = _attackRangeY;

	// assist: catat semua jenis buff, termasuk yang tidak mengisi _skill*BuffValue
	if (_assistPhase == 1)
	{
		_assistBuffUsed = true;
		_assistBuffLimit = buffStayTime > 0 ? std::min(buffStayTime, 30.0f) : 6.0f;
	}

	// AiCompat.lua (#Buff): buff dengan id bebas. Jika pemilik punya definisi untuk id ini, kode bawaan dilewati.
	if (BuffSystem::apply(this, buffValue, buffStayTime))
		return;

	// #EffectsBuff: attackType alias berperilaku seperti tipe yang dipinjam
	const EffectDef *fx = AiCompat::effectDef(getName(), _attackType);
	const string type = fx ? string(fx->behavior) : string(_attackType);

	if (type == "hBuff")
	{
		_healBuffValue = buffValue;
		schedule(schedule_selector(CharacterBase::healBuff), 1);
		setBuffEffect(_attackType);
	}
	else if (type == "sBuff" ||
			 type == "rsBuff" ||
			 type == "hsBuff" ||
			 type == "dcBuff")
	{
		_skillUPBuffValue = buffValue;
		scheduleOnce(schedule_selector(CharacterBase::disableBuff), buffStayTime);
		setBuffEffect(_attackType);

		setSAttackValue1(getSAttackValue1() + _skillUPBuffValue);
		setSAttackValue2(getSAttackValue2() + _skillUPBuffValue);
		setSAttackValue3(getSAttackValue3() + _skillUPBuffValue);

		if (type == "hsBuff")
		{
			for (auto hero : getGameLayer()->_CharacterArray)
			{
				if (getGroup() != hero->getGroup() && hero->isPlayerOrCom() && hero->_state != State::HURT && hero->_state != State::DEAD)
				{
					float distanceX = (hero->getPosition() - getPosition()).x;
					if (distanceX < kAttackRange)
					{
						if (!hero->_isVisable)
						{
							if (hero->formName() == HeroEnum::Konan ||
								hero->formName() == HeroEnum::Deidara)
							{
								hero->unschedule(schedule_selector(CharacterBase::disableBuff));
							}

							hero->setOpacity(255);
							hero->setVisible(true);
							hero->_isVisable = true;

							if (hero->_hpBar)
								hero->_hpBar->setVisible(true);
							if (hero->_shadow)
								hero->_shadow->setVisible(true);
						}
					}
				}
			}
			if (!LuaAI::call(this, "onHsBuffStart"))
				onHsBuffStart();
		}
	}
	else if (type == "cBuff")
	{
		_skillChangeBuffValue = buffValue;

		if (onCBuffLua(buffStayTime))
		{
		}
		else if (formName() == HeroEnum::Shino ||
			formName() == HeroEnum::Sai ||
			formName() == HeroEnum::Deidara)
		{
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
		}
		else if (formName() == HeroEnum::Kiba)
		{
			if (_skillChangeBuffValue == 18)
			{
				scheduleOnce(schedule_selector(CharacterBase::resumeActionLua), buffStayTime);
			}
		}
		else if ((formName() == HeroEnum::ImmortalSasuke ||
				  formName() == HeroEnum::Sasuke) &&
				 _skillChangeBuffValue == 18)
		{
			unschedule(schedule_selector(CharacterBase::resumeActionLua));
			unschedule(schedule_selector(CharacterBase::disableBuff));

			_isTaunt = false;
			setHurtAction(createAnimation(hurtArray, 10, false, true));
			disableBuff(0);

			scheduleOnce(schedule_selector(CharacterBase::resumeActionLua), buffStayTime);
		}
		else if (formName() == HeroEnum::Minato)
		{
			if (_skillChangeBuffValue == 18)
			{
				scheduleOnce(schedule_selector(CharacterBase::resumeActionLua), buffStayTime);
			}
		}
		else
		{
			if (isNotGuardian() &&
				formName() != HeroEnum::Kankuro &&
				formName() != HeroEnum::Chiyo &&
				formName() != HeroEnum::Hiruzen &&
				formName() != HeroEnum::Suigetsu &&
				formName() != HeroEnum::Jugo &&
				formName() != HeroEnum::Kisame &&
				!AiCompat::behaviorIs(getName(), KugutsuEnum::Parents) &&
				formName() != HeroEnum::Lee &&
				formName() != HeroEnum::RockLee &&
				formName() != HeroEnum::Nagato)
			{
				scheduleOnce(schedule_selector(CharacterBase::resumeActionLua), buffStayTime);
			}
		}

		if (!LuaAI::changeAction(this))
			changeAction();
	}
	else if (type == "tBuff")
	{
		_skillChangeBuffValue = buffValue;
		scheduleOnce(schedule_selector(CharacterBase::resumeActionLua), buffStayTime);
		scheduleOnce(schedule_selector(CharacterBase::disableBuff), buffStayTime);
		setBuffEffect(_attackType);

		if (!LuaAI::changeAction(this))
			changeAction();
	}
	else if (type == "gBuff")
	{
		_skillChangeBuffValue = buffValue;
		if (formName() == HeroEnum::Nagato)
		{
			if (_skillChangeBuffValue == 18 && hearts == 1)
			{
				scheduleOnce(schedule_selector(CharacterBase::resumeActionLua), buffStayTime);
			}
		}
		changeAction2();
	}
	else if (type == "stBuff")
	{
		if (isPlayer() || getGroup() == getGameLayer()->currentPlayer->getGroup())
			setOpacity(150);
		else
			setVisible(false);

		if (_hpBar)
			_hpBar->setVisible(false);

		if (_shadow)
			_shadow->setVisible(false);

		_isVisable = false;
		scheduleOnce(schedule_selector(CharacterBase::disableBuff), buffStayTime);
	}
	else if (type == "GroupHeal" ||
			 type == "GroupBuff")
	{
		if (_healBuffValue)
			_healBuffValue += buffValue;
		else
			_healBuffValue = buffValue;

		_groupBuffType = _attackType;
		schedule(schedule_selector(CharacterBase::healBuff), 1);
	}
	else if (fx && (type == "jdBuff" || type == "bmBuff"))
	{
		// tipe yang hanya berupa tampilan: hilang saat durasi habis
		setBuffEffect(_attackType);
		scheduleOnce(schedule_selector(CharacterBase::disableBuff), buffStayTime);
	}
	else if (fx)
	{
		setSkillEffect(_attackType);
	}

	if (isPlayer())
		getGameLayer()->getHudLayer()->setBuffDisplay(_attackType.c_str(), buffStayTime);
}

void CharacterBase::setBuffEffect(const string &name)
{
	const EffectDef *def = AiCompat::effectDef(getName(), name);
	const string type = def ? def->behavior : name;

	if (_skillBuffEffect)
	{
		_skillBuffEffect->removeFromParent();
		_skillBuffEffect = nullptr;
	}

	if (_healBuffEffect)
	{
		_healBuffEffect->removeFromParent();
		_healBuffEffect = nullptr;
	}

	if (type == "hBuff")
	{
		_healBuffEffect = Effect::create(type, this, def);
		addChild(_healBuffEffect);
	}
	else if (type == "hsBuff")
	{
		_skillBuffEffect = Effect::create(type, this, def);
		_skillBuffEffect->setPositionY(14);
		addChild(_skillBuffEffect);
	}
	else if (type == "tBuff" ||
			 type == "dcBuff" ||
			 type == "jdBuff" ||
			 type == "bmBuff")
	{
		_skillBuffEffect = Effect::create(type, this, def);
		addChild(_skillBuffEffect);
	}
	else if (type == "dhBuff")
	{
		_dehealBuffEffect = Effect::create(type, this, def);
		addChild(_dehealBuffEffect);
	}
	else if (type == "sBuff")
	{
		_skillBuffEffect = Effect::create(type, this, def);
		addChild(_skillBuffEffect);
	}
}

void CharacterBase::removeBuffEffect(const string &type)
{
	if (type == "hBuff" && _healBuffEffect)
	{
		_healBuffEffect->removeFromParent();
		_healBuffEffect = nullptr;
	}
	else if (type == "sBuff" && _skillBuffEffect)
	{
		_skillBuffEffect->removeFromParent();
		_skillBuffEffect = nullptr;
	}
	else if (type == "dhBuff" && _dehealBuffEffect)
	{
		_dehealBuffEffect->removeFromParent();
		_dehealBuffEffect = nullptr;
	}

	else if (type == "all")
	{
		if (_healBuffEffect)
		{
			_healBuffEffect->removeFromParent();
			_healBuffEffect = nullptr;
			_healBuffValue = 0;
			_buffStartTime = 0;
		}
		if (_powerBuffEffect)
		{
			_powerBuffEffect->removeFromParent();
			_powerBuffEffect = nullptr;
		}
		if (_skillBuffEffect)
		{
			_skillBuffEffect->removeFromParent();
			_skillBuffEffect = nullptr;
		}
		if (_dehealBuffEffect)
		{
			_dehealBuffEffect->removeFromParent();
			_dehealBuffValue = 0;
			_dehealBuffEffect = nullptr;
			_debuffStartTime = 0;
		}
	}
}

void CharacterBase::disableBuff(float dt)
{
	if (_skillUPBuffValue)
	{
		setSAttackValue1(getSAttackValue1() - _skillUPBuffValue);
		setSAttackValue2(getSAttackValue2() - _skillUPBuffValue);
		setSAttackValue3(getSAttackValue3() - _skillUPBuffValue);
		_skillUPBuffValue = 0;

		if (!LuaAI::call(this, "onSkillBuffEnd"))
			onSkillBuffEnd();
		removeBuffEffect("sBuff");
	}
	else if (_skillBuffEffect)
	{
		removeBuffEffect("sBuff");
	}
	else if (!_isVisable && _state != State::HURT)
	{
		setOpacity(255);
		setVisible(true);
		_isVisable = true;

		if (_hpBar)
			_hpBar->setVisible(true);
		if (_shadow)
			_shadow->setVisible(true);
	}
	else if (_skillChangeBuffValue && formName() == HeroEnum::Tobi)
	{
		setOpacity(255);
	}
}

void CharacterBase::disableDebuff(float dt)
{
	if ((formName() == HeroEnum::ImmortalSasuke || formName() == HeroEnum::Itachi) && _isArmored)
	{
		return;
	}

	if (getWalkSpeed() == 112)
		setWalkSpeed(224);
}

void CharacterBase::healBuff(float dt)
{
	cc_timeval timeVal;
	CCTime::gettimeofdayCocos2d(&timeVal, 0);
	float curTime = timeVal.tv_sec * 1000 + timeVal.tv_usec / 1000;

	if (!_buffStartTime)
	{
		_buffStartTime = curTime;
	}
	int limitTime = 10000;

	if (formName() == HeroEnum::Tsunade)
	{
		limitTime = 15000;
	}

	if (_buffStartTime && curTime - _buffStartTime >= limitTime)
	{
		unschedule(schedule_selector(CharacterBase::healBuff));
		removeBuffEffect("hBuff");
		_healBuffValue = 0;
		_buffStartTime = 0;
		return;
	}

	// #EffectsBuff: pemakai lain bisa meminjam cara heal Karin (Kagura) / Chiyo (Hupo)
	const EffectDef *fx = AiCompat::effectDef(getName(), _groupBuffType);
	const bool borrowed = fx && (fx->behavior == "Kagura" || fx->behavior == "Hupo");
	const bool likeKarin = borrowed ? fx->behavior == "Kagura" : formName() == HeroEnum::Karin;
	const bool likeChiyo = borrowed ? fx->behavior == "Hupo" : formName() == HeroEnum::Chiyo;

	if (likeKarin)
	{
		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (getGroup() == hero->getGroup() && hero->isPlayerOrCom() && hero->_state != State::DEAD)
			{
				float distanceX = (hero->getPosition() - getPosition()).x;
				float atkRangeX = 128 + getContentSize().width / 2;
				if (abs(distanceX) <= atkRangeX &&
					abs(hero->getPositionY() - getPositionY()) <= 128)
				{
					hero->increaseHpAndUpdateUI(_healBuffValue);

					if (hero->isPlayer())
						getGameLayer()->setHPLose(hero->getHpPercent());

					if (hero->_isVisable)
					{
						Effect *tmpEffect = Effect::create("Kagura", hero, fx);
						if (hero->isPlayer())
						{
							tmpEffect->setOpacity(150);
						}
						tmpEffect->setPosition(Vec2(hero->getContentSize().width / 2, hero->getContentSize().height / 2));
						hero->addChild(tmpEffect);
					}
				}
			}
		}
	}
	else if (likeChiyo)
	{
		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (getGroup() == hero->getGroup() &&
				hero->isPlayerOrCom() &&
				hero != this)
			{
				Vec2 sp = hero->getPosition() - getPosition();
				if (abs(sp.x) <= kAttackRange)
				{
					hero->increaseAllCkrs(_healBuffValue);

					if (hero->_isVisable)
					{
						Effect *tmpEffect = Effect::create("Hupo", hero, fx);
						if (hero->isPlayer())
						{
							tmpEffect->setOpacity(150);
						}
						tmpEffect->setPosition(Vec2(hero->getContentSize().width / 2, hero->getContentSize().height / 2 + 6));
						hero->addChild(tmpEffect);
					}
				}
			}
		}
	}
	else if (AiCompat::behaviorIs(getName(), SummonEnum::Slug))
	{
		auto list = isAkatsukiGroup()
						? getGameLayer()->_AkatsukiFlogArray
						: getGameLayer()->_KonohaFlogArray;
		for (auto flog : list)
		{
			if (getGroup() == flog->getGroup() && flog->_state != State::DEAD)
			{
				float distanceX = (flog->getPosition() - getPosition()).x;
				float atkRangeX = 128 + getContentSize().width / 2;
				if (abs(distanceX) <= atkRangeX &&
					abs(flog->getPositionY() - getPositionY()) <= 128)
				{
					flog->increaseHpAndUpdateUI(_healBuffValue);
				}
			}
		}
	}
	else if (healsSelfOnBuffLua() ||
			 formName() == HeroEnum::Tsunade)
	{
		increaseHpAndUpdateUI(_healBuffValue);
	}
}

void CharacterBase::dehealBuff(float dt)
{
	cc_timeval timeVal;
	CCTime::gettimeofdayCocos2d(&timeVal, 0);
	float curTime = timeVal.tv_sec * 1000 + timeVal.tv_usec / 1000;

	if (!_debuffStartTime)
		_debuffStartTime = curTime;

	if (_debuffStartTime && abs(_debuffStartTime - curTime) > 10000)
	{
		unschedule(schedule_selector(CharacterBase::dehealBuff));
		setWalkSpeed(_originSpeed);
		removeBuffEffect("dhBuff");
		_dehealBuffValue = 0;
		_debuffStartTime = 0;
		return;
	}

	for (auto hero : getGameLayer()->_CharacterArray)
	{
		if (hero->formName() == HeroEnum::Asuma)
			_slayer = hero;
	}

	if (getHP() <= _dehealBuffValue)
		setDamage(_slayer, "c_hit", _dehealBuffValue, false);
	else
		setDamage(_slayer, "c_hit", _dehealBuffValue, false);

	if (isPlayer())
		getGameLayer()->setHPLose(getHpPercent());
}

// FIXME: Only for Shikamaru's KageHand
void CharacterBase::lostBlood(float dt)
{
	if (lbAttackerId == -1)
		return;

	for (auto hero : getGameLayer()->_CharacterArray)
	{
		if (hero->getCharId() == lbAttackerId) // master dikenali lewat id (mon alias seperti Kage2 dimiliki karakter bernama lain)
		{
			_slayer = hero;
			lbAttackerId = -1;
		}
	}

	CCAssert(lbAttackerId == -1, "Not found master of KageHand");
	if (lbAttackerId != -1)
		return;

	setDamage(_slayer, "c_hit", lostBloodValue, false);

	if (isPlayer())
		getGameLayer()->setHPLose(getHpPercent());
}

void CharacterBase::removeLostBlood(float dt)
{
	lostBloodValue = 0;
	lbAttackerId = -1;
	unschedule(schedule_selector(CharacterBase::lostBlood));
}

void CharacterBase::changeAction()
{
}

void CharacterBase::changeAction2()
{
	if (formName() == HeroEnum::Minato)
	{
		_attackValue = getSpcAttackValue2();
		setAttackType(getSpcAttack2Type());
		_attackRangeX = _spcAttackRangeX2;
		_attackRangeY = _spcAttackRangeY2;

		setSkill2Action(createAnimation(skillSPC2Array, 10, false, true));
	}
	else if (formName() == HeroEnum::Nagato)
	{
		if (_skillChangeBuffValue == 18)
		{
			setHurtAction(createAnimation(skillSPC4Array, 10, false, true));
		}
	}
}

// Release catched characters
void CharacterBase::reCatched(float dt)
{
	setVisible(true);
	_isVisable = true;

	if (_shadow)
		_shadow->setVisible(true);
}

void CharacterBase::resumeAction(float dt)
{
	_skillChangeBuffValue = 0;
}

void CharacterBase::setActionResume()
{
}

void CharacterBase::setActionResume2()
{
	if (formName() == HeroEnum::Minato)
	{
		setSkill2Action(createAnimation(skill2Array, 10, false, true));
	}
	else if (formName() == HeroEnum::Nagato)
	{
		if (_skillChangeBuffValue == 18)
		{
			hearts -= 1;
			setHurtAction(createAnimation(hurtArray, 10, false, true));
		}
		_skillChangeBuffValue = 0;
	}
}

void CharacterBase::getCollider()
{
	schedule(schedule_selector(CharacterBase::stopMove), 0.0f);
}

void CharacterBase::stopMove(float dt)
{
	if (getPositionX() <= getGameLayer()->currentMap->getTileSize().width ||
		getPositionX() >= (getGameLayer()->currentMap->getMapSize().width - 1) * getGameLayer()->currentMap->getTileSize().width)
	{
		unschedule(schedule_selector(CharacterBase::stopMove));
		getActionManager()->removeAction(_moveAction);
		return;
	}

	for (auto hero : getGameLayer()->_CharacterArray)
	{
		if (getGroup() != hero->getGroup() && hero->_isVisable && hero->_state != State::DEAD && hero->_state != State::JUMP && !hero->_isInvincible)
		{
			float distanceX = (hero->getPosition() - getPosition()).x;
			float atkRangeX = _attackRangeX + getContentSize().width / 2;
			if (abs(distanceX) <= atkRangeX &&
				abs(hero->getPositionY() - getPositionY()) <= _attackRangeY)
			{
				unschedule(schedule_selector(CharacterBase::stopMove));
				getActionManager()->removeAction(_moveAction);
				return;
			}
		}
	}
}

// format: "kekuatan,durasi", durasi dalam 1/10 detik: "8,1.2" = 0,12 detik
void CharacterBase::setShake(const string &arg, bool shakeX, bool shakeY)
{
	float strength = 0, duration = 0;
	if (sscanf(arg.c_str(), "%f,%f", &strength, &duration) != 2 || strength <= 0 || duration <= 0)
	{
		CCLOG("[setShake] %s: format salah '%s'", getName().c_str(), arg.c_str());
		return;
	}
	const float amplitude = strength * 4.5f; // kekuatan 8 = geser sampai 36 satuan
	getGameLayer()->setShake(shakeX ? amplitude : 0, shakeY ? amplitude : 0, duration / 10.0f);
}

void CharacterBase::setDShake(const string &arg, bool shakeX, bool shakeY)
{
	if (_boxHit)
		setShake(arg, shakeX, shakeY);
}

void CharacterBase::stopJump(int stopTime)
{
	if (_state == State::JUMP)
	{
		getActionManager()->pauseTarget(this);
		scheduleOnce(schedule_selector(CharacterBase::resumePauseStuff), stopTime / 100.0f);
	}
}

void CharacterBase::setBullet(const string &requestedBullet)
{
	// AiCompat.lua (#Bullets): "RinSRK = TentenSRK" -> RinSRK memakai perilaku TentenSRK.
	// aiName menentukan perilaku di bawah, resName adalah data xml yang dimuat.
	string aiName = AiCompat::resolveBulletFor(requestedBullet, getName(), _master ? _master->getName() : string());
	string resName = aiName;
	const bool hasXml = AiCompat::projectileXmlExists(requestedBullet, rootName());
	if (hasXml)
	{
		resName = requestedBullet;
	}

	// AI dari tag Idle: <p type="attackType">PaperSRK</p>. Entri #Bullets tetap diutamakan.
	// Harus diisi sebelum setID, karena setID sudah memakai behaviorIs().
	AiCompat::xmlAiMap().erase(resName);
	if (aiName == requestedBullet && hasXml)
	{
		CCArray *actions = CCArray::create();
		if (KTools::readXMLToArray(AiCompat::unitPath("Projectile", requestedBullet, rootName()), actions, true) && actions->count() > 0)
		{
			CCArray *idle = (CCArray *)(actions->objectAtIndex(0));
			CCArray *data = idle->count() > 0 ? (CCArray *)(idle->objectAtIndex(0)) : nullptr;
			if (data && data->count() > 0)
			{
				string tag = ((CCDictionary *)(data->objectAtIndex(0)))->valueForKey("attackType")->m_sString;
				if (tag == "PaperSRK")
					tag = "PaperSrk"; // ejaan yang dipakai kode di bawah
				// jenis serangan (aAttack, o_hit, ...) bukan nama AI
				if (!tag.empty() && tag != requestedBullet && tag != "none" &&
					tag.find("Attack") == string::npos && tag.find("_hit") == string::npos)
				{
					aiName = tag;
					AiCompat::xmlAiMap()[resName] = tag;
				}
			}
		}
	}

	auto bullet = Bullet::create();
	bullet->setID(resName, Role::Bullet, _group, rootName());
	bullet->_inheritTrueDmg = _lastTrueDmg + _inheritTrueDmg;
	if (bullet->_loadFailed)
		return;
	if (aiName != requestedBullet)
		bullet->_aliasName = requestedBullet;
	bullet->idle();
	bullet->_master = _master ? _master : this;

	if (_isFlipped)
	{
		bullet->setFlipX(true);
		bullet->_isFlipped = true;
	}

	getGameLayer()->addChild(bullet, -getPositionY());

	// #Bullets SpawnSetX / SpawnSetY: ditambahkan ke posisi bawaan, sebelum peluru mulai bergerak
	const auto spawnSet = AiCompat::bulletSpawnSet(requestedBullet);
	_bulletShift = Vec2(_isFlipped ? -spawnSet.first : spawnSet.first, spawnSet.second);

	if (aiName == "PaperSrk")
	{
		bullet->setScale(0.8f * bullet->_displayScale);
		bullet->setPosition(Vec2(getPositionX() + (_isFlipped ? -32 : 32),
								 getPositionY() + 52));
		bullet->setPosition(bullet->getPosition() + _bulletShift);
		bullet->attack(NAttack);
		bullet->setMove(192, 2.0f, false);
	}
	else if (aiName == "PaperSpear")
	{
		bullet->setScale(0.8f * bullet->_displayScale);
		bullet->setPosition(Vec2(getPositionX() + (_isFlipped ? -68 : 68),
								 getPositionY() + 42));
		bullet->setPosition(bullet->getPosition() + _bulletShift);
		bullet->attack(NAttack);
		bullet->setMove(192, 2.0f, false);
	}
	else if (aiName == "HugeSRK")
	{
		bullet->setScale(0.8f * bullet->_displayScale);
		bullet->setPosition(Vec2(getPositionX() + (_isFlipped ? -76 : 76),
								 getPositionY() + getHeight() / 2));
		bullet->setPosition(bullet->getPosition() + _bulletShift);
		if (_skillUPBuffValue)
			bullet->setNAttackValue(bullet->getNAttackValue() + _skillUPBuffValue);

		bullet->scheduleOnce(schedule_selector(Bullet::setAttack), 0.5f);
		scheduleOnce(schedule_selector(CharacterBase::setBulletGroup), 0.2f);
		bullet->setEaseIn(224, 5.0f);
	}
	else if (aiName == "FlyKnife" ||
			 aiName == "TentenSRK")
	{
		bullet->setScale(0.8f * bullet->_displayScale);
		bullet->setPosition(Vec2(getPositionX() + (_isFlipped ? -32 : 32),
								 getPositionY() + getHeight() / 2));
		bullet->setPosition(bullet->getPosition() + _bulletShift);

		bullet->setEaseIn(224, 2.0f);
		bullet->attack(NAttack);
	}
	else if (aiName == ProjectileEnum::HiraishinKunai ||
			 aiName == ProjectileEnum::Shintenshin)
	{
		if (aiName == ProjectileEnum::HiraishinKunai)
		{
			bullet->setScale(0.8f * bullet->_displayScale);
			bullet->setPosition(Vec2(getPositionX() + (_isFlipped ? -42 : 42),
									 getPositionY() + getHeight() / 2));
			bullet->setPosition(bullet->getPosition() + _bulletShift);
		}
		else
		{
			bullet->setAnchorPoint(Vec2(0.5f, 0));
			bullet->setPosition(Vec2(getPositionX() + (_isFlipped ? -42 : 42),
									 getPositionY()));
			bullet->setPosition(bullet->getPosition() + _bulletShift);
		}

		bullet->_originY = getPositionY();
		bullet->setEaseIn(196, 2.0f);
		bullet->attack(NAttack);
		_monsterArray.push_back(bullet);
	}
	else
	{
		bullet->setPosition(Vec2(getPositionX() + (_isFlipped ? -32 : 32),
								 getPositionY() + getContentSize().height / 2));
		bullet->setPosition(bullet->getPosition() + _bulletShift);

		bullet->attack(NAttack);
		bullet->setMove(192, 2.0f, false);
	}
}

void CharacterBase::setBulletGroup(float dt)
{
	for (int i = 0; i < 2; i++)
	{
		auto bullet = Bullet::create();
		float rangeX = 0;

		bullet->setID("HugeSRK", Role::Bullet, _group, rootName());
		bullet->_inheritTrueDmg = _lastTrueDmg + _inheritTrueDmg;
		if (bullet->_loadFailed)
			continue;
		rangeX = 76;

		bullet->_master = this;
		bullet->setScale(0.8f * bullet->_displayScale);

		if (_isFlipped)
		{
			bullet->setFlipX(true);
			bullet->_isFlipped = true;
		}
		if (i == 0)
		{
			Vec2 location = Vec2(getPositionX() + (_isFlipped ? -rangeX : rangeX), getPositionY() + (getHeight() / 2 + 23));
			bullet->setPosition(location);
			bullet->setPosition(bullet->getPosition() + _bulletShift);
		}
		else
		{
			Vec2 location = Vec2(getPositionX() + (_isFlipped ? -rangeX : rangeX), getPositionY() + (getHeight() / 2 - 23));
			bullet->setPosition(location);
			bullet->setPosition(bullet->getPosition() + _bulletShift);
		}
		getGameLayer()->addChild(bullet, kSkillEffectOrder);
		bullet->idle();
		if (_skillUPBuffValue)
		{
			bullet->setNAttackValue(bullet->getNAttackValue() + _skillUPBuffValue);
		}

		bullet->scheduleOnce(schedule_selector(Bullet::setAttack), 0.5f);
		bullet->setEaseIn(352, 5.0f);
	}
}

Hero *CharacterBase::createClone(int cloneTime)
{
	return nullptr;
}

// Jembatan untuk Hero.hpp / Provider.hpp (header itu tidak boleh meng-include SummonSystem.hpp).
void SummonSystemOnGone(CharacterBase *clone)
{
	SummonSystem::onGone(clone);
}

void SummonSystemApplyBaseline(CharacterBase *owner)
{
	SummonSystem::applyBaseline(owner);
}

void BuffSystemOnDead(CharacterBase *c)
{
	BuffSystem::end(c, false);
}

void CharacterBase::luaBuffTimeout(float dt)
{
	BuffSystem::onTimeout(this);
}

void CharacterBase::luaBuffWait(float dt)
{
	BuffSystem::onTimeout(this);
}

void CharacterBase::playSpawn()
{
	if (!spawnArray || spawnArray->count() == 0 || _state == State::DEAD)
	{
		idle();
		return;
	}
	auto animation = createAnimation(spawnArray, 10, false, false);
	if (!animation)
	{
		idle();
		return;
	}
	stopAllActions();
	_state = State::SPAWN;
	runAction(Sequence::create(animation, CallFunc::create(std::bind(&CharacterBase::finishSpawn, this)), nullptr));
}

void CharacterBase::finishSpawn()
{
	if (_state != State::SPAWN)
		return;
	_state = State::WALK; // supaya idle() dijalankan penuh
	idle();
}

void CharacterBase::fireActionResume()
{
	if (BuffSystem::onActionResume(this))
		return;
	doActionResume();
}

bool CharacterBase::luaAiLockBegin(bool (&saved)[6])
{
	bool any = false;
	for (int s = 0; s < 6; ++s)
		saved[s] = false;
	for (int s = 1; s <= 5; ++s)
	{
		if (!_luaSkillLock[s])
			continue;
		bool *flag = nullptr;
		switch (s)
		{
		case 1:
			flag = &_isCanSkill1;
			break;
		case 2:
			flag = &_isCanSkill2;
			break;
		case 3:
			flag = &_isCanSkill3;
			break;
		case 4:
			flag = &_isCanOugis1;
			break;
		case 5:
			flag = &_isCanOugis2;
			break;
		}
		if (flag)
		{
			saved[s] = *flag;
			*flag = false;
			any = true;
		}
	}
	return any;
}

void CharacterBase::luaAiLockEnd(const bool (&saved)[6])
{
	for (int s = 1; s <= 5; ++s)
	{
		if (!saved[s])
			continue;
		switch (s)
		{
		case 1:
			_isCanSkill1 = true;
			break;
		case 2:
			_isCanSkill2 = true;
			break;
		case 3:
			_isCanSkill3 = true;
			break;
		case 4:
			_isCanOugis1 = true;
			break;
		case 5:
			_isCanOugis2 = true;
			break;
		}
	}
}

void CharacterBase::doActionResume()
{
	if (!LuaAI::setActionResume(this))
		setActionResume();
}

void CharacterBase::resumeActionLua(float dt)
{
	if (!LuaAI::resumeAction(this, dt))
		resumeAction(dt);
}

bool CharacterBase::onCBuffLua(float buffStayTime)
{
	bool result = false;
	if (LuaAI::query(this, "onCBuff", true, buffStayTime, result))
		return result;
	return onCBuff(buffStayTime);
}

bool CharacterBase::healsSelfOnBuffLua()
{
	bool result = false;
	if (LuaAI::query(this, "healsSelfOnBuff", false, 0, result))
		return result;
	return healsSelfOnBuff();
}

bool CharacterBase::isTowerPriorityTargetLua()
{
	bool result = false;
	if (LuaAI::query(this, "isTowerPriorityTarget", false, 0, result))
		return result;
	return isTowerPriorityTarget();
}

void CharacterBase::luaSummonTick()
{
	SummonSystem::tick(this);
}

string CharacterBase::formName()
{
	return AiCompat::formName(getName());
}

void CharacterBase::setClone(int cloneTime)
{
	// AiCompat.lua (#Clone): jika pemilik punya definisi untuk nilai setClone ini, pakai Ai Summon baru.
	// Selain itu tetap memakai createClone() bawaan tiap karakter.
	const SummonDef *luaDef = AiCompat::summonDef(getName(), cloneTime);
	Hero *clone = nullptr;
	if (luaDef)
		clone = SummonSystem::create(this, *luaDef);
	else if (!LuaAI::createClone(this, cloneTime, clone))
		clone = createClone(cloneTime);
	const int cloneOffset = luaDef && luaDef->spawnSet >= 0 ? luaDef->spawnSet : _cloneOffset;
	_cloneOffset = 32;
	if (clone == nullptr)
	{
		CCLOG("Current character %s can not create clone", getName().c_str());
		return;
	}

	if (_master)
	{
		clone->setMaster(this);
		clone->setSecMaster(_master);
	}
	else
	{
		clone->setMaster(this);
	}

	clone->setPosition(Vec2(getPositionX() + (_isFlipped ? -cloneOffset : cloneOffset), getPositionY() - 1));

	if ((formName() == HeroEnum::SageNaruto || formName() == HeroEnum::Naruto) ||
		(formName() == HeroEnum::RikudoNaruto && cloneTime == 10))
	{
		clone->setHPValue(getHP(), false);
	}
	else
	{
		clone->setHPValue(getMaxHP(), false);
	}

	clone->setMaxHPValue(getMaxHP(), false);
	clone->_exp = _exp;
	clone->setNAttackValue(getNAttackValue());
	clone->_defense = _defense;
	clone->_level = _level;
	clone->setHPbar();
	clone->_hpBar->getHPBAR()->setScaleX(clone->getHpPercent());

	if (formName() == HeroEnum::RikudoNaruto && cloneTime == 9)
	{
		if (clone->_hpBar)
		{
			clone->_hpBar->setPositionY(120);
		}
		clone->setNAttackValue(1060);
	}
	else if (formName() == HeroEnum::Kakashi)
	{
		clone->setNAttackValue(1060);
	}

	if (hasArmorBroken)
	{
		clone->hasArmorBroken = true;
	}

	if (hasArmor)
	{
		clone->hasArmor = true;
	}

	clone->setFlipX(_isFlipped);
	clone->_isFlipped = _isFlipped;
	clone->setSkillEffect("smk");
	clone->idle();
	getGameLayer()->_CharacterArray.push_back(clone);
	getGameLayer()->addChild(clone, -clone->getPositionY());
	clone->doAI();

	if (luaDef)
	{
		// closing = timer / dead, daftar summon pemilik, dan kunci skill diatur di sini.
		SummonSystem::attach(this, clone, *luaDef, cloneTime);
	}
	else if (cloneTime > 0 && formName() != HeroEnum::Kankuro)
	{
		clone->scheduleOnce(schedule_selector(Hero::removeClone), cloneTime);
	}
}

void CharacterBase::removeClone(float dt)
{
	dead();
}

void CharacterBase::removeAllClones()
{
	auto &unitArray = getGameLayer()->_CharacterArray;
	// erase_if aman; menghapus elemen di dalam range-for merusak iterator
	std::erase_if(unitArray, [this](CharacterBase *c)
				  { return c->getMaster() == this; });
}

void CharacterBase::setMon(const string &requestedMon)
{
	// AiCompat.lua: alias nama mon -> AI (mis. Chibaku = JibakuEX)
	// aiName menentukan perilaku/AI di bawah, resName menentukan data xml yang dimuat.
	const string folder = rootName();
	const string creatorMaster = _master ? _master->getName() : string();
	string aiName = AiCompat::resolveMonFor(requestedMon, getName(), creatorMaster);
	string resName = aiName;
	if (AiCompat::monXmlExists(requestedMon, folder))
	{
		resName = requestedMon;
	}

	// AI dari tag Idle: <p type="attackType">FakeItachi</p>. Entri #Monster tetap diutamakan.
	AiCompat::xmlAiMap().erase(resName);
	const bool hasEntry = AiCompat::hasMonAlias(requestedMon) && AiCompat::aliasAppliesTo(requestedMon, getName(), creatorMaster);
	if (!hasEntry && resName == requestedMon && AiCompat::monXmlExists(requestedMon, folder))
	{
		CCArray *actions = CCArray::create();
		if (KTools::readXMLToArray(AiCompat::unitPath("Mon", requestedMon, folder), actions, true) && actions->count() > 0)
		{
			CCArray *idle = (CCArray *)(actions->objectAtIndex(0));
			CCArray *data = idle->count() > 0 ? (CCArray *)(idle->objectAtIndex(0)) : nullptr;
			if (data && data->count() > 0)
			{
				const string tag = ((CCDictionary *)(data->objectAtIndex(0)))->valueForKey("attackType")->m_sString;
				// jenis serangan (aAttack, o_hit, ...) bukan nama AI
				if (!tag.empty() && tag != requestedMon && tag != "none" &&
					tag.find("Attack") == string::npos && tag.find("_hit") == string::npos)
				{
					aiName = tag;
					AiCompat::xmlAiMap()[resName] = tag;
				}
			}
		}
	}

	float monsterStayTime = _attackRangeY;

	auto monster = Monster::create();
	monster->setID(resName, Role::Mon, _group, folder);
	monster->_inheritTrueDmg = _lastTrueDmg + _inheritTrueDmg;
	if (monster->_loadFailed)
		return;
	if (aiName != requestedMon)
		monster->_aliasName = requestedMon;

	if (_master)
	{
		if (getSecMaster())
		{
			monster->setMaster(this);
			monster->setSecMaster(getSecMaster());
		}
		else
		{
			monster->setMaster(_master);
			monster->setSecMaster(this);
		}
	}
	else
	{
		monster->setMaster(this);
	}

	monster->idle();
	monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -32 : 32), _originY ? _originY : getPositionY()));
	monster->setFlipX(_isFlipped);
	monster->_isFlipped = _isFlipped;

	if (aiName == "FakeDeidara" ||
		aiName == "FakeKisame" ||
		aiName == "DeidaraBom" ||
		aiName == "ChuiDi" ||
		aiName == "SakuraBom" ||
		aiName == "Shoryu" ||
		aiName == "Stream" ||
		aiName == "FakeMinato")
	{
		monster->setPosition(Vec2(getPositionX(), _originY ? _originY : getPositionY()));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "LeeBom")
	{
		// monster->setAnchorPoint(Vec2(0.5,0.5f));
		monster->setPosition(Vec2(getPositionX(), getPositionY()));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "FakeItachi")
	{
		monster->setPosition(Vec2(getPositionX(), _originY ? _originY : getPositionY() - 4));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "Tenmu")
	{
		monster->setPosition(Vec2(getPositionX(), _originY));
		monster->setAnchorPoint(Vec2(0.5, -0.1f));
		monster->attack(NAttack);
	}
	else if (aiName == "Kaiten")
	{
		monster->setPosition(Vec2(getPositionX(), getPositionY()));
		monster->setAnchorPoint(Vec2(0.5, 0.25f));
		monster->attack(NAttack);
	}
	else if (aiName == "Crash" ||
			 aiName == "Crash2")
	{
		monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -32 : 32), _originY ? _originY : getPositionY()));
		monster->setAnchorPoint(Vec2(0.5, 0.25f));
		monster->attack(NAttack);
	}
	else if (aiName == "SansyoRed")
	{
		monster->setPosition(Vec2(_isFlipped ? getPositionX() - 240 : getPositionX() + 240, getPositionY() - 32));
		monster->attack(NAttack);
	}
	else if (aiName == "SansyoGreen")
	{
		monster->setPosition(Vec2(_isFlipped ? getPositionX() - 144 : getPositionX() + 144, getPositionY() - 32 + 1));
		monster->attack(NAttack);
	}
	else if (aiName == "SansyoBlue")
	{
		monster->setPosition(Vec2(_isFlipped ? getPositionX() - 48 : getPositionX() + 48, getPositionY() - 32 + 2));
		monster->attack(NAttack);
	}
	else if (aiName == SummonEnum::SmallSlug)
	{
		if (_monsterArray.size() < 3)
		{
			monster->setSkillEffect("smk");
			_monsterArray.push_back(monster);
			monster->doAI();
		}
		else
		{
			monster = nullptr;
			return;
		}
	}
	else if (aiName == "Kuroari")
	{
		monster->setSkillEffect("smk");
		_monsterArray.push_back(monster);
		monster->doAI();
	}
	else if (aiName == "PaperRain" ||
			 aiName == "Steam")
	{
		monster->setPosition(Vec2(_isFlipped ? getPositionX() - 16 : getPositionX() + 16, _originY));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "FireRain")
	{
		monster->setPosition(Vec2(_isFlipped ? getPositionX() - 75 : getPositionX() + 75, _originY - 1));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "Tuji" ||
			 aiName == "Tuji2" ||
			 aiName == "Suiji")
	{
		monster->setPositionY(getPositionY() - 24);
		monster->setPositionX(getPositionX() + (_isFlipped ? -64 : 64));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "ThunderWave")
	{
		monster->setPosition(Vec2(getPositionX(), getPositionY() - 1));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "Jibaku" ||
			 aiName == "JibakuEX" ||
			 aiName == "Shenwei")
	{
		monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -96 : 96), getPositionY()));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "Bikyu")
	{
		monster->setFlipX(_isFlipped);
		monster->hasArmorBroken = true;
		monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -(16 + getContentSize().width) : (16 + getContentSize().width)), getPositionY() - 32));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "Qilin")
	{
		monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -4 : 4), getPositionY() - 6));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "Laser")
	{
		monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -100 : 100), getPositionY()));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "MagicDragon")
	{
		monster->hasArmorBroken = true;
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
		monster->setDirectMove(156, 2.0f, false);
	}
	else if (aiName == "Chameleon" ||
			 aiName == "Naraka" ||
			 aiName == "Roar" ||
			 aiName == "Smoke" ||
			 aiName == "BannShou" ||
			 aiName == "Bull" ||
			 aiName == "Raintiger")
	{
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "SuiRyuDan" ||
			 aiName == "DotonPillar" ||
			 aiName == "Yataikuzu" ||
			 aiName == "Yominuma" ||
			 aiName == "Dogs" ||
			 aiName == "SandHand" ||
			 aiName == "KageFeng" ||
			 aiName == "Sanbao" ||
			 aiName == "SandBall" ||
			 aiName == "Sabaku" ||
			 aiName == "SandWave" ||
			 aiName == "Tsukuyomi" ||
			 aiName == "Shark")
	{
		monster->setPosition(Vec2(getPositionX() + (_isFlipped == true ? -48 : 48), getPositionY() - 4));
		monster->attack(NAttack);
	}
	else if (aiName == "Suijin" ||
			 aiName == "BugPillar")
	{
		monster->setPosition(Vec2(getPositionX() + (_isFlipped == true ? -64 : 64), getPositionY() + 1));
		monster->attack(NAttack);
	}
	else if (aiName == "Mine")
	{
		monster->setSkillEffect("smk");
		_monsterArray.push_back(monster);
		monster->doAI();
		if (getGroup() != getGameLayer()->currentPlayer->getGroup())
		{
			monster->setVisible(false);
		}
	}
	else if (aiName == "Kage")
	{
		_isCatchOne = true;
		monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -getContentSize().width / 2 + 4 : getContentSize().width / 2 - 4), getPositionY()));
		if (_isFlipped)
		{
			monster->setAnchorPoint(Vec2(1, 0));
		}
		else
		{
			monster->setAnchorPoint(Vec2(0, 0));
		}

		stopAllActions();
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
		monster->doAI();
	}
	else if (aiName == "KageHand")
	{
		Vec2 dir = Vec2(_isFlipped ? getPositionX() - getContentSize().width : getPositionX() + getContentSize().width, getPositionY());
		monster->setPosition(dir);
		stopAllActions();

		if (_master)
			_master->_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "KageHands")
	{
		if (_master)
			_master->_monsterArray.push_back(monster);
		monster->setPosition(Vec2(getPositionX(), getPositionY()));
		monster->setAnchorPoint(Vec2(0.5f, 0.15f));
		monster->attack(NAttack);
	}
	else if (aiName == "QuanRen")
	{
		monster->setPosition(Vec2(_isFlipped ? getPositionX() - 64 : getPositionX() + 64, _originY));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else if (aiName == "ItachiSusano" ||
			 aiName == "SasukeSusano")
	{
		_monsterArray.push_back(monster);
	}
	else if (aiName == SkillEnum::HiraishinMark)
	{
		_monsterArray.push_back(monster);
		_isCanSkill1 = true;
	}
	else if (aiName == "CircleMark")
	{
		monster->setPosition(Vec2(getPositionX(), getPositionY()));
		monster->setAnchorPoint(Vec2(0.5f, 0.5f));
		_monsterArray.push_back(monster);
		monster->attack(NAttack);

		if (isPlayer())
		{
			getGameLayer()->getHudLayer()->skill1Button->setLock();
		}
	}
	else if (aiName == "InkDragon")
	{
		monster->setPosition(Vec2(_isFlipped ? getPositionX() - 128 : getPositionX() + 128, getPositionY()));
		monster->attack(NAttack);
		monster->setDirectMove(156, 2.0f, false);
	}
	else if (aiName == "BugTomado")
	{
		monster->attack(NAttack);
		monster->setDirectMove(128, 2.0f, false);
	}
	else if (aiName == "FutonSRK2" ||
			 aiName == "FutonSRK")
	{
		monster->setPosition(Vec2(getPositionX() + (_isFlipped == true ? -48 : 48), getPositionY()));

		monster->attack(NAttack);
		bool isFollow = false;
		Vec2 moveDirection;
		if (_mainTarget)
		{
			if (_mainTarget->getPositionX() > getPositionX() && !_isFlipped)
			{
				isFollow = true;
			}
			else if (_mainTarget->getPositionX() <= getPositionX() && _isFlipped)
			{
				isFollow = true;
			}
		}

		if (isFollow)
		{
			monster->_mainTarget = _mainTarget;
			monster->doAI();
		}
		else
		{
			if (_isFlipped)
				moveDirection = Vec2(-1, 0).getNormalized();
			else
				moveDirection = Vec2(1, 0).getNormalized();
			monster->setState(State::WALK);
			monster->walk(moveDirection);
		}
	}
	else if (aiName == "Kubi")
	{
		monster->attack(NAttack);
		monster->setDirectMove(128, 0.8f, true);
	}
	else if (aiName == "Shark2")
	{
		monster->attack(NAttack);
		monster->setEaseIn(224, 3.0f);
	}
	else if (aiName == "WaterBullet" ||
			 aiName == "BoneBullet" ||
			 aiName == "WaterBom")
	{
		monster->attack(NAttack);
		monster->setEaseIn(224, 1.0f);
	}
	else if (aiName == "Hasan")
	{
		monster->attack(NAttack);
		monster->setAnchorPoint(Vec2(0.5f, 0.28f));
		monster->setPosition(Vec2(getPositionX() + (_isFlipped == true ? -24 : 24), getPositionY()));
		monster->setEaseIn(224, 1.0f);
	}
	else if (aiName == "Wave")
	{
		monster->attack(NAttack);
		monster->setAnchorPoint(Vec2(0.5f, 0.1f));
		monster->setPosition(Vec2(getPositionX() + (_isFlipped == true ? -24 : 24), getPositionY()));
		monster->setEaseIn(224, 1.0f);
	}
	else if (aiName == "InkBird" ||
			 aiName == "FakeTobirama" ||
			 aiName == "TamaBomb" ||
			 aiName == "Shenwei2")
	{
		_monsterArray.push_back(monster);
		monster->attack(NAttack);
	}
	else
	{
		_monsterArray.push_back(monster);
		monster->doAI();
	}

	if (aiName == "ItachiSusano")
	{
		monster->setFlipX(_isFlipped);
		monster->setAnchorPoint(Vec2(0.5f, 0));
		monster->setPosition(Vec2(146 / 2 - 10, -40));
		addChild(monster, -1000);
	}
	else if (aiName == "SasukeSusano")
	{
		monster->setFlipX(_isFlipped);
		monster->setAnchorPoint(Vec2(0.5f, 0));
		monster->setPosition(Vec2(141 / 2, -6));
		addChild(monster, -1000);
	}
	else if (aiName == "CircleMark" ||
			 aiName == "Yominuma")
	{
		getGameLayer()->addChild(monster, -5000);
	}
	else
	{
		getGameLayer()->addChild(monster, -monster->getPositionY());
	}

	// #Monster SpawnHeight: geser tinggi; SpawnSetX: menambah jarak depan/belakang, ikut flipped
	const float spawnHeight = AiCompat::monSpawnHeight(requestedMon);
	if (spawnHeight != 0.0f)
		monster->setPositionY(monster->getPositionY() + spawnHeight);
	const float spawnSet = AiCompat::monSpawnSet(requestedMon);
	if (spawnSet != -FLT_MAX)
		monster->setPositionX(monster->getPositionX() + (_isFlipped ? -spawnSet : spawnSet));
}

void CharacterBase::setMonPer(float dt)
{
	auto monster = Monster::create();

	if (formName() == HeroEnum::Deidara)
	{
		monster->setID("Spider", Role::Mon, _group, rootName());
		monster->_inheritTrueDmg = _lastTrueDmg + _inheritTrueDmg;
	}
	else if (formName() == HeroEnum::Sai)
	{
		monster->setID("Mouse", Role::Mon, _group, rootName());
		monster->_inheritTrueDmg = _lastTrueDmg + _inheritTrueDmg;
		setSound("Audio/Sai/ink_mouse.ogg");
	}

	if (monster->_loadFailed)
		return;
	monster->setMaster(this);

	monster->idle();
	monster->setPosition(Vec2(getPositionX() + (_isFlipped ? -32 : 32), _originY ? _originY : getPositionY()));
	monster->setFlipX(_isFlipped);
	monster->_isFlipped = _isFlipped;

	_monsterArray.push_back(monster);
	monster->doAI();

	getGameLayer()->addChild(monster, -monster->getPositionY());
}

// #Traps SpawnSetX / SpawnSetY: geser semua trap yang baru dibuat dari posisi bawaannya
void CharacterBase::setTrap(const string &requestedTrap)
{
	auto children = getGameLayer()->getChildren();
	const unsigned int oldCount = children ? children->count() : 0;

	spawnTrap(requestedTrap);

	const auto spawnSet = AiCompat::trapSpawnSet(requestedTrap);
	children = getGameLayer()->getChildren();
	if ((spawnSet.first == 0.0f && spawnSet.second == 0.0f) || !children)
		return;

	const Vec2 shift(_isFlipped ? -spawnSet.first : spawnSet.first, spawnSet.second);
	for (unsigned int i = oldCount; i < children->count(); ++i)
	{
		auto trap = static_cast<CCNode *>(children->objectAtIndex(i));
		trap->setPosition(trap->getPosition() + shift);
	}
}

void CharacterBase::spawnTrap(const string &requestedTrap)
{
	// AiCompat.lua (#Traps): "Amaterasu2 = Amaterasu" -> Amaterasu2 memakai perilaku Amaterasu,
	// dan bisa dipakai karakter mana pun lewat <e type="setTrap">Amaterasu2</e>.
	// aiName menentukan perilaku, trapName adalah data xml yang dimuat.
	const string aiName = AiCompat::resolveTrapFor(requestedTrap, getName(), _master ? _master->getName() : string());
	string trapName = aiName;
	if (aiName != requestedTrap && AiCompat::trapXmlExists(requestedTrap, aiName == SkillEnum::KageBom, rootName()))
	{
		trapName = requestedTrap;
	}

	if (aiName == "Amaterasu")
	{
		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (getGroup() != hero->getGroup() && hero->isPlayerOrCom() && hero->_state != State::HURT && hero->_state != State::DEAD)
			{
				float distanceX = (hero->getPosition() - getPosition()).x;
				if (distanceX < kAttackRange)
				{
					if (!hero->_isVisable)
					{
						if (hero->formName() == HeroEnum::Konan ||
							hero->formName() == HeroEnum::Deidara)
						{
							hero->unschedule(schedule_selector(CharacterBase::disableBuff));
						}

						hero->setOpacity(255);
						hero->setVisible(true);
						hero->_isVisable = true;

						if (hero->_hpBar)
							hero->_hpBar->setVisible(true);
						if (hero->_shadow)
							hero->_shadow->setVisible(true);
					}
				}
			}
		}

		if (formName() == HeroEnum::ImmortalSasuke)
		{
			Vec2 targetPoint = _mainTarget ? _mainTarget->getPosition() : getPosition();

			for (int z = 0; z < 3; z++)
			{
				if (z == 0)
				{
					auto trap = Bullet::create();
					trap->_master = this;
					trap->setID(trapName, Role::Mon, _group, rootName());
					trap->_inheritTrueDmg = _lastTrueDmg + _inheritTrueDmg;
					if (trap->_loadFailed)
						continue;
					trap->setAnchorPoint(Vec2(0.5, 0));
					trap->setPosition(Vec2(targetPoint.x, targetPoint.y + 32));
					trap->idle();
					trap->attack(NAttack);
					trap->scheduleOnce(schedule_selector(Bullet::removeSelf), 4.0f);
					getGameLayer()->addChild(trap, -trap->getPositionY());
				}
				else if (z == 1)
				{
					for (int i = 0; i < 3; i++)
					{
						auto trap = Bullet::create();
						trap->_master = this;
						trap->setID(trapName, Role::Mon, _group, rootName());
						trap->_inheritTrueDmg = _lastTrueDmg + _inheritTrueDmg;
						if (trap->_loadFailed)
							continue;
						trap->setAnchorPoint(Vec2(0.5, 0));
						trap->setPosition(Vec2(targetPoint.x + (i - 1) * 60, targetPoint.y));
						trap->idle();
						trap->attack(NAttack);
						trap->scheduleOnce(schedule_selector(Bullet::removeSelf), 4.0f);
						getGameLayer()->addChild(trap, -trap->getPositionY());
					}
				}
				else if (z == 2)
				{
					auto trap = Bullet::create();
					trap->_master = this;
					trap->setID(trapName, Role::Mon, _group, rootName());
					trap->_inheritTrueDmg = _lastTrueDmg + _inheritTrueDmg;
					if (trap->_loadFailed)
						continue;
					trap->setAnchorPoint(Vec2(0.5, 0));
					trap->setPosition(Vec2(targetPoint.x, targetPoint.y - 32));
					trap->idle();
					trap->attack(NAttack);
					trap->scheduleOnce(schedule_selector(Bullet::removeSelf), 4.0f);
					getGameLayer()->addChild(trap, -trap->getPositionY());
				}
			}
		}
		else
		{
			for (int z = 0; z < 3; z++)
			{
				if (z == 0)
				{
					for (int i = 0; i < 3; i++)
					{
						auto trap = Bullet::create();
						trap->_master = this;
						trap->setID(trapName, Role::Mon, _group, rootName());
						trap->_inheritTrueDmg = _lastTrueDmg + _inheritTrueDmg;
						if (trap->_loadFailed)
							continue;
						trap->setPosition(Vec2(getPositionX() + (_isFlipped ? -112 : 112), getPositionY() + (48 - i * 24)));
						trap->idle();
						trap->attack(NAttack);
						trap->scheduleOnce(schedule_selector(Bullet::removeSelf), 2.5f);
						getGameLayer()->addChild(trap, -trap->getPositionY());
					}
				}
				else if (z == 1)
				{
					for (int i = 0; i < 2; i++)
					{
						auto trap = Bullet::create();
						trap->_master = this;
						trap->setID(trapName, Role::Mon, _group, rootName());
						trap->_inheritTrueDmg = _lastTrueDmg + _inheritTrueDmg;
						if (trap->_loadFailed)
							continue;
						trap->setPosition(Vec2(getPositionX() + (_isFlipped ? -80 : 80), getPositionY() + (32 - i * 24)));
						trap->idle();
						trap->attack(NAttack);
						trap->scheduleOnce(schedule_selector(Bullet::removeSelf), 2.5f);
						getGameLayer()->addChild(trap, -trap->getPositionY());
					}
				}
				else
				{
					auto trap = Bullet::create();
					trap->_master = this;
					trap->setID(trapName, Role::Mon, _group, rootName());
					trap->_inheritTrueDmg = _lastTrueDmg + _inheritTrueDmg;
					if (trap->_loadFailed)
						continue;
					trap->setPosition(Vec2(getPositionX() + (_isFlipped ? -48 : 48), getPositionY() + 22));
					trap->idle();
					trap->attack(NAttack);
					trap->scheduleOnce(schedule_selector(Bullet::removeSelf), 2.5f);
					getGameLayer()->addChild(trap, -trap->getPositionY());
				}
			}
		}
	}
	else if (aiName == SkillEnum::KageBom)
	{
		// Dipindahkan dari Shikamaru::onSetTrap supaya karakter lain juga bisa memakainya.
		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (getGroup() != hero->getGroup() && hero->isPlayerOrCom() && hero->getState() != State::DEAD && hero->_isVisable && !hero->_isSticking)
			{
				float distanceX = (hero->getPosition() - getPosition()).x;
				float atkRangeX = kAttackRange;
				if (abs(distanceX) <= atkRangeX)
				{
					auto trap = Monster::create();
					trap->setMaster(this);
					trap->setID(trapName, Role::Mon, getGroup(), rootName());
					trap->_inheritTrueDmg = _lastTrueDmg + _inheritTrueDmg;
					if (trap->_loadFailed)
						continue;
					trap->setPosition(Vec2(hero->getPositionX(), hero->getPositionY()));
					trap->idle();
					trap->attack(NAttack);
					getGameLayer()->addChild(trap, -trap->getPositionY());
				}
			}
		}
	}
	else if (aiName == "Kusuri")
	{
		// Dipindahkan dari Karin::onSetTrap supaya karakter lain juga bisa memakainya.
		for (int i = 0; i < 3; i++)
		{
			auto trap = Bullet::create();
			trap->setAnchorPoint(Vec2(0.5f, 0));
			trap->setMaster(this);
			trap->setID(trapName, Role::Mon, getGroup(), rootName());
			trap->_inheritTrueDmg = _lastTrueDmg + _inheritTrueDmg;
			if (trap->_loadFailed)
				continue;

			if (i == 0)
				trap->setPosition(Vec2(getPositionX() + (_isFlipped ? -24 : 24), getPositionY() - 24));
			else if (i == 1)
				trap->setPosition(Vec2(getPositionX() + (_isFlipped ? 24 : -24), getPositionY() - 24));
			else if (i == 2)
				trap->setPosition(Vec2(getPositionX(), getPositionY() + 24));

			trap->attack(NAttack);
			getGameLayer()->addChild(trap, -trap->getPositionY());
		}
	}
	else
	{
		onSetTrap(aiName);
	}
}

void CharacterBase::removeSelf(float dt)
{
	dealloc();
}

void CharacterBase::setMonAttack(int skillNum)
{
	// AiCompat.lua (#Clone): setMonAttack = n = skillNN
	SummonSystem::onMonAttack(this, skillNum);

	for (auto mo : _monsterArray)
	{
		if (mo->_luaDef)
			continue; // summon buatan Lua sudah ditangani di atas

		if (!AiCompat::behaviorIs(mo->getName(), "Traps"))
		{
			if (formName() == HeroEnum::Kiba)
			{
				mo->attack(SKILL1);
			}
			else if (formName() == HeroEnum::Kankuro)
			{
				if (AiCompat::behaviorIs(mo->getName(), KugutsuEnum::Karasu))
				{
					if (skillNum == 1)
					{
						// skill1_1 Kankuro (skill10 di XML: setMonAttack 1) -> Karasu memakai skill1-nya.
						// Dilewati bila Karasu tidak punya animasi skill1 (runAction(nullptr) akan crash).
						if (mo->getSkill1Action())
							mo->attack(SKILL1);
						else
							CCLOG("[setMonAttack] Karasu tidak punya skill1 di XML-nya, perintah dilewati");
					}
					else if (skillNum == 2)
					{
						mo->attack(SKILL2);
					}
				}
			}
			else if (formName() == HeroEnum::Chiyo)
			{
				if (AiCompat::behaviorIs(mo->getName(), KugutsuEnum::Parents))
				{
					if (skillNum == 1 && !mo->_skillChangeBuffValue)
					{
						mo->attack(SKILL1);
					}
					else if (skillNum == 2)
					{
						mo->attack(SKILL2);
					}
				}
			}
			else if (formName() == HeroEnum::Itachi ||
					 formName() == HeroEnum::ImmortalSasuke)
			{
				if (_state == State::NATTACK)
				{
					mo->attack(NAttack);
				}
			}
		}
	}
}

void CharacterBase::setTransform()
{
	// AiCompat.lua (#Transform): "Guy = Guy8Gates" -> ganti ke objek baru yang AI-nya berbeda.
	// Penggantian dilakukan di frame berikutnya (doLuaTransform) karena objek ini masih
	// menjalankan action-nya sendiri saat setTransform dipanggil.
	if (isPlayerOrCom())
	{
		if (!_luaTransformTarget.empty())
			return; // sudah menunggu penggantian

		const string target = AiCompat::transformTarget(getName());
		if (!target.empty())
		{
			if (!AiCompat::unitXmlExists(target))
			{
				CCLOG("[AiCompat] Transform %s -> %s dibatalkan: data %s tidak ada", getName().c_str(), target.c_str(), target.c_str());
				return;
			}
			_luaTransformTarget = target;
			scheduleOnce(schedule_selector(CharacterBase::doLuaTransform), 0.0f);
			return;
		}
	}

	CCNotificationCenter::sharedNotificationCenter()->removeObserver(this, "acceptAttack");
	unschedule(schedule_selector(CharacterBase::dehealBuff));

	if (formName() == HeroEnum::Lee ||
		formName() == HeroEnum::RockLee)
	{
		removeBuffEffect("dhBuff");
	}
	else
	{
		if (_skillUPBuffValue)
		{
			unschedule(schedule_selector(CharacterBase::disableBuff));
			disableBuff(0.1f);
		}

		removeBuffEffect("all");
	}

	auto oldNAttackValue = getNAttackValue();
	auto oldMaxHP = getMaxHP();
	auto oldHP = getHP();
	// Hero::setID mengosongkan chakra, jadi simpan dulu
	auto oldCKR = getCKR();
	auto oldCKR2 = getCKR2();

	// NOTE: Update HudLayer logic was moved to Hero::setID
	if (formName() == HeroEnum::Naruto)
		setID(HeroEnum::SageNaruto, _role, _group);
	else if (formName() == HeroEnum::SageNaruto)
		setID(HeroEnum::RikudoNaruto, _role, _group);
	else if (formName() == HeroEnum::Jiraiya)
		setID(HeroEnum::SageJiraiya, _role, _group);
	else if (formName() == HeroEnum::Sasuke)
		setID(HeroEnum::ImmortalSasuke, _role, _group);
	else if (formName() == HeroEnum::Lee)
		setID(HeroEnum::RockLee, _role, _group);
	else if (formName() == HeroEnum::RockLee)
		setID(HeroEnum::Lee, _role, _group);
	else if (formName() == HeroEnum::Pain)
		setID(HeroEnum::Nagato, _role, _group);

	setNAttackValue(oldNAttackValue);
	setMaxHPValue(oldMaxHP, false);
	setHPValue(oldHP);
	setCKR(oldCKR);
	setCKR2(oldCKR2);
	if (isPlayer())
	{
		getGameLayer()->setCKRLose(false);
		getGameLayer()->setCKRLose(true);
	}

	if (_hpBar)
	{
		_hpBar->setPositionY(getHeight());
	}

	if (isGearCD)
	{
		_sAttackCD1 -= 5;
		_sAttackCD2 -= 5;
		_sAttackCD3 -= 5;
	}

	if (isPlayer())
		getGameLayer()->setHPLose(getHpPercent());
}

void CharacterBase::doLuaTransform(float dt)
{
	const string newName = _luaTransformTarget;
	_luaTransformTarget.clear();

	auto gameLayer = getGameLayer();
	if (newName.empty() || !gameLayer || _state == State::DEAD)
		return;

	// Jaga objek lama tetap hidup sampai penggantian selesai (dilepas lagi di akhir fungsi).
	retain();

	const Vec2 oldPosition = getPosition();
	const bool oldFlipped = _isFlipped;
	const auto oldNAttackValue = getNAttackValue();
	const auto oldMaxHP = getMaxHP();
	const auto oldHP = getHP();
	auto hudLayer = gameLayer->getHudLayer();

	// 1. Buat objek baru. Kelas AI-nya mengikuti #Characters (mis. Guy8Gates = Chiyo).
	auto newChar = gameLayer->addHero(newName, getRole(), getGroup(), getSpawnPoint(), getCharId());

	newChar->setPosition(oldPosition);
	gameLayer->reorderChild(newChar, -oldPosition.y);
	if (newChar->_shadow)
		newChar->_shadow->setPosition(oldPosition);
	newChar->_isFlipped = oldFlipped;
	newChar->setFlipX(oldFlipped);
	newChar->setWalkSpeed(newChar->_originSpeed);

	// 2. Bawa status pertandingan ke objek baru.
	newChar->setCoin(getCoin());
	newChar->setCKR(getCKR());
	newChar->setCKR2(getCKR2());
	newChar->setEXP(getEXP());
	newChar->setLV(getLV());
	newChar->setKillNum(getKillNum());
	newChar->setGearArray(getGearArray());
	newChar->setRebornTime(getRebornTime());
	newChar->_isCanOugis1 = _isCanOugis1;
	newChar->_isCanOugis2 = _isCanOugis2;
	newChar->_deadNum = _deadNum;
	newChar->_flogNum = _flogNum;
	newChar->isBaseDanger = isBaseDanger;
	newChar->_isAI = _isAI;
	newChar->_modAiOff = _modAiOff;
	newChar->_modHpPreset = _modHpPreset;
	newChar->_modHpOldMax = _modHpOldMax;
	newChar->_modHpChoice = _modHpChoice;
	newChar->_modHpLock = _modHpLock;
	newChar->_modNoCD = _modNoCD;
	newChar->_modTrueDmg = _modTrueDmg;

	// efek gear
	newChar->_isCanGear00 = _isCanGear00;
	newChar->_isCanGear03 = _isCanGear03;
	newChar->_isCanGear06 = _isCanGear06;
	newChar->gearCKRValue = gearCKRValue;
	newChar->isAttackGainCKR = isAttackGainCKR;
	newChar->gearRecoverValue = gearRecoverValue;
	newChar->hasArmorBroken = hasArmorBroken;
	newChar->hasArmor = hasArmor;
	newChar->isGearCD = isGearCD;

	// HP dan serangan dibawa apa adanya (sama seperti transform bawaan)
	newChar->setMaxHPValue(oldMaxHP, false);
	newChar->setHPValue(oldHP);
	newChar->setNAttackValue(oldNAttackValue);
	if (isGearCD)
	{
		newChar->_sAttackCD1 -= 5;
		newChar->_sAttackCD2 -= 5;
		newChar->_sAttackCD3 -= 5;
	}
	newChar->changeHPbar();

	// 3. Bersihkan objek lama (sama seperti pergantian karakter di RandomDeathmatch).
	CCNotificationCenter::sharedNotificationCenter()->removeAllObservers(this);
	stopAllActions();
	auto monsters = getMonsterArray();
	for (auto mo : monsters)
	{
		if (auto heroMo = dynamic_cast<Hero *>(mo))
		{
			heroMo->dealloc();
		}
		else
		{
			CCNotificationCenter::sharedNotificationCenter()->removeAllObservers(mo);
			mo->stopAllActions();
			mo->unscheduleAllSelectors();
			mo->removeFromParent();
		}
	}
	removeAllClones();
	std::erase(gameLayer->_CharacterArray, this);
	gameLayer->clearAllFlogsMainTarget(this);
	if (_shadow)
		_shadow->removeFromParent();
	if (getMaster())
		getMaster()->removeMon(this);
	removeFromParent();

	// 4. HUD dan AI untuk objek baru.
	gameLayer->setSkillFinish(true);
	if (newChar->isPlayer())
	{
		gameLayer->currentPlayer = newChar;
		hudLayer->updateSkillButtons();
		hudLayer->status_hpbar->setOpacity(255);
		gameLayer->setHPLose(newChar->getHpPercent());
	}
	// Kunci skill awal milik AI tujuan (mis. skill2 & skill3 Chiyo) dipasang SETELAH tombol
	// diperbarui, karena updateSkillButtons membuka semua tombol skill 1-3.
	gameLayer->runPendingHUDCallbacks();

	if (newChar->isCom() || (newChar->isPlayer() && newChar->_isAI))
	{
		newChar->doAI();
	}

	autorelease(); // lepas retain() di atas; objek lama dibebaskan di akhir frame
}

float CharacterBase::getHpPercent()
{
	float percent = 1.0f * getHP() / getMaxHP();
	return percent;
}

// Bonus True Damage dari Mod Menu: Player memakai s_trueDmg, Team/Enemy memakai pilihan per karakter.
int CharacterBase::getModTrueDmg(int idx)
{
	const bool on = isPlayer() ? HudLayer::s_trueDmg[idx] : (_modTrueDmg & (1 << idx)) != 0;
	return on ? 10000 : 0;
}

void CharacterBase::attack(ABType type)
{
	if (_state == State::SPAWN)
		return;

	// AiCompat.lua (#Clone): lock / unlock / Skills = Lock
	if (SummonSystem::isSkillLocked(this, type))
		return;

	if (isPlayer() && type == NAttack)
	{
		if (!getGameLayer()->getSkillFinish() && !_isOnlySkillLocked)
			return;
	}

	switch (type)
	{
	case NAttack:
		_attackValue = getNAttackValue() + (_lastTrueDmg = getModTrueDmg(0));
		_attackType = _nAttackType;
		_attackRangeX = _nAttackRangeX;
		_attackRangeY = _nAttackRangeY;
		nAttack();
		break;
	case SKILL1:
		if (isPlayer())
		{
			if (_isControlled)
				getGameLayer()->getHudLayer()->skill1Button->click();
		}

		_attackValue = getSAttackValue1() + (_lastTrueDmg = getModTrueDmg(1));
		_attackType = _sAttackType1;
		_attackRangeX = _sAttackRangeX1;
		_attackRangeY = _sAttackRangeY1;
		sAttack(SKILL1);
		break;
	case SKILL2:
		if (isPlayer())
		{
			if (_isControlled)
				getGameLayer()->getHudLayer()->skill2Button->click();
		}

		_attackValue = getSAttackValue2() + (_lastTrueDmg = getModTrueDmg(2));
		_attackType = _sAttackType2;
		_attackRangeX = _sAttackRangeX2;
		_attackRangeY = _sAttackRangeY2;
		sAttack(SKILL2);
		break;
	case SKILL3:
		if (isPlayer())
		{
			if (_isControlled)
				getGameLayer()->getHudLayer()->skill3Button->click();
		}

		_attackValue = getSAttackValue3() + (_lastTrueDmg = getModTrueDmg(3));
		_attackType = _sAttackType3;
		_attackRangeX = _sAttackRangeX3;
		_attackRangeY = _sAttackRangeY3;
		sAttack(SKILL3);
		break;
	case OUGIS1:
		if ((isNotPlayer() || _isAI) && !(_isControlled && _controller && _controller->isPlayer()) &&
			!(isPlayer() && HudLayer::s_noCD[3]) && !(!isPlayer() && (_modNoCD & (1 << 3)))) // tanpa cooldown: AI juga tidak memotong chakra
		{
			uint32_t ckr = getCKR();
			if (ckr >= 15000)
			{
				ckr -= 15000;
				setCKR(ckr);
			}
			else
			{
				setCKR(0);
			}
			if (ckr < 15000)
			{
				_isCanOugis1 = false;
			}
			if (isPlayer())
				getGameLayer()->setCKRLose(false);
		}

		_attackValue = getSAttackValue4() + (_lastTrueDmg = getModTrueDmg(4));
		_attackType = _sAttackType4;
		_attackRangeX = _sAttackRangeX4;
		_attackRangeY = _sAttackRangeY4;
		oAttack(OUGIS1);
		break;
	case OUGIS2:
		if ((isNotPlayer() || _isAI) && !(_isControlled && _controller && _controller->isPlayer()) &&
			!(isPlayer() && HudLayer::s_noCD[4]) && !(!isPlayer() && (_modNoCD & (1 << 4)))) // tanpa cooldown: AI juga tidak memotong chakra
		{
			uint32_t ckr2 = getCKR2();
			if (ckr2 >= 25000)
			{
				ckr2 -= 25000;
				setCKR2(ckr2);
			}
			else
			{
				setCKR2(0);
			}
			if (ckr2 < 25000)
			{
				_isCanOugis2 = false;
			}
			if (isPlayer())
				getGameLayer()->setCKRLose(true);
		}

		_attackValue = getSAttackValue5() + (_lastTrueDmg = getModTrueDmg(5));
		_attackType = _sAttackType5;
		_attackRangeX = _sAttackRangeX5;
		_attackRangeY = _sAttackRangeY5;
		oAttack(OUGIS2);
		break;
	default:
		return;
	}
}

void CharacterBase::nAttack()
{
	if (_state == State::IDLE || _state == State::WALK)
	{
		if (!_isAllAttackLocked || _isOnlySkillLocked)
		{
			if (isPlayer())
			{
				getGameLayer()->setSkillFinish(false);
			}
			if (isNotBullet())
			{
				stopAllActions();
			}
			_state = State::NATTACK;
			runAction(_nAttackAction);
		}
	}
}

void CharacterBase::sAttack(ABType type)
{
	if (_state == State::IDLE || _state == State::WALK || _state == State::NATTACK)
	{
		if (!_isVisable)
		{
			if (formName() == HeroEnum::Konan ||
				formName() == HeroEnum::Deidara)
			{
				unschedule(schedule_selector(CharacterBase::disableBuff));
			}

			setOpacity(255);
			setVisible(true);
			_isVisable = true;

			if (_hpBar)
				_hpBar->setVisible(true);
			if (_shadow)
				_shadow->setVisible(true);
		}

		stopAllActions();

		switch (type)
		{
		case SKILL1:
			if (_isCanSkill1)
			{
				_state = State::SATTACK;
				if (isPlayer())
				{
					getGameLayer()->setSkillFinish(false);
				}
				runAction(_skill1Action);
				if (isPlayer() && _isAI)
					getGameLayer()->getHudLayer()->skill1Button->beganAnimation();
			}
			_isCanSkill1 = false;

			scheduleOnce(schedule_selector(CharacterBase::enableSkill1), skillCDValue(_sAttackCD1, 1));
			_skillReadyAt[0] = nowSeconds() + skillCDValue(_sAttackCD1, 1);
			break;
		case SKILL2:
			if (_isCanSkill2)
			{
				_state = State::SATTACK;
				if (isPlayer())
				{
					getGameLayer()->setSkillFinish(false);
				}
				runAction(_skill2Action);
				if (isPlayer() && _isAI)
					getGameLayer()->getHudLayer()->skill2Button->beganAnimation();
			}

			_isCanSkill2 = false;

			scheduleOnce(schedule_selector(CharacterBase::enableSkill2), skillCDValue(_sAttackCD2, 2));
			_skillReadyAt[1] = nowSeconds() + skillCDValue(_sAttackCD2, 2);

			break;
		case SKILL3:
			if (_isCanSkill3)
			{
				_state = State::SATTACK;
				if (isPlayer())
				{
					getGameLayer()->setSkillFinish(false);
				}
				runAction(_skill3Action);
				if (isPlayer() && _isAI)
					getGameLayer()->getHudLayer()->skill3Button->beganAnimation();
			}
			_isCanSkill3 = false;

			scheduleOnce(schedule_selector(CharacterBase::enableSkill3), skillCDValue(_sAttackCD3, 3));
			_skillReadyAt[2] = nowSeconds() + skillCDValue(_sAttackCD3, 3);
			break;
		default:
			break;
		}
	}
}

void CharacterBase::oAttack(ABType type)
{
	if (_state == State::IDLE || _state == State::WALK || _state == State::NATTACK)
	{
		if (isPlayer())
		{
			getGameLayer()->setSkillFinish(false);
		}
		if (!_isVisable)
		{
			if (formName() == HeroEnum::Konan ||
				formName() == HeroEnum::Deidara)
			{
				unschedule(schedule_selector(CharacterBase::disableBuff));
			}

			setOpacity(255);
			setVisible(true);
			_isVisable = true;

			if (_hpBar)
				_hpBar->setVisible(true);
			if (_shadow)
				_shadow->setVisible(true);
		}

		stopAllActions();
		switch (type)
		{
		case OUGIS1:
			_state = State::OATTACK;
			runAction(_skill4Action);
			break;
		case OUGIS2:
			_state = State::O2ATTACK;
			runAction(_skill5Action);
			break;
		default:
			break;
		}
	}
}

bool CharacterBase::checkHasMovement()
{
#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID || CC_TARGET_PLATFORM == CC_PLATFORM_IOS)
	// DRIVEND BY JOYSTICK
	return false;
#else
	return getGameLayer()->checkHasAnyMovement();
#endif
}

void CharacterBase::idle()
{
	if (_state != State::IDLE && _state != State::DEAD && _state != State::SPAWN)
	{
		_state = State::IDLE;
		stopAllActions();
		_backY = 0;
		_hurtFromLeft = false;
		_hurtFromRight = false;
		_isHitOne = false;
		_isCatchOne = false;
		_isSticking = false;
		_knockLength = 0;
		_originY = 0;
		_sticker = nullptr;
		_knockDirection = false;

		unschedule(schedule_selector(CharacterBase::stopMove));

		bool _isPlayer = isPlayer();

		if (_isPlayer)
		{
			if (!_isAllAttackLocked && !_isOnlySkillLocked)
			{
				getGameLayer()->setSkillFinish(true);
			}
		}

		if (!getGameLayer()->_isAttackButtonRelease &&
			_isPlayer &&
			!_attackType.empty() &&
			!_isAllAttackLocked)
		{
			getGameLayer()->setSkillFinish(true);
			attack(NAttack);
		}
		else
		{
			if (_isPlayer && checkHasMovement())
				return;

			runAction(_idleAction);
		}
	}
}

void CharacterBase::walk(Vec2 direction)
{
	if (_state == State::IDLE || _state == State::WALK || (_state == State::NATTACK && !isPlayerOrCom()))
	{
		isHurtingTower = false;

		if (_state == State::NATTACK &&
			_isOnlySkillLocked &&
			(formName() == HeroEnum::Suigetsu ||
			 formName() == HeroEnum::Jugo ||
			 formName() == HeroEnum::Hiruzen ||
			 formName() == HeroEnum::Kisame))
		{
			if (isNotPlayer())
			{
				return;
			}
		}
		else if (_state == State::IDLE || _state == State::NATTACK)
		{
			stopAllActions();
			runAction(_walkAction);
		}

		_state = State::WALK;

		// NOTE: FIXED when direction.x is zero but still set to flipped
		if (direction.x != 0)
		{
			_isFlipped = direction.x > 0 ? false : true;
			setFlipX(_isFlipped);
			if (_healBuffEffect)
			{
				_healBuffEffect->setFlipX(_isFlipped);
			}
		}

		if (formName() == HeroEnum::Itachi ||
			formName() == HeroEnum::ImmortalSasuke ||
			formName() == HeroEnum::Chiyo)
		{
			for (auto mo : _monsterArray)
			{
				if (AiCompat::behaviorIs(mo->getName(), "ItachiSusano") ||
					AiCompat::behaviorIs(mo->getName(), "SasukeSusano"))
				{
					mo->setFlipX(_isFlipped);
				}
				else if (AiCompat::behaviorIs(mo->getName(), KugutsuEnum::Parents))
				{
					if (mo->_state == State::IDLE)
					{
						mo->setFlipX(_isFlipped);
						mo->_isFlipped = _isFlipped;
					}
				}
			}
		}

		_velocity = Vec2(direction.x * _walkSpeed * kSpeedBase, direction.y * _walkSpeed * kSpeedBase);
	}
}

bool CharacterBase::hurt()
{
	if (_state != State::SATTACK &&
		_state != State::JUMP &&
		_state != State::OATTACK &&
		_state != State::O2ATTACK &&
		_state != State::FLOAT &&
		_state != State::DEAD &&
		_state != State::KNOCKDOWN &&
		_state != State::AIRHURT &&
		!_isSticking &&
		!_isCatchOne &&
		!_isArmored)
	{
		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (getGroup() == hero->getGroup() &&
				hero->formName() == HeroEnum::Chiyo &&
				hero->_state != State::DEAD &&
				hero->_buffStartTime)
			{
				Vec2 sp = hero->getPosition() - getPosition();
				if (abs(sp.x) <= kAttackRange)
				{
					return false;
				}
			}
		}
		if (formName() == HeroEnum::Chiyo)
		{
			for (auto mo : _monsterArray)
			{
				if (AiCompat::behaviorIs(mo->getName(), KugutsuEnum::Parents) && !mo->_skillChangeBuffValue && mo->_state != State::SATTACK && mo->_state != State::DEAD)
				{
					Vec2 sp = mo->getPosition() - getPosition();
					if (sp.x <= 48)
					{
						return false;
					}
				}
			}
		}

		if (isPlayer())
		{
			getGameLayer()->setSkillFinish(false);
		}

		_state = State::HURT;
		stopAllActions();
		if (_hurtAction)
		{
			auto call = CallFunc::create(std::bind(&CharacterBase::idle, this));
			auto seq = newSequence(_hurtAction, call);
			runAction(seq);
		}
		return true;
	}
	return false;
}

bool CharacterBase::hardHurt(int delayTime, bool isHurtAction, bool isCatch, bool isStick, bool isStun)
{
	if ((_state != State::JUMP || isStick) &&
		_state != State::O2ATTACK &&
		(_state != State::FLOAT || isStick) &&
		_state != State::DEAD &&
		(_state != State::KNOCKDOWN || isStick) &&
		_state != State::AIRHURT &&
		!_isSticking &&
		!_isCatchOne &&
		!_isArmored)
	{
		if (_state == State::FLOAT ||
			_state == State::AIRHURT ||
			_state == State::JUMP)
		{
			setPositionY(_originY);
			_originY = 0;
			getGameLayer()->reorderChild(this, -getPositionY());
		}

		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (getGroup() == hero->getGroup() &&
				hero->formName() == HeroEnum::Chiyo &&
				hero->_state != State::DEAD &&
				hero->_buffStartTime)
			{
				Vec2 sp = hero->getPosition() - getPosition();
				if (abs(sp.x) <= kAttackRange)
				{
					return false;
				}
			}
		}

		if (formName() == HeroEnum::Chiyo)
		{
			for (auto mo : _monsterArray)
			{
				if (AiCompat::behaviorIs(mo->getName(), KugutsuEnum::Parents) && !mo->_skillChangeBuffValue && mo->_state != State::SATTACK && mo->_state != State::DEAD)
				{
					Vec2 sp = mo->getPosition() - getPosition();
					if (sp.x <= 48)
					{
						if (mo->_isCanSkill3)
						{
							mo->attack(SKILL3);
						}
						return false;
					}
				}
			}
		}

		if (isPlayer())
		{
			getGameLayer()->setSkillFinish(false);
		}
		if (isStick)
		{
			_sticker = _slayer;
		}

		if (isCatch)
		{
			setVisible(false);
			_isVisable = false;

			if (_shadow)
			{
				_shadow->setVisible(false);
			}
		}

		_state = State::HURT;
		stopAllActions();

		Vector<FiniteTimeAction *> list;
		if (isHurtAction)
		{
			list.pushBack(_hurtAction);
		}
		else
		{
			_isSticking = true;
			string path = getName();
			if (isStick && isStun) // TODO: Use HardHurtState::CatchAir instead
				path += "_AirHurt_02";
			else
				path += "_Hurt_02";

			auto frame = getSpriteFrame(path);
			if (frame == nullptr)
			{ // Try use xxx_AirHurt_01 instead of xxx_AirHurt_02
				path = getName() + "_AirHurt_01";
				frame = getSpriteFrame(path);

				if (frame == nullptr)
					CCMessageBox(path.c_str(), "Not found hard hurt frame");
			}

			Vector<SpriteFrame *> spriteFrames;
			spriteFrames.pushBack(frame);
			auto tempAnimation = Animation::createWithSpriteFrames(spriteFrames, 0.1f);
			auto tempAction = Animate::create(tempAnimation);
			list.pushBack(tempAction);
		}

		if (isStun)
		{
			auto call = CallFunc::create(std::bind(&CharacterBase::setSkillEffect, this, "stun"));
			list.pushBack(call);
		}

		auto delay = DelayTime::create(delayTime / 1000.0f);
		list.pushBack(delay);

		auto call = CallFunc::create(std::bind(&CharacterBase::idle, this));
		list.pushBack(call);

		auto seq = Sequence::create(list);
		runAction(seq);

		return true;
	}

	return false;
}

void CharacterBase::airHurt()
{
	if (_state == State::FLOAT || _state == State::AIRHURT)
	{
		if (isPlayer())
		{
			getGameLayer()->setSkillFinish(false);
		}

		if (_state == State::AIRHURT)
		{
			getActionManager()->removeAction(_airHurtAction);
			unschedule(schedule_selector(CharacterBase::resumePauseStuff));
		}
		_state = State::AIRHURT;
		runAction(_airHurtAction);
		getActionManager()->pauseTarget(this);
		scheduleOnce(schedule_selector(CharacterBase::resumePauseStuff), 0.2f);
	}
}

void CharacterBase::resumePauseStuff(float dt)
{
	getActionManager()->resumeTarget(this);
}

void CharacterBase::absorb(Vec2 position, bool isImmediate)
{
	if (_state == State::IDLE ||
		_state == State::WALK ||
		_state == State::NATTACK)
	{
		if (_isArmored || _isSticking)
			return;

		if (isPlayer())
		{
			getGameLayer()->setSkillFinish(false);
		}
		_state = State::HURT;

		Vector<FiniteTimeAction *> list;
		if (isImmediate)
		{
			stopAllActions();
			auto mv = MoveTo::create(0.2f, position);
			list.pushBack(_hurtAction);
			runAction(mv);
		}
		else
		{
			Vec2 direction = getPosition() - position;
			position.x = direction.x > 0 ? getPositionX() - 16 : getPositionX() + 16;
			position.y = direction.y > 0 ? getPositionY() - 8 : getPositionY() + 8;
			auto mv = MoveTo::create(0.2f, position);
			list.pushBack(mv);
		}

		auto call = CallFunc::create(std::bind(&CharacterBase::idle, this));
		list.pushBack(call);
		auto seq = Sequence::create(list);
		runAction(seq);
	}
}

void CharacterBase::floatUP(float floatHeight, bool isCancelSkill)
{
	if (_state == State::SATTACK && !isCancelSkill)
	{
		return;
	}

	if (_state != State::JUMP &&
		_state != State::FLOAT &&
		_state != State::O2ATTACK &&
		_state != State::OATTACK &&
		_state != State::AIRHURT &&
		_state != State::DEAD &&
		!_isSticking &&
		!_isCatchOne &&
		!_isArmored)
	{
		for (auto hero : getGameLayer()->_CharacterArray)
		{
			if (getGroup() == hero->getGroup() &&
				hero->formName() == HeroEnum::Chiyo &&
				hero->_state != State::DEAD &&
				hero->_buffStartTime)
			{
				Vec2 sp = hero->getPosition() - getPosition();
				if (abs(sp.x) <= kAttackRange)
				{
					return;
				}
			}
		}

		if (formName() == HeroEnum::Chiyo)
		{
			for (auto mo : _monsterArray)
			{
				if (AiCompat::behaviorIs(mo->getName(), KugutsuEnum::Parents) && !mo->_skillChangeBuffValue && mo->_state != State::SATTACK && mo->_state != State::DEAD)
				{
					Vec2 sp = mo->getPosition() - getPosition();
					if (sp.x <= 48)
					{
						if (mo->_isCanSkill3)
						{
							mo->attack(SKILL3);
						}
						return;
					}
				}
			}
		}

		if (isPlayer())
		{
			getGameLayer()->setSkillFinish(false);
		}
		_state = State::FLOAT;
		stopAllActions();

		float posX = getPositionX();
		float posY = getPositionY();
		_originY = posY;
		ActionInterval *_floatAwayAction;

		if (floatHeight == 64)
			_floatAwayAction = JumpTo::create(0.8f, Vec2(posX + (_isFlipped ? 64 : -64), posY), 64, 1);
		else if (floatHeight == 128)
			_floatAwayAction = JumpTo::create(1.0f, Vec2(posX + (_isFlipped ? 128 : -128), posY), 64, 1);
		else
			_floatAwayAction = JumpTo::create(0.3f, Vec2(posX + (_isFlipped ? 8 : -8), posY), 16, 1);

		auto call = CallFunc::create(std::bind(&CharacterBase::knockDown, this));
		_floatUPAction = newSequence(_floatAwayAction, call);

		runAction(_floatUPAction);
		runAction(_floatAction);
	}
}

void CharacterBase::knockDown()
{
	if (_state != State::KNOCKDOWN && _state != State::DEAD)
	{
		_state = State::KNOCKDOWN;
		stopAllActions();

		runAction(_knockDownAction);
	}
}

void CharacterBase::dead()
{
	getGameModeHandler()->onCharacterDead(this);
	CCNotificationCenter::sharedNotificationCenter()->removeObserver(this, "acceptAttack");

	_isHitOne = false;
	_isCatchOne = false;
	_isSticking = false;
	_isInvincible = false;
	_startPoint = Vec2(0, 0);
	_markPoint = Vec2(0, 0);

	_sticker = nullptr;

	setWalkSpeed(224);
	_originSpeed = 224;

	unscheduleUpdate();

	if (_isControlled)
	{
		_isControlled = false;
		if (_controller->isPlayer())
		{
			// Pengendali adalah pemain (Ino atau alias-nya): AI hero ini dinyalakan lagi dan kendali kembali ke pengendali.
			unschedule(schedule_selector(CharacterBase::setAI));
			_isAI = true;
			_isControlled = false;
			doAI();

			getGameLayer()->controlChar = nullptr;
			getGameLayer()->currentPlayer = _controller;
			getGameLayer()->getHudLayer()->updateSkillButtons();
			getGameLayer()->getHudLayer()->syncSkillCooldowns();
		}

		changeGroup();

		if (isPlayer())
		{
			unschedule(schedule_selector(CharacterBase::setAI));
			_isAI = false;
			getGameLayer()->getHudLayer()->_isAllButtonLocked = false;
		}

		if (_controller->_state != State::DEAD)
		{
			_controller->unschedule(schedule_selector(CharacterBase::resumeActionLua));
			_controller->idle();
			_controller->_isArmored = false;
		}

		_controller = nullptr;
	}

	if (formName() == HeroEnum::Minato || formName() == HeroEnum::Nagato)
	{
		setActionResume2();
	}
	else
	{
		doActionResume();
	}

	removeLostBlood(0.1f);
	unschedule(schedule_selector(CharacterBase::stopMove));
	unschedule(schedule_selector(CharacterBase::setAI));
	unschedule(schedule_selector(CharacterBase::disableHpBar));

	if (isPlayer())
	{
		getGameLayer()->setSkillFinish(false);
		getGameLayer()->getHudLayer()->hpLabel->setString("0");
		getGameLayer()->getHudLayer()->status_hpbar->setOpacity(0);
	}

	// kill all buffEffect
	if (isPlayerOrCom())
	{
		unschedule(schedule_selector(CharacterBase::healBuff));
		_buffStartTime = 0;
		unschedule(schedule_selector(CharacterBase::dehealBuff));

		if (formName() != HeroEnum::RockLee &&
			formName() != HeroEnum::Lee)
		{
			removeBuffEffect("all");
		}
		else
		{
			removeBuffEffect("dhBuff");
		}

		if (_isSuicide)
		{
			_isSuicide = false;
			rebornLabelTime = 3;
		}
		else
		{
			rebornLabelTime = 0;
			_deadNum++;

			if (isPlayer())
			{
				auto deadStr = getGameLayer()->getHudLayer()->deadLabel->getString();
				int deads = to_int(deadStr) + 1;
				getGameLayer()->getHudLayer()->deadLabel->setString(to_cstr(deads));
			}
		}

		if (!_isVisable)
		{
			setOpacity(255);
			setVisible(true);
			_isVisable = true;

			if (_hpBar)
				_hpBar->setVisible(true);
			if (_shadow)
				_shadow->setVisible(true);
		}
	}

	if (_hpBar)
	{
		_hpBar->removeFromParent();
		_hpBar = nullptr;
	}

	if (hearts < 1)
	{
		hearts += 1;
	}

	if (_state == State::FLOAT || _state == State::AIRHURT)
	{
		_state = State::DEAD;
		unschedule(schedule_selector(CharacterBase::removeClone));
		schedule(schedule_selector(CharacterBase::checkActionFinish), 0.0f);
		return;
	}
	else if (_state == State::JUMP)
	{
		setPositionY(_originY);
		_originY = 0;
		getGameLayer()->reorderChild(this, -getPositionY());
	}

	stopAllActions();
	_state = State::DEAD;

	if (isPlayerOrCom())
	{
		CCNotificationCenter::sharedNotificationCenter()->postNotification("updateMap", this);
	}

	if (isNotClone() && isNotSummon())
	{
		auto call = CallFunc::create(std::bind(&CharacterBase::dealloc, this));

		if (isFlog())
		{
			auto fadeOut = FadeOut::create(0.5f);
			auto seq = newSequence(_deadAction, fadeOut, call);
			runAction(seq);
		}
		else
		{
			auto seq = newSequence(_deadAction, call);
			runAction(seq);
		}
	}
	else
	{
		unschedule(schedule_selector(CharacterBase::removeClone));
		setSkillEffect("smk");
		dealloc();
	}
}

void CharacterBase::checkActionFinish(float dt)
{
	if (getActionManager()->numberOfRunningActionsInTarget(this) == 0)
	{
		unschedule(schedule_selector(CharacterBase::checkActionFinish));
		stopAllActions();

		Vector<FiniteTimeAction *> list;
		auto fadeOut = FadeOut::create(0.5f);
		auto call = CallFunc::create(std::bind(&CharacterBase::dealloc, this));
		if (_deadAction)
		{
			list.pushBack(_deadAction);
		}
		if (isFlog())
		{
			list.pushBack(fadeOut);
		}
		list.pushBack(call);
		auto seq = Sequence::create(list);
		runAction(seq);
	}
}

void CharacterBase::dealloc()
{
	LuaAI::forget(this);
}

void CharacterBase::reborn(float dt)
{
	getGameModeHandler()->onCharacterReborn(this);
}

void CharacterBase::setAI(float dt)
{
}

void CharacterBase::doAI()
{
	_isAI = true;
	schedule(schedule_selector(CharacterBase::setAI), 0.1f);
}

bool CharacterBase::findEnemy(Role role, int searchRange, bool masterRange)
{
	if (role == Role::Hero)
	{
		return findEnemyBy(getGameLayer()->_CharacterArray, searchRange, masterRange);
	}
	else if (role == Role::Flog)
	{
		if (isAkatsukiGroup())
			return findEnemyBy(getGameLayer()->_KonohaFlogArray, searchRange, masterRange);
		else
			return findEnemyBy(getGameLayer()->_AkatsukiFlogArray, searchRange, masterRange);
	}
	else if (role == Role::Tower)
	{
		return findEnemyBy(getGameLayer()->_TowerArray, searchRange, masterRange);
	}

	return false;
}

template <typename T>
typename std::enable_if<std::is_base_of<CharacterBase, T>::value, bool>::type
// template find ememy
CharacterBase::findEnemyBy(const vector<T *> &list, int searchRange, bool masterRange)
{
	float distance;
	float curDistance = 0;
	Vec2 sp;
	bool findSome = false;

	for (auto target : list)
	{
		if (target->_state == State::DEAD ||
			target->_isVisable == false ||
			target->_isInvincible ||
			target->isKugutsu())
		{
			continue;
		}

		// AiCompat.lua (#Clone): target / untarget / Area
		if (_luaDef && !SummonSystem::acceptTarget(this, *_luaDef, target))
			continue;

		if ((_state == State::OATTACK || _state == State::O2ATTACK) ||
			(_master && (_master->_state == State::OATTACK || _state == State::O2ATTACK)))
		{
			if (target->isClone() ||
				target->isSummon() ||
				target->isMon())
			{
				continue;
			}
		}

		if (_group != target->_group)
		{
			if (masterRange && _master)
			{
				sp = target->getPosition() - _master->getPosition();
				distance = sp.getLength();
			}
			else
			{
				sp = target->getPosition() - getPosition();
				distance = sp.getLength();
			}

			if (abs(sp.x) < (searchRange ? searchRange : kAttackRange))
			{
				if (target->_isTaunt)
				{
					_mainTarget = target;
					return true;
				}
				if (curDistance && abs(curDistance) > abs(distance))
				{
					_mainTarget = target;
					curDistance = distance;
				}
				else if (!curDistance)
				{
					findSome = true;
					curDistance = distance;
					_mainTarget = target;
				}
			}
		}
	}

	return findSome;
}

// NOTE: Use half the window width as the search range
bool CharacterBase::findEnemy2(Role role)
{
	if (role == Role::Hero)
	{
		return findEnemy2By(getGameLayer()->_CharacterArray);
	}
	else if (role == Role::Flog)
	{
		if (isAkatsukiGroup())
			return findEnemy2By(getGameLayer()->_KonohaFlogArray);
		else
			return findEnemy2By(getGameLayer()->_AkatsukiFlogArray);
	}
	else if (role == Role::Tower)
	{
		return findEnemy2By(getGameLayer()->_TowerArray);
	}

	return false;
}

template <typename T>
typename std::enable_if<std::is_base_of<CharacterBase, T>::value, bool>::type
// template find ememy 2
CharacterBase::findEnemy2By(const vector<T *> &list)
{
	float distance;
	float curDistance = 0;
	Vec2 sp;
	bool findSome = false;

	enemyCombatPoint = 0;
	friendCombatPoint = 0;

	for (auto target : list)
	{
		if (target->_state == State::DEAD ||
			target->_isVisable == false ||
			target->isKugutsu())
		{
			continue;
		}

		// AiCompat.lua (#Clone): target / untarget / Area
		if (_luaDef && !SummonSystem::acceptTarget(this, *_luaDef, target))
			continue;

		sp = target->getPosition() - getPosition();
		distance = sp.getLength();
		if (abs(sp.x) < kAttackRange)
		{
			if (target->isNotClone() && target->isNotSummon())
			{
				int baseSkillCombatPoint = 0;

				if (target->_isCanSkill1)
					baseSkillCombatPoint += _sAttackCombatPoint1;
				if (target->_isCanSkill2)
					baseSkillCombatPoint += _sAttackCombatPoint2;
				if (target->_isCanSkill2)
					baseSkillCombatPoint += _sAttackCombatPoint3;

				if (_group == target->_group)
				{
					if (abs(sp.x) < getGameLayer()->currentMap->getTileSize().width * 3)
					{
						if (target->isNotGuardian())
						{
							friendCombatPoint += baseSkillCombatPoint + target->getHP() +
												 (target->getCKR() / 15000) * target->_sAttackCombatPoint4 +
												 (target->getCKR2() / 25000) * target->_sAttackCombatPoint5;
						}
					}
				}
				else
				{
					if (target->isNotGuardian())
					{
						enemyCombatPoint += baseSkillCombatPoint + target->getHP() +
											(target->getCKR() / 15000) * target->_sAttackCombatPoint4 +
											(target->getCKR2() / 25000) * target->_sAttackCombatPoint5;
					}

					if (!target->_isInvincible && (target->getPositionX() >= getGameLayer()->currentMap->getTileSize().width * 3 && target->getPositionX() <= (getGameLayer()->currentMap->getMapSize().width - 3) * getGameLayer()->currentMap->getTileSize().width))
					{
						if (curDistance && curDistance > distance)
						{
							_mainTarget = target;
							curDistance = distance;
						}
						else if (!curDistance)
						{
							findSome = true;
							curDistance = distance;
							_mainTarget = target;
						}
					}
				}
			}
		}
	}

	return findSome;
}

bool CharacterBase::findTargetEnemy(Role role, bool isTowerDected)
{
	if (role == Role::Hero)
	{
		return findTargetEnemyBy(getGameLayer()->_CharacterArray, isTowerDected);
	}
	else if (role == Role::Flog)
	{
		if (isAkatsukiGroup())
			return findTargetEnemyBy(getGameLayer()->_KonohaFlogArray, isTowerDected);
		else
			return findTargetEnemyBy(getGameLayer()->_AkatsukiFlogArray, isTowerDected);
	}

	return false;
}

template <typename T>
typename std::enable_if<std::is_base_of<CharacterBase, T>::value, bool>::type
CharacterBase::findTargetEnemyBy(const vector<T *> &list, bool isTowerDected)
{
	float curDistance = 0;
	Vec2 sp;
	bool findSome = false;

	for (auto target : list)
	{
		if (getGroup() != target->getGroup() &&
			target->isNotKugutsu() &&
			target->_state != State::DEAD &&
			target->_isVisable && !target->_isInvincible)
		{
			// float gardZone
			// Zona jaga mengikuti kelompok Guardian itu sendiri
			bool found = getGroup() == Group::Akatsuki
							 ? target->getPositionX() >= 81 * 32
							 : target->getPositionX() <= 14 * 32;
			if (found)
			{
				findSome = true;
				if (target->isHurtingTower)
				{
					if (target->formName() == HeroEnum::Choji ||
						target->isTowerPriorityTargetLua())
					{
						_mainTarget = target;
						return true;
					}
					_mainTarget = target;
				}

				if (!isTowerDected)
				{
					_mainTarget = target;
				}
			}
		}
	}

	if (!isTowerDected)
		return findSome;
	else
		return false;
}

bool CharacterBase::checkBase()
{
	for (auto target : getGameLayer()->_CharacterArray)
	{
		if (target->_state == State::DEAD)
			continue;

		if (_group != target->_group)
		{
			if (isKonohaGroup())
			{
				if (target->getPositionX() <= 11 * 32)
				{
					_mainTarget = target;
					return true;
				}
			}
			else
			{
				if (target->getPositionX() >= 85 * 32)
				{
					_mainTarget = target;
					return true;
				}
			}
		}
	}

	auto &flogArray = isAkatsukiGroup()
						  ? getGameLayer()->_KonohaFlogArray
						  : getGameLayer()->_AkatsukiFlogArray;
	for (auto target : flogArray)
	{
		if (target->_state == State::DEAD)
			continue;

		if (_group != target->_group)
		{
			if (isKonohaGroup())
			{
				if (target->getPositionX() <= 11 * 32)
				{
					_mainTarget = target;
					return true;
				}
			}
			else
			{
				if (target->getPositionX() >= 85 * 32)
				{
					_mainTarget = target;
					return true;
				}
			}
		}
	}

	return false;
}

// [For AI] 血量充足后，使AI前进
void CharacterBase::stepOn()
{
	Vec2 moveDirection;

	if (isKonohaGroup())
		moveDirection = Vec2(1, 0).getNormalized();
	else
		moveDirection = Vec2(-1, 0).getNormalized();

	walk(moveDirection);
}

// [For AI] 使AI撤退，只有横向移动方向
bool CharacterBase::stepBack()
{
	if (_isControlled)
		return false;
	Vec2 moveDirection;

	if (isKonohaGroup())
		moveDirection = Vec2(-1, 0).getNormalized();
	else
		moveDirection = Vec2(1, 0).getNormalized();

	if (getPositionX() >= getGameLayer()->currentMap->getTileSize().width * 2 &&
		getPositionX() <= (getGameLayer()->currentMap->getMapSize().width - 2) * getGameLayer()->currentMap->getTileSize().width)
	{
		walk(moveDirection);
		return true;
	}
	else
	{
		return false;
	}
}

// [For AI] 使AI撤退
bool CharacterBase::stepBack2()
{
	if (_isControlled)
		return false;

	Vec2 moveDirection;
	setRand();
	int randomDirection = random(10);

	if (!_backY)
	{
		if (randomDirection > 5)
		{
			if (getPositionY() + 96 < getGameLayer()->currentMap->getTileSize().height * 5.5)
			{
				_diretionY = 1;
				_backY = getPositionY() + 96;
			}
			else
			{
				_diretionY = -1;
				_backY = getPositionY() - 96;
			}
		}
		else
		{
			if (getPositionY() - 96 > 16)
			{
				_diretionY = -1;
				_backY = getPositionY() - 96;
			}
			else
			{
				_diretionY = 1;
				_backY = getPositionY() + 96;
			}
		}
	}
	else
	{
		if (randomDirection > 5)
		{
			if (_diretionY == 1 && (getPositionY() >= _backY || getPositionY() > getGameLayer()->currentMap->getTileSize().height * 5))
			{
				_diretionY = -1;
				_backY = getPositionY() - 96;
			}
			else if (_diretionY == -1 && (getPositionY() <= _backY || getPositionY() < 16))
			{
				_diretionY = 1;
				_backY = getPositionY() + 96;
			}
		}
		else
		{
			if (_diretionY == 1 && getPositionY() <= getGameLayer()->currentMap->getTileSize().height * 5)
			{
				_diretionY = 1;
				_backY = getGameLayer()->currentMap->getTileSize().height * 5;
			}
			else if (getPositionY() > 16)
			{
				_diretionY = -1;
				_backY = 16;
			}
		}
	}

	if (isKonohaGroup() && getPositionX() >= getGameLayer()->currentMap->getTileSize().width * 2)
	{
		moveDirection = Vec2(-1, _diretionY);
		walk(moveDirection);
		return true;
	}
	else if (isAkatsukiGroup() && getPositionX() <= (getGameLayer()->currentMap->getMapSize().width - 2) * getGameLayer()->currentMap->getTileSize().width)
	{
		moveDirection = Vec2(1, _diretionY);
		walk(moveDirection);
		return true;
	}
	else
	{
		return false;
	}
}

// [For AI] 检查角色是否需要使用【拉面】回血，若血量低于界限，则返回true
bool CharacterBase::checkRetri()
{
	if (_isCanItem1 && getCoin() >= 50)
	{
		if (getGameLayer()->_isHardCoreGame)
		{
			if (battleCondiction >= 0)
			{
				if (!_isHealing)
				{
					if (getMaxHP() - getHP() >= 3000 + gearRecoverValue && getGearArray().size() > 1)
						setItem(Item1);
					else if (getHP() < 5000 && getGearArray().size() > 0)
						setItem(Item1);
					else if (getHP() < 1500)
						setItem(Item1);
				}
			}
			else
			{
				if (getMaxHP() - getHP() >= 3000 + gearRecoverValue && !_isHealing && getGearArray().size() > 0)
					setItem(Item1);
				else if (getHP() < 3000)
					setItem(Item1);
			}
		}
		else
		{
			if (getHP() < 1500 && isKonohaGroup())
				setItem(Item1);
			if (getHP() < 500 && isAkatsukiGroup())
				setItem(Item1);
		}
	}

	if (battleCondiction >= 0)
	{
		if (isKonohaGroup())
		{
			if (getPositionX() >= getGameLayer()->currentMap->getTileSize().width * 60)
				return false;
		}
		else
		{
			if (getPositionX() <= getGameLayer()->currentMap->getTileSize().width * 36)
				return false;
		}
	}

	if (getHP() < 1500 && !_isControlled)
		return true;
	return false;
}

bool CharacterBase::isAttackState()
{
	return _state == State::NATTACK || _state == State::SATTACK ||
		   _state == State::OATTACK || _state == State::O2ATTACK;
}

void CharacterBase::setControl(const string &arg)
{
	if (arg == "unlock")
		_controlUnlocked = true;
	else if (arg == "lock")
		_controlUnlocked = false;
	else
		CCLOG("setControl: '%s' tidak dikenal (unlock / lock)", arg.c_str());
}

// Semua pergantian / pemutusan action lewat sini, jadi kontrol otomatis terkunci lagi
void CharacterBase::stopAllActions()
{
	_controlUnlocked = false;
	Sprite::stopAllActions();

	if (_pendingSide != 0)
	{
		if (_state == State::NATTACK || _state == State::IDLE || _state == State::WALK)
			applySide(Vec2((float)_pendingSide, 0));
		_pendingSide = 0;
	}
}

void CharacterBase::updateControl()
{
	if (!_controlUnlocked || _state == State::DEAD)
		return;

	float dx = 0;
	auto gameLayer = getGameLayer();
	if (gameLayer->currentPlayer == this && !_isAI)
		dx = gameLayer->getHudLayer()->getJoyDirX();
	else if (_mainTarget && _mainTarget->getState() != State::DEAD)
		dx = _mainTarget->getPositionX() - getPositionX();

	if (dx != 0 && (dx < 0) != _isFlipped)
		applySide(Vec2(dx, 0));
}

// Dipanggil AI. Saat menyerang, arah hadap tidak boleh berubah.
void CharacterBase::changeSide(Vec2 sp)
{
	if (isPlayerOrCom() && isAttackState())
	{
		// nAttack masih boleh disambung skill: arah diterapkan saat action berganti
		if (_state == State::NATTACK && sp.x != 0)
			_pendingSide = sp.x > 0 ? 1 : -1;
		return;
	}
	applySide(sp);
}

void CharacterBase::applySide(Vec2 sp)
{
	if (sp.x > 0)
	{
		setFlipX(false);
		_isFlipped = false;
	}
	else
	{
		setFlipX(true);
		_isFlipped = true;
	}
	if (_healBuffEffect)
		_healBuffEffect->setFlipX(_isFlipped);

	if (formName() == HeroEnum::Itachi || formName() == HeroEnum::ImmortalSasuke)
	{
		for (auto mo : _monsterArray)
		{
			if (AiCompat::behaviorIs(mo->getName(), "ItachiSusano") || AiCompat::behaviorIs(getName(), "SasukeSusano"))
				mo->_isFlipped = _isFlipped;
			mo->setFlipX(_isFlipped);
		}
	}
}

void CharacterBase::changeGroup()
{
	if (isKonohaGroup())
		setGroup(Group::Akatsuki);
	else
		setGroup(Group::Konoha);

	if (_hpBar && isNotPlayer())
	{
		if (getGroup() != getGameLayer()->currentPlayer->getGroup())
		{
			_hpBar->changeBar("hp_bar_r.png");
		}
		else if (isCom())
		{
			_hpBar->changeBar("hp_bar_b.png");
		}
	}

	if (isPlayer())
	{
		changeGroupBy(getGameLayer()->_CharacterArray);
		changeGroupBy(getGameLayer()->_TowerArray);
		changeGroupBy(getGameLayer()->_AkatsukiFlogArray);
		changeGroupBy(getGameLayer()->_KonohaFlogArray);
	}
}

template <typename T>
typename std::enable_if<std::is_base_of<CharacterBase, T>::value, void>::type
CharacterBase::changeGroupBy(const vector<T *> &list)
{
	for (auto target : list)
	{
		if (target->_hpBar == nullptr)
			continue;
		if (_group != target->_group)
		{
			if (target->isFlog())
				target->_hpBar->changeBar("flog_bar_r.png");
			else
				target->_hpBar->changeBar("hp_bar_r.png");
		}
		else
		{
			if (target->isFlog())
				target->_hpBar->changeBar("flog_bar.png");
			else if (target->isTower())
				target->_hpBar->changeBar("hp_bar.png");
			else if (target->isNotPlayer())
				target->_hpBar->changeBar("hp_bar_b.png");
		}
	}
}

void CharacterBase::autoFlip(CharacterBase *attacker)
{
	if (_isFlipped == attacker->_isFlipped)
	{
		if (_isFlipped)
		{
			setFlipX(false);
			_isFlipped = false;
		}
		else
		{
			setFlipX(true);
			_isFlipped = true;
		}
	}
}

void CharacterBase::enableItem1(float dt)
{
	_isCanItem1 = true;
}

void CharacterBase::enableSkill1(float dt)
{
	_isCanSkill1 = true;
}

void CharacterBase::enableSkill2(float dt)
{
	_isCanSkill2 = true;
}

void CharacterBase::enableSkill3(float dt)
{
	_isCanSkill3 = true;
}

/**
 * Utilities
 */

void CharacterBase::increaseAllCkrs(uint32_t value, bool enableLv2, bool enableLv4)
{
	if (_level >= 2 && enableLv2)
	{
		uint32_t ckr = MIN(getCKR() + value, 45000);
		setCKR(ckr);

		if (ckr >= 15000)
			_isCanOugis1 = true;

		if (isPlayer())
			getGameLayer()->setCKRLose(false);
	}

	if (_level >= 4 && enableLv4)
	{
		uint32_t ckr2 = MIN(getCKR2() + value, 50000);
		setCKR2(ckr2);

		if (ckr2 >= 25000)
			_isCanOugis2 = true;

		if (isPlayer())
			getGameLayer()->setCKRLose(true);
	}
}

void CharacterBase::increaseHpAndUpdateUI(uint32_t value)
{
	setHPValue(MIN(getHP() + value, getMaxHP()));
}

void CharacterBase::updateHpBar()
{
	if (_hpBar)
		_hpBar->loseHP(getHpPercent());
}

uint32_t CharacterBase::skillCDValue(uint32_t cd, int skillIdx)
{
	if (isPlayer() && HudLayer::s_noCD[skillIdx - 1])
		return 0;
	if (!isPlayer() && (_modNoCD & (1 << (skillIdx - 1))))
		return 0;
	return cd;
}

uint32_t CharacterBase::applyHpLock(uint32_t var)
{
	const uint32_t locked = HudLayer::s_hpPreset;
	if (locked != 0 && HudLayer::s_hpLock && isPlayer() && var < locked)
		return locked;
	if (!isPlayer() && _modHpPreset != 0 && _modHpLock && _state != State::DEAD && var < _modHpPreset)
		return _modHpPreset;
	return var;
}

void CharacterBase::setContinue(const string &target)
{
	if (_level < 6)
		return; // belum level 6: XML yang sedang jalan diteruskan

	string s;
	for (char ch : target)
		if (ch != ' ' && ch != '\t')
			s += (char)tolower((unsigned char)ch);

	const int idx = luaAIParseXmlIndex(s.c_str());
	CCArray *arr = idx < 0 ? nullptr : luaAIXmlArray(this, idx);
	if (!arr || arr->count() == 0)
	{
		CCLOG("setContinue: aksi '%s' tidak ada untuk %s", target.c_str(), getName().c_str());
		return;
	}
	auto action = createAnimation(arr, 10, false, true);
	if (!action)
		return;

	auto it = _xmlSkillData.find(idx - 7);
	if (it != _xmlSkillData.end())
	{
		_attackType = it->second.type;
		_attackValue = it->second.value;
		_attackRangeX = it->second.rangeX;
		_attackRangeY = it->second.rangeY;
	}
	_justContinued = true;
	stopAllActions();
	runAction(action);
}

// "a, b,c" -> {"a","b","c"} (spasi di tepi dibuang, isian kosong dilewati)
static std::vector<string> splitRandomList(const string &arg)
{
	std::vector<string> items;
	size_t start = 0;
	while (start <= arg.size())
	{
		size_t end = arg.find(',', start);
		if (end == string::npos)
			end = arg.size();
		const string item = arg.substr(start, end - start);
		const auto first = item.find_first_not_of(" \t\r\n");
		if (first != string::npos)
			items.push_back(item.substr(first, item.find_last_not_of(" \t\r\n") - first + 1));
		start = end + 1;
	}
	return items;
}

static size_t randomIndex(size_t count)
{
	const size_t i = static_cast<size_t>(CCRANDOM_0_1() * count);
	return i < count ? i : count - 1; // CCRANDOM_0_1 bisa tepat 1.0
}

void CharacterBase::setRandomMon(const string &arg)
{
	const auto items = splitRandomList(arg);
	if (!items.empty())
		setMon(items[randomIndex(items.size())]);
}

void CharacterBase::setRandomBullet(const string &arg)
{
	const auto items = splitRandomList(arg);
	if (!items.empty())
		setBullet(items[randomIndex(items.size())]);
}

// "Nama,NomorSkill,Nama,NomorSkill,..."
void CharacterBase::setRandomSpawn(const string &arg)
{
	const auto items = splitRandomList(arg);
	if (items.empty() || items.size() % 2 != 0)
	{
		CCLOG("setRandomSpawn: '%s' harus berpasangan (contoh: Minato,01,Naruto,03)", arg.c_str());
		return;
	}
	const size_t i = randomIndex(items.size() / 2) * 2;
	setSpawn(items[i] + "," + items[i + 1]);
}

// File tanpa folder memakai folder file sebelumnya: "Audio/A/x.ogg,y.ogg"
void CharacterBase::setRandomSound(const string &arg)
{
	auto items = splitRandomList(arg);
	if (items.empty())
		return;
	string folder;
	for (auto &item : items)
	{
		const auto slash = item.find_last_of('/');
		if (slash != string::npos)
			folder = item.substr(0, slash + 1);
		else
			item = folder + item;
	}
	setSound(items[randomIndex(items.size())]);
}

static const float kAssistTime = 0.3f;
static const float kAssistHeight = 180.0f;

void CharacterBase::setSpawn(const string &arg)
{
	string name;
	int skillNo = 1;
	const auto comma = arg.find(',');
	for (char ch : arg.substr(0, comma))
		if (ch != ' ' && ch != '\t')
			name += ch;
	if (comma != string::npos)
		skillNo = atoi(arg.c_str() + comma + 1);
	if (name.empty() || skillNo < 1 || skillNo > 5 || !AiCompat::unitXmlExists(name))
	{
		CCLOG("setSpawn: '%s' salah atau XML tidak ada (contoh: Minato,01)", arg.c_str());
		return;
	}

	// muat gambar hero kalau bukan peserta pertandingan
	if (!getSpriteFrame(format("{}_Walk_01", name)))
	{
		auto path = format("Unit/Ninja/{}/{}.plist", name, name);
		if (!FileUtils::sharedFileUtils()->isFileExist(path.c_str()))
			return;
		LoadLayer::perloadCharIMG(name);
	}

	Hero *assist = Provider::create(name, Role::Summon, _group);
	if (!assist || !assist->_idleAction)
		return;
	CCArray *arrays[] = {assist->skill1Array, assist->skill2Array, assist->skill3Array, assist->skill4Array, assist->skill5Array};
	if (!arrays[skillNo - 1] || arrays[skillNo - 1]->count() == 0)
		return;

	if (_master)
	{
		assist->setMaster(this);
		assist->setSecMaster(_master);
	}
	else
		assist->setMaster(this);

	const float dir = _isFlipped ? -1.0f : 1.0f;
	assist->_assistLandPos = Vec2(getPositionX() + dir * 48.0f, _originY ? _originY : getPositionY());
	assist->_assistSkillNo = skillNo;
	assist->setFlipX(_isFlipped);
	assist->_isFlipped = _isFlipped;
	assist->setPosition(assist->_assistLandPos + Vec2(0, kAssistHeight));
	assist->_isInvincible = true; // kebal selama turun
	assist->setHPbar();
	if (assist->_hpBar)
		assist->_hpBar->setScale(0.0f);
	assist->setShadows();

	auto gl = getGameLayer();
	gl->_CharacterArray.push_back(assist);
	gl->addChild(assist, -assist->_assistLandPos.y);
	_monsterArray.push_back(assist); // ikut hilang kalau pemanggil mati

	assist->setSound("Audio/Effect/dash.ogg");
	assist->runAction(MoveTo::create(kAssistTime, assist->_assistLandPos));
	assist->schedule(schedule_selector(CharacterBase::assistTick), 0.05f);
}

void CharacterBase::assistTick(float dt)
{
	if (_state == State::DEAD)
	{
		unschedule(schedule_selector(CharacterBase::assistTick));
		return;
	}
	_assistTime += dt;

	if (_assistPhase == 0) // turun
	{
		if (_assistTime < kAssistTime)
			return;
		stopAllActions();
		setPosition(_assistLandPos);
		_isInvincible = false;
		_state = State::WALK; // supaya idle() benar-benar jalan
		idle();
		const ABType types[] = {SKILL1, SKILL2, SKILL3, OUGIS1, OUGIS2};
		attack(types[_assistSkillNo - 1]);
		_assistPhase = 1;
		_assistTime = 0.0f;
	}
	else if (_assistPhase == 1) // skill berjalan
	{
		if (_state == State::SATTACK || _state == State::OATTACK || _state == State::O2ATTACK)
		{
			_assistStarted = true;
			if (_assistTime > 20.0f)
				assistLeave();
		}
		else if (_assistStarted && _assistBuffUsed)
		{
			_assistPhase = 2; // jurus Buff: pakai AI sampai Buff habis
			_assistTime = 0.0f;
			doAI();
		}
		else if (_assistStarted || _assistTime > 1.0f)
			assistLeave();
	}
	else if (_assistTime > _assistBuffLimit)
		assistLeave();
}

void CharacterBase::assistLeave()
{
	unschedule(schedule_selector(CharacterBase::assistTick));
	unschedule(schedule_selector(CharacterBase::setAI));
	_isAI = false;
	_isInvincible = true;
	stopAllActions();
	auto self = static_cast<Hero *>(this);
	runAction(newSequence(MoveBy::create(kAssistTime, Vec2(0, kAssistHeight)),
						  CallFunc::create([self]() { self->dealloc(); })));
}
