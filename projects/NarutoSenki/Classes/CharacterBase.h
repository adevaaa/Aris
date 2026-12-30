#pragma once
#include <chrono>
#include <unordered_map>
#include "Core/Utils/Parser.hpp"
#include "Data/UnitData.h"
#include "Effect.h"
#include "GameLayer.h"
#include "HudLayer.h"
#include "MyUtils/KTools.h"
#include "Systems/BuffConfig.hpp"

enum class State : uint16_t
{
	DEAD,
	IDLE,
	WALK,
	NATTACK,
	SATTACK,	// Skills
	OATTACK,	// Ougi 1
	O2ATTACK,	// Ougi 2
	HURT,
	KNOCKDOWN,
	FLOAT,
	JUMP,
	AIRHURT,
	SPAWN		// memainkan <action name="Spawn">
};

class HPBar;
class Hero;
struct SummonDef;
struct lua_State;

// AI / aksi karakter dalam Lua (lua/class/AI/Shinobi/<NamaKarakter>.lua). Implementasi: Systems/LuaAI.hpp
class LuaAI
{
public:
	static void reload();
	static void forget(CharacterBase *self);
	static bool perform(Hero *hero);
	static bool changeAction(CharacterBase *self);
	static bool resumeAction(CharacterBase *self, float dt);
	static bool createClone(CharacterBase *self, int cloneTime, Hero *&out);
	static bool setActionResume(CharacterBase *self);
	// hook yang mengembalikan bool; true = fungsi Lua berjalan dan hasilnya ada di `out`
	static bool query(CharacterBase *self, const char *fn, bool hasArg, double arg, bool &out);
	static bool has(CharacterBase *self, const char *fn);	// modul Lua karakter ini punya fungsi fn
	static bool call(CharacterBase *self, const char *fn);	// jalankan fn(self); false bila tidak ada / error

private:
	static int moduleRef(lua_State *L, const std::string &name);
	static int unitRef(lua_State *L, CharacterBase *self);
	static bool callModule(CharacterBase *self, const char *fn, bool hasArg, double arg, CharacterBase **retChar,
						   bool *retBool = nullptr);
	static void ensureMeta(lua_State *L);
};

class CharacterBase : public Sprite
{
friend class CommandSystem;
friend class SummonSystem;
friend class SkillLock;
friend class BuffSystem;
friend class LuaAI;

using ActionMap = Map<ActionFlag, FiniteTimeAction *>;

public:
	CharacterBase();

	virtual void		setID(const string &name, Role role, Group group);
	virtual void		setHPbar();
	virtual void		changeHPbar();
	virtual void		setShadows();
	void				onEnter() override;
	void				attachMirrorShadow();
	void				deferAttachMirror(float);

	PPROP(string, _name, Name);
	PPROP(Role, _role, Role);
	PPROP(Group, _group, Group);
	VPROP(int, _charId, CharId);

	VPROP(State, _state, State);

	uint32_t			_deadNum;
	uint32_t			_flogNum;
	PROP_UInt(_killNum, KillNum);
	PROP_UInt(_coin, Coin);


	CharacterBase*			_slayer;
	CharacterBase*			_sticker;
	RefPtr<CharacterBase>	_mainTarget;

	bool				isHurtingTower;

	bool				_isFlipped;
	bool				_isHitOne;
	bool				_isCatchOne;
	bool				_isHealing;
	bool				_isVisable;

	// buff
	uint32_t			_healBuffValue;
	int					_cloneOffset = 32; // jarak spawn clone dari pemilik (px); setCloneOffset() di Lua, kembali 32 setelah setClone
	string				_groupBuffType; // attackType saat GroupHeal/GroupBuff dipasang (#EffectsBuff)
	uint32_t			_dehealBuffValue;
	uint32_t			_powerUPBuffValue;
	uint32_t			_skillUPBuffValue;
	uint32_t			_skillChangeBuffValue;


	Sprite*				_heartEffect;
	Effect*				_healBuffEffect;
	Effect*				_powerBuffEffect;
	Effect*				_skillBuffEffect;
	Sprite*				_dehealBuffEffect;
	Effect*				_healItemEffect;
	Effect*				_speedItemEffect;
	float				_buffStartTime;
	float				_debuffStartTime;
	VPROP(int, _knockLength, KnockLength);
	VPROP(bool, _knockDirection, KnockDirection);

	bool				_isAllAttackLocked;
	bool				_isOnlySkillLocked;
	bool				_isInvincible;
	bool				_isTaunt;
	// Armor : 霸体
	bool				_isArmored;
	bool				_isSuicide;

	bool				_isSticking;
	bool				_loadFailed = false; // data XML mon/bullet tidak ada: unit dibatalkan, bukan crash
	bool				_noLuaAI = false; // klon yang harus memakai AI C++
	bool				_isPausing;

	Vec2				_markPoint;
	Vec2				_startPoint; // NOTE: Only for Minano

	bool				_isAI;
	bool				_isControlled;

	PROP_Vector(vector<GearType>, _gearArray, GearArray);

	bool				enableDead	 = true;
	bool				enableReborn = true;
	int					changeCharId = -1; // NOTE: Support for random deathmatch mode

	int					rebornLabelTime;
	int					battleCondiction;
	// True is only has one tower, false otherwise
	bool				isBaseDanger;
	string				_aliasName; // nama alias AiCompat.lua saat dibuat lewat setMon/setBullet (kosong jika bukan alias)
	string				_luaTransformTarget; // tujuan transform dari AiCompat.lua (#Transform), kosong jika tidak ada

	// ---- Ai Summon (AiCompat.lua: #Clone), lihat Systems/SummonSystem.hpp ----
	// Definisi yang membuat unit ini (null jika bukan summon buatan Lua).
	const SummonDef*	_luaDef = nullptr;
	std::unordered_map<int, double> _luaSkillReadyAt; // CD "Attack = skillNN" untuk skill04 ke atas
	// Summon buatan Lua yang sedang hidup milik unit ini beserta definisinya.
	std::vector<std::pair<CharacterBase*, const SummonDef*>> _luaSummons;
	// Kunci skill dari lock / unlock / Skills = Lock. Indeks 1..5 = skill01..skill05.
	bool				_luaSkillLock[6] = {false, false, false, false, false, false};
	// Dipanggil tiap tik AI (Hero::setAI): menjalankan Attack = skillNN otomatis.
	void				luaSummonTick();
	// Menyembunyikan skill terkunci (#Clone/#Buff) dari AI: Begin menyimpan lalu mematikan flag siap-pakai,
	// End mengembalikannya. Begin mengembalikan true jika ada skill yang dikunci.
	bool				luaAiLockBegin(bool (&saved)[6]);
	void				luaAiLockEnd(const bool (&saved)[6]);
	// Hide dari #Buff: tombol skill disembunyikan. Indeks 1..5.
	bool				_luaSkillHide[6] = {false, false, false, false, false, false};

	// ---- Buff id bebas (AiCompat.lua: #Buff), lihat Systems/BuffSystem.hpp ----
	const BuffDef*		_luaBuff = nullptr;	// buff yang sedang aktif (null jika tidak ada)
	BuffSnapshot		_luaBuffSnap;		// nilai asli yang dipulihkan saat buff mati
	bool				_luaImmune = false;	// Imun: tidak terkena damage
	int					_luaArmored2 = -1;	// Armored2 (#Buff): -1 belum dicek, 0 tidak, 1 ya
	CCArray*			_luaXml = nullptr;	// XML karakter (dibaca saat buff pertama), dilepas di ~Hero
	void				luaBuffTimeout(float dt);
	void				luaBuffWait(float dt);
	// Pengganti pemanggilan langsung setActionResume() dari XML: memberi kesempatan #Buff menutup buff dulu.
	void				fireActionResume();

	// <action name="Spawn">: diputar saat masuk match / hidup kembali. Tanpa action itu -> idle().
	void				playSpawn();
	void				finishSpawn();
	CCArray*			spawnArray = nullptr;


	HPBar*				_hpBar;
	Sprite*				_shadow;
	bool				_mirrorAttached = false;
	float				_originY;
	float				_backY;
	float				_diretionY;

	int					lbAttackerId = -1;
	uint32_t			lostBloodValue;
	int					gearCKRValue;
	uint32_t			gearRecoverValue;

	// 忍び：Kakuzu ability
	uint32_t			hearts;
	// Gear02 ability
	bool				isAttackGainCKR;
	// 口寄せ：Bikyu ability
	// 忍び：Guardian & Naruto-Rikutou & Naruto-Sage ability
	bool				hasArmorBroken;
	// Gear ability
	bool				hasArmor;
	bool				isGearCD;

	bool				_isCanGear00;
	bool				_isCanGear03;
	bool				_isCanGear06;
	uint32_t			_gearBoostBase; // walk speed sebelum Gear00; 0 = tidak sedang boost

	VPROP(int,_walkSpeed,WalkSpeed);
	int					_originSpeed;

	PROP_UInt(_hp, HP);
	PROP_UInt(_maxHP, MaxHP);
	PROP_UInt(_ckr, CKR);
	PROP_UInt(_ckr2, CKR2);
	VPROP(int, _defense, DEF);
	VPROP(float, _exp, EXP);
	VPROP(uint32_t, _level, LV);
	VPROP(int, _height, Height);
	VPROP(int, _rebornTime, RebornTime);
	VPROP(Vec2, _spawnPoint, SpawnPoint);


	VPROP(CharacterBase*, _master, Master);
	VPROP(CharacterBase*, _controller, Controller);
	VPROP(CharacterBase*, _secmaster, SecMaster);

	PROP_REF(string,_attackType,AttackType);
	uint32_t		_attackValue;
	int				_attackRangeX;
	int				_attackRangeY;

	// int totalCombatPoint;
	int				enemyCombatPoint;
	int				friendCombatPoint;

	PROP_UInt(_nAttackValue,NAttackValue);
	PROP_REF(string,_nAttackType,NAttackType);
	int				_nAttackRangeX;
	int				_nAttackRangeY;

	PROP_UInt(_sAttackValue1,SAttackValue1);
	PROP_REF(string,_sAttackType1,SAttackType1);
	int				_sAttackRangeX1;
	int				_sAttackRangeY1;
	uint32_t		_sAttackCD1;
	bool			_sAttack1isDouble;
	int				_sAttackCombatPoint1;

	PROP_UInt(_sAttackValue2,SAttackValue2);
	PROP_REF(string,_sAttackType2,SAttackType2);
	int				_sAttackRangeX2;
	int				_sAttackRangeY2;
	uint32_t		_sAttackCD2;
	bool			_sAttack2isDouble;
	int				_sAttackCombatPoint2;

	PROP_UInt(_sAttackValue3,SAttackValue3);
	PROP_REF(string,_sAttackType3,SAttackType3);
	int				_sAttackRangeX3;
	int				_sAttackRangeY3;
	uint32_t		_sAttackCD3;
	bool			_sAttack3isDouble;
	int				_sAttackCombatPoint3;

	PROP_UInt(_sAttackValue4,SAttackValue4);
	PROP_REF(string,_sAttackType4,SAttackType4);
	int				_sAttackRangeX4;
	int				_sAttackRangeY4;
	uint32_t		_sAttackCD4;
	bool			_sAttack4isDouble;
	int				_sAttackCombatPoint4;

	PROP_UInt(_sAttackValue5,SAttackValue5);
	PROP_REF(string,_sAttackType5,SAttackType5);
	int				_sAttackRangeX5;
	int				_sAttackRangeY5;
	uint32_t		_sAttackCD5;
	int				_sAttackCombatPoint5;

	PROP_UInt(_spcAttackValue1,SpcAttackValue1);
	PROP_REF(string,_spcAttackType1,SpcAttack1Type);
	int				_spcAttackRangeX1;
	int				_spcAttackRangeY1;
	uint32_t		_spcAttackCD1;

	PROP_UInt(_spcAttackValue2,SpcAttackValue2);
	PROP_REF(string,_spcAttackType2,SpcAttack2Type);
	int				_spcAttackRangeX2;
	int				_spcAttackRangeY2;
	uint32_t		_spcAttackCD2;

	PROP_UInt(_spcAttackValue3,SpcAttackValue3);
	PROP_REF(string,_spcAttackType3,SpcAttack3Type);
	int				_spcAttackRangeX3;
	int				_spcAttackRangeY3;
	uint32_t		_spcAttackCD3;

	PROP_UInt(_tempAttackValue1,TempAttackValue1);


	PROP_REF(string, _effectType, EffectType);
	bool			_hurtFromLeft;
	bool			_hurtFromRight;

	vector<CCLabelBMFont *>	_damageArray;
	uint32_t				damageEffectCount;
	PROP_Vector(vector<CharacterBase *>, _monsterArray, MonsterArray);

	// movement
	PROP(Vec2, _velocity, Velocity);
	PROP(Vec2, _desiredPosition, DesiredPosition);

	// actions
	PPROP_PTR(FiniteTimeAction, _idleAction, IdleAction);
	PPROP_PTR(FiniteTimeAction, _nAttackAction, NAttackAction);
	PPROP_PTR(FiniteTimeAction, _walkAction, WalkAction);
	PPROP_PTR(FiniteTimeAction, _hurtAction, HurtAction);
	PPROP_PTR(FiniteTimeAction, _knockDownAction, KnockDownAction);
	PPROP_PTR(FiniteTimeAction, _airHurtAction, AirHurtAction);
	PPROP_PTR(FiniteTimeAction, _floatAction, FloatAction);
	PPROP_PTR(FiniteTimeAction, _deadAction, DeadAction); 

	PPROP_PTR(FiniteTimeAction, _skill1Action, Skill1Action);
	PPROP_PTR(FiniteTimeAction, _skill2Action, Skill2Action);
	PPROP_PTR(FiniteTimeAction, _skill3Action, Skill3Action);
	PPROP_PTR(FiniteTimeAction, _skill4Action, Skill4Action);
	PPROP_PTR(FiniteTimeAction, _skill5Action, Skill5Action);

	PPROP_PTR(FiniteTimeAction, _moveAction, MoveAction);
	PPROP_PTR(FiniteTimeAction, _floatUPAction, FloatUPAction);
	PPROP_PTR(FiniteTimeAction, _jumpUPAction, JumpUPAction);


	void				update(float dt);
	void				updateHpBarPosition(float dt);
	void				acceptAttack(Ref* object);

	float				getHpPercent();

	bool				checkHasMovement();

	void				idle();
	void				walk(Vec2 direction);
	void				attack(ABType type);
	void				sAttack(ABType type);
	void				nAttack();
	void				oAttack(ABType type);
	bool				hurt();
	bool				hardHurt(int delayTime, bool isHurtAction, bool isCatch, bool isStick, bool isStun);
	// bool				hardHurt(int delayTime, bool isHurtAction, HardHurtState state);
	void				absorb(Vec2 position, bool isImmediate);
	void				jump() {}; // No reference
	void				knockDown();
	virtual void		dead();
	void				floatUP(float floatHeight, bool isCancelSkill);
	void				airHurt();

	virtual void		doAI();


	virtual void		changeAction();
	void				changeAction2();
	void				changeGroup();
private:
	template <typename T>
	typename std::enable_if<std::is_base_of<CharacterBase, T>::value, void>::type
	changeGroupBy(const vector<T *> &list);
public:
	virtual void		resumeAction(float dt);
	void				doActionResume(); // setActionResume() milik Lua bila ada, selain itu versi C++
	void				resumeActionLua(float dt); // dipasang di scheduler; memakai resumeAction() Lua bila ada
	virtual void		setActionResume();
	void				setActionResume2();
	void				reCatched(float dt);

	void				setShadow(SpriteFrame *frame);
	void				enableShadow(Sprite *charN);
	void				disableShadow(Sprite *charN);

	void				setItem(ABType type);
	void				disableEffect();
	void				disableHpBar(float dt);

	void				disableShack();
	void				disableDebuff(float dt);

	void				enableSkill1(float dt);
	void				enableSkill2(float dt);
	void				enableSkill3(float dt);
	void				enableItem1(float dt);

	void				enableGear00(float dt);
	void				enableGear03(float dt);
	void				enableGear06(float dt);

	void				disableGear1(float dt);
	void				disableGear2(float dt);
	void				disableGear3(float dt);

	bool				setGear(GearType type);
	void				useGear(GearType type);

	void				setCoinDisplay(int num);
	void				removeCoinDisplay(Sprite *coinDisplay);
	void				addCoin(uint32_t num);
	void				minusCoin(uint32_t num);

	bool				_isCanSkill1;
	bool				_isCanSkill2;
	bool				_isCanSkill3;

	// Waktu (detik, steady clock) saat skill01..03 siap lagi; dicatat di sAttack(). Dipakai untuk menampilkan sisa
	// cooldown di tombol HUD ketika hero ini dikendalikan (Shintenshin) atau pengendali kembali ke tubuhnya.
	double				_skillReadyAt[3] = {0, 0, 0};
	static double		nowSeconds()
	{
		return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
	}
	// Sisa cooldown skill (1..3) dalam milidetik; 0 bila sudah siap.
	uint32_t			getSkillCooldownRemainMs(int skill)
	{
		const bool ready = skill == 1 ? _isCanSkill1 : skill == 2 ? _isCanSkill2 : _isCanSkill3;
		if (ready || skill < 1 || skill > 3)
			return 0;
		const double remain = _skillReadyAt[skill - 1] - nowSeconds();
		return remain > 0 ? (uint32_t)(remain * 1000) : 0;
	}
	bool				_isCanItem1;
	bool				_isCanOugis1;
	bool				_isCanOugis2;

	CCArray*			idleArray;
	CCArray*			walkArray;
	CCArray*			hurtArray;
	CCArray*			airHurtArray;
	CCArray*			knockDownArray;
	CCArray*			floatArray;
	CCArray*			deadArray;
	CCArray*			nattackArray;
	CCArray*			skill1Array;
	CCArray*			skill2Array;
	CCArray*			skill3Array;
	CCArray*			skill4Array;
	CCArray*			skill5Array;

	CCArray*			skillSPC1Array;
	CCArray*			skillSPC2Array;
	CCArray*			skillSPC3Array;
	CCArray*			skillSPC4Array;
	CCArray*			skillSPC5Array;
	// Action XML yang tidak punya array bernama: indeks 13,14 (skill06/07) dan 20.. (skill13..skill20).
	// Diisi Hero::setID, dipakai self:setAction(...) di LuaAI. Key = indeks action di XML.
	std::unordered_map<int, CCArray*> _xmlExtraArrays;
	// <data> aksi skill01..skill20, diisi Hero::setID, dipakai setContinue.
	struct XmlSkillData { string type; uint32_t value; int rangeX; int rangeY; };
	std::unordered_map<int, XmlSkillData> _xmlSkillData;

	// <e type="setContinue">skill06</e>: hanya lompat jika level >= 6
	void setContinue(const string &target);
	bool _justContinued = false;
	// <e type="setSpawn">Minato,01</e>
	void setSpawn(const string &arg);
	void setShake(const string &arg, bool shakeX, bool shakeY);
	// setDShake*: hanya jalan kalau AttackBox terakhir benar-benar kena lawan
	void setDShake(const string &arg, bool shakeX, bool shakeY);
	bool _boxHit = false;
	// pilih satu secara acak setiap event dijalankan
	void setRandomMon(const string &arg);
	void setRandomBullet(const string &arg);
	void setRandomSpawn(const string &arg);
	void setRandomSound(const string &arg);
	void assistTick(float dt);
	void assistLeave();
	int _assistPhase = 0;
	int _assistSkillNo = 1;
	float _assistTime = 0.0f;
	float _assistBuffLimit = 6.0f;
	bool _assistStarted = false;
	bool _assistBuffUsed = false; // skill assist memanggil setBuff (jenis apa pun)
	Vec2 _assistLandPos;
	// <e type="setZoomIn">20</e> / <e type="setZoomOut">20</e>
	void setZoomIn(int percent) { if (percent > 0) _zoomTarget += percent / 50.0f; }
	void setZoomOut(int percent) { if (percent > 0) _zoomTarget -= percent / 50.0f; }
	float _zoomTarget = 1.0f;


	virtual void		dealloc();
	virtual void		reborn(float dt);


	void				resumePauseStuff(float dt);

	void				lostBlood(float dt);
	void				removeLostBlood(float dt);

	virtual void		setAI(float dt);
	virtual void		setRestore2(float dt);


	// <p type="displaySize">n</p> pada Idle: tiap 1 angka = 10% (-1 = 0.9x)
	float				_displayScale = 1.0f;
	void				applyDisplaySize(CCArray *animationArray);
	// <e type="setDisplaySize">n</e> di frame: sementara, relatif terhadap ukuran saat ini
	float				_eventScale = 1.0f;
	void				setEventSize(float value);
	// <e type="setRotated">derajat</e>: searah jarum jam saat hadap kanan, dicerminkan saat flipX
	float				_eventRotation = 0.0f;
	void				setRotated(float degrees);
	float				_eventDegrees = 0.0f;
	// tiap frame: cerminkan ulang kalau unit berbalik saat masih miring
	void				visit() override;
	void				readData(CCArray* tmpData, string &attackType, uint32_t &attackValue, int &attackRangeX, int &attackRangeY, uint32_t &cooldown, int &combatPoint);
	FiniteTimeAction*	createAnimation(CCArray* ationArray, uint8_t fps, bool isLoop, bool isReturnToIdle);
	FiniteTimeAction*	createAnimation(CCArray* arr, const ActionConstant::AnimationInfo &info) { return createAnimation(arr, info.fps, info.isLoop, info.isReturnToIdle); }
	FiniteTimeAction*	createAnimIdle(CCArray* arr) { return createAnimation(arr, ActionConstant::Idle); }
	FiniteTimeAction*	createAnimKnockdown(CCArray* arr) { return createAnimation(arr, ActionConstant::Knockdown); }
	FiniteTimeAction*	createAnimRegular(CCArray* arr) { return createAnimation(arr, ActionConstant::Regular); }
	FiniteTimeAction*	createAnimSkill(CCArray* arr) { return createAnimation(arr, ActionConstant::Skill); }

	void				setSound(const string &file);
	void				setDSound(const string &file);
	void				setMove(int moveLength);
	void				setCharge(int moveLength);
	void				setChargeB(int moveLength);
	void				getCollider();
	void				getSticker(float dt);
	void				stopMove(float dt);
	void				stopJump(int stopTime);
	void				setCharFlip();
	void				setAttackBox(const string &effectType);
	inline void			setDamage(CharacterBase* attacker);
	void				setDamage(CharacterBase *attacker, const string &effectType, int attackValue, bool isFlipped);
	void				setDamgeDisplay(int value, const char* font);

	void				setSkillEffect(const string &type);
	// void				setItemEffect(const string &type);
	void				setDamgeEffect(const string &type);
	void				setMonAttack(int skillNum);
	void				setTransform();
	void				doLuaTransform(float dt);
	// Nama alias jika dibuat lewat alias AiCompat.lua, selain itu nama data (getName()).
	// nama master paling atas: dipakai sebagai folder XML Mon / Projectile / Trap
	string				rootName()
	{
		CharacterBase *r = this;
		for (int i = 0; i < 8 && r->_master && r->_master != r; ++i)
			r = r->_master;
		return r->getName();
	}
	string				aliasOrName() { return _aliasName.empty() ? getName() : _aliasName; }
	// Bentuk karakter menurut alias #Characters; dipakai untuk semua pengecekan perilaku per karakter.
	string				formName();
	void				setOugis();

	virtual Hero*		createClone(int cloneTime);
	void				setClone(int cloneTime);
	void				setMon(const string &monName);
	void				setMonPer(float dt);
	void				setBullet(const string &bulletName);
	void				setBulletGroup(float dt);
	Vec2				_bulletShift; // #Bullets SpawnSetX/Y, dipakai juga oleh setBulletGroup
	void				setTrap(const string &trapName);
	void				spawnTrap(const string &requestedTrap);

	void				removeAllClones();

	void				setBuff(int buffValue);
	void				setCommand(const string &cmd);
	void				setBuffEffect(const string &type);
	void				removeBuffEffect(const string &type);

	void				disableBuff(float dt);
	// hook buff: di-override oleh class karakter yang butuh efek tambahan
	virtual void		onHsBuffStart() {}
	virtual void		onSkillBuffEnd() {}
	// true = cBuff sudah ditangani class karakter
	virtual bool		onCBuff(float buffStayTime) { return false; }
	virtual bool		healsSelfOnBuff() { return false; }
	virtual bool		isTowerPriorityTarget() { return false; }
	// versi Lua bila ada, selain itu virtual C++ di atas
	bool				onCBuffLua(float buffStayTime);
	bool				healsSelfOnBuffLua();
	bool				isTowerPriorityTargetLua();
	void				healBuff(float dt);
	void				dehealBuff(float dt);

protected:
	void				removeClone(float dt);
	void				removeSelf(float dt);
	void				setJump(bool jumpDirection);

	Rect				setHalfBox();
	Rect				setHitBox();

	void				checkActionFinish(float dt);

	void				setRestore(float dt);


	bool				findEnemy(Role role, int searchRange, bool masterRange = false);
	bool				findEnemy2(Role role);
	bool				findTargetEnemy(Role role, bool isTowerDected);
	template <typename T>
	typename std::enable_if<std::is_base_of<CharacterBase, T>::value, bool>::type
	findEnemyBy(const vector<T *> &list, int searchRange, bool masterRange = false);
	template <typename T>
	typename std::enable_if<std::is_base_of<CharacterBase, T>::value, bool>::type
	findEnemy2By(const vector<T *> &list);
	template <typename T>
	typename std::enable_if<std::is_base_of<CharacterBase, T>::value, bool>::type
	findTargetEnemyBy(const vector<T *> &list, bool isTowerDected);
	bool				checkBase();

	bool				stepBack();
	bool				stepBack2();
	bool				checkRetri();
	void				stepOn();
	void				changeSide(Vec2 sp);
	void				applySide(Vec2 sp);

public:
	// <e type="setControl">unlock|lock</e>: arah hadap bisa diganti di tengah action
	void				setControl(const string &arg);
	void				stopAllActions();

private:
	void				updateControl();
	bool				isAttackState();
	bool				_controlUnlocked = false;
	int					_pendingSide = 0; // -1 kiri, 1 kanan; dari changeSide() saat nAttack

protected:

	inline void			autoFlip(CharacterBase* attacker);

	void				removeDamageDisplay();

public:
	bool hasTempAttackValue1() { return getTempAttackValue1() > 0; }
	// UI
	void updateHpBar();
	void updateDataByLVOnly();
	void lockSkill4Button() {
		if (isPlayer())
			getGameLayer()->getHudLayer()->skill4Button->setLock();
	}
	void unlockSkill4Button() {
		if (isPlayer())
			getGameLayer()->getHudLayer()->skill4Button->unLock();
	}
	void lockSkill5Button() {
		if (isPlayer())
			getGameLayer()->getHudLayer()->skill5Button->setLock();
	}
	void unlockSkill5Button() {
		if (isPlayer())
			getGameLayer()->getHudLayer()->skill5Button->unLock();
	}
	void lockOugisButtons() {
		if (isPlayer()) {
			getGameLayer()->getHudLayer()->skill4Button->setLock();
			getGameLayer()->getHudLayer()->skill5Button->setLock();
		}
	}
	void unlockOugisButtons() {
		if (isPlayer()) {
			getGameLayer()->getHudLayer()->skill4Button->unLock();
			getGameLayer()->getHudLayer()->skill5Button->unLock();
		}
	}
	// character extensions
	// Mod Menu: HP & tanpa cooldown
	uint32_t applyHpLock(uint32_t var);
	// Mod Menu per karakter; otomatis kembali normal tiap pertandingan baru
	bool _modAiOff = false;		   // AI Team / AI Enemy dimatikan
	uint32_t _modHpPreset = 0;	   // HP Team: nilai HP yang dikunci
	uint32_t _modHpOldMax = 0;	   // max HP asli
	int _modHpChoice = 0;		   // 0 = normal, -1 = GodMode, >0 = nilai HP
	bool _modHpLock = true;
	int getModTrueDmg(int idx);
	uint32_t _modTrueDmg = 0;	   // bit 0 = nAttack, 1-5 = Skill1-5 True Damage (Team/Enemy)
	int _lastTrueDmg = 0;	   // bonus True Damage dari serangan terakhir
	int _inheritTrueDmg = 0;   // bonus warisan dari pemilik (monster/bullet/trap)
	uint32_t _modNoCD = 0;		   // bit 0-8 = Skill1-5, Item1-4 tanpa cooldown
	uint32_t skillCDValue(uint32_t cd, int skillIdx);
	void setHPValue(uint32_t var, bool isUpdateHpBar = true) {
		setHP(applyHpLock(var));
		if (isUpdateHpBar)
			updateHpBar();
	}
	void setMaxHPValue(uint32_t var, bool isUpdateHpBar = true) {
		setMaxHP(var);
		if (isUpdateHpBar)
			updateHpBar();
	}
	void resetDefenseValue(int def) {
		if (_defense > 0 && _defense > def)
			_defense -= def;
		else
			_defense = 0;
	}
	bool isGuardian() { return _name == GuardianEnum::Juubi; }
	bool isNotGuardian() { return !isGuardian(); }
	// role extensions
	bool isCom() { return _role == Role::Com; }
	bool isPlayer() { return _role == Role::Player; }
	bool isPlayerOrCom() { return isPlayer() || isCom(); }
	bool isFlog() { return _role == Role::Flog; }
	bool isTower() { return _role == Role::Tower; }
	bool isBullet() { return _role == Role::Bullet; }
	bool isClone() { return _role == Role::Clone; }
	bool isKugutsu() { return _role == Role::Kugutsu; }
	bool isMon() { return _role == Role::Mon; }
	bool isSummon() { return _role == Role::Summon; }
	bool isNotCom() { return _role != Role::Com; }
	bool isNotPlayer() { return _role != Role::Player; }
	bool isNotFlog() { return _role != Role::Flog; }
	bool isNotTower() { return _role != Role::Tower; }
	bool isNotBullet() { return _role != Role::Bullet; }
	bool isNotClone() { return _role != Role::Clone; }
	bool isNotKugutsu() { return _role != Role::Kugutsu; }
	bool isNotMon() { return _role != Role::Mon; }
	bool isNotSummon() { return _role != Role::Summon; }
	// group extensions
	bool isKonohaGroup() { return _group == Group::Konoha; }
	bool isAkatsukiGroup() { return _group == Group::Akatsuki; }
	// monster extensions
	bool hasMonsterArrayAny() { return !_monsterArray.empty(); }
	void removeMon(CharacterBase *mo) {
		if (hasMonsterArrayAny())
			std::erase(_monsterArray, mo);
	}
	void removeAllMonAndCleanup(const string &name) {
		if (hasMonsterArrayAny()) {
			// iterasi salinan: std::erase di bawah mengubah _monsterArray
			const auto monsters = _monsterArray;
			for (auto mo : monsters)
			{
				if (mo->getName() == name)
				{
					std::erase(_monsterArray, mo);
					mo->removeFromParent();
				}
			}
		}
	}
	// State extensions

	// State is IDLE, WALK or NATTACK
	bool isFreeState() {
		return _state == State::IDLE || _state == State::WALK || _state == State::NATTACK;
	}
	// Action extensions
	bool hasAction(ActionFlag action) {
		return (_actionFlag & action) != ActionFlag::None;
	}
	// Utilities
	void increaseAllCkrs(uint32_t value, bool enableLv2 = true, bool enableLv4 = true);
	void increaseHpAndUpdateUI(uint32_t value);
	// HP dari item (Ramen) + efek hp_restore; dipakai pemilik dan summon ShareItem.
	void restoreHpByItem(uint32_t value);
	void applyGearSpeed();
	void applyGearSubstitution();
	void applySharedGear(GearType type);
protected:
	// find enemy extensions
	bool findHero(int searchRange, bool masterRange = false) { return findEnemy(Role::Hero, searchRange, masterRange); }
	bool findFlog(int searchRange, bool masterRange = false) { return findEnemy(Role::Flog, searchRange, masterRange); }
	bool findTower(int searchRange, bool masterRange = false) { return findEnemy(Role::Tower, searchRange, masterRange); }
	bool notFindHero(int searchRange, bool masterRange = false) { return !findEnemy(Role::Hero, searchRange, masterRange); }
	bool notFindFlog(int searchRange, bool masterRange = false) { return !findEnemy(Role::Flog, searchRange, masterRange); }
	bool notFindTower(int searchRange, bool masterRange = false) { return !findEnemy(Role::Tower, searchRange, masterRange); }
	bool findHeroHalf() { return findEnemy2(Role::Hero); }
	bool findFlogHalf() { return findEnemy2(Role::Flog); }
	bool findTowerHalf() { return findEnemy2(Role::Tower); }
	bool notFindHeroHalf() { return !findEnemy2(Role::Hero); }
	bool notFindFlogHalf() { return !findEnemy2(Role::Flog); }
	bool notFindTowerHalf() { return !findEnemy2(Role::Tower); }
	// AI extensions
	void tryBuyGear(GearType gear1, GearType gear2, GearType gear3) {
		if (getCoin() >= 500 && getGearArray().size() < 3 && !_isControlled && getGameLayer()->isGearEnabled(getGroup()))
		{
			// Beli gear pertama di daftar yang belum dimiliki (mis. sudah dibeli manual)
			for (auto gear : {gear1, gear2, gear3})
			{
				if (gear == GearType::None)
					continue;

				bool owned = false;
				for (auto g : getGearArray())
					owned = owned || g == gear;

				if (!owned)
				{
					setGear(gear); // koin belum cukup: dicoba lagi nanti
					return;
				}
			}
		}
	}
	void tryUseGear6() {
		if (_isCanGear06)
		{
			if ((_state == State::FLOAT ||
				 _state == State::AIRHURT ||
				 _state == State::HURT ||
				 _state == State::KNOCKDOWN) &&
				getHpPercent() < 0.5 && !_isArmored && !_isInvincible)
			{
				useGear(GearType::Gear06);
			}
		}
	}
	bool needBackToTowerToRestoreHP(bool isNeedBack = true) {
		if (checkRetri() && isNeedBack)
		{
			if (_mainTarget)
			{
				if (stepBack2())
				{
					if (_isCanGear00 && !_isArmored)
						useGear(GearType::Gear00);
					return true;
				}
			}
			else
			{
				if (_isCanGear00)
					useGear(GearType::Gear00);

				if (stepBack())
					return true;
			}
		}
		return false;
	}
	bool needBackToDefendTower(bool isNeedBack = true) {
		if (isBaseDanger && checkBase() && !_isControlled && isNeedBack)
		{
			bool needBack = false;
			if (isAkatsukiGroup())
			{
				if (getPositionX() < 85 * 32)
					needBack = true;
			}
			else
			{
				if (getPositionX() > 11 * 32)
					needBack = true;
			}

			if (needBack)
			{
				if (_isCanGear00)
					useGear(GearType::Gear00);

				if (stepBack2())
					return true;
			}
		}
		return false;
	}
	bool checkMove(float x = 32, float y = 32) {
		auto sp = getDistanceToTarget();
		if (abs(sp.x) > x || abs(sp.y) > y)
		{
			auto moveDirection = sp.getNormalized();
			walk(moveDirection);
			return true;
		}
		return false;
	}
	void checkHealingState() {
		if (_isHealing && getHpPercent() < 1)
		{
			if (isFreeState())
				idle();
		}
		else
		{
			if (_isCanGear00 && !_isArmored)
				useGear(GearType::Gear00);

			stepOn();
		}
	}
	Vec2 getDirByMoveTo(CharacterBase *target) {
		return (target->getPosition() - getPosition()).getNormalized();
	}
	Vec2 getDistanceToTarget() {
		return _mainTarget->_originY
			? Vec2(_mainTarget->getPositionX(), _mainTarget->_originY) - getPosition()
			: _mainTarget->getPosition() - getPosition();
	}
	Vec2 getDistanceToTargetAndIgnoreOriginY() {
		return _mainTarget->getPosition() - getPosition();
	}

/**
 * Callbacks
 */
protected:
	virtual bool onAcceptAttack(CharacterBase *attacker) { return true; }
	// Returns true will call CharacterBase::setDamage(attacker), false otherwise.
	virtual bool onHit(CharacterBase *attacker) { return true; }
	// Returns true will call CharacterBase::setDamage(attacker), false otherwise.
	virtual bool onBulletHit(CharacterBase *attacker) { return true; }

	virtual void onSetTrap(const string &trapType) { }

	void clearActionData() {
		_actionFlag = ActionFlag::None;
		_actionMap.clear();
	}

private:
	ActionFlag	_actionFlag;
	ActionMap	_actionMap;

	bool _affectedByTower;
};
