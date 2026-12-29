#pragma once
#include "ActionButton.h"
#include "JoyStick.h"

#define DESKTOP_UI_SCALE 0.8f
#define DESKTOP_UI_MASK_SCALE 0.8f + 0.04f

class Hero;
class MiniIcon : public Sprite
{
public:
	MiniIcon();
	~MiniIcon();

	bool init(const char *szImage, bool isNotification);

	PROP(int, _charId, CharId);

	void updateMap(Ref *sender);
	void updateState();
	void updatePosition(Vec2 location);

	static MiniIcon *create(const char *szImage, bool isNotification);

	Layer *_delegate = nullptr;
};

struct ReportData
{
	string slayer;
	string dead;
	int char1Id = 0;
	uint32_t num = 0;
	uint32_t kills = 0;

	bool isDisplay = false;
};

class CharacterBase;
class HudLayer : public Layer
{
public:
	HudLayer();

	Sprite *status_bar;
	Sprite *status_hpbar;
	Sprite *status_hpMark;
	ProgressTimer *status_expbar;

	ActionButton *nAttackButton;
	ActionButton *skill1Button;
	ActionButton *skill2Button;
	ActionButton *skill3Button;
	ActionButton *skill4Button;
	ActionButton *skill5Button;

	ActionButton *item1Button;
	PROP_PTR(ActionButton, item2Button, Item2Button);
	PROP_PTR(ActionButton, item3Button, Item3Button);
	PROP_PTR(ActionButton, item4Button, Item4Button);

	MenuItemSprite *gearMenuSprite;
	ActionButton *gear1Button;
	ActionButton *gear2Button;
	ActionButton *gear3Button;
	Sprite *reportSprite;
	Sprite *reportSPCSprite;

	int _buffCount = 0;

	CCLabelBMFont *hpLabel;
	CCLabelBMFont *expLabel;

	CCLabelBMFont *coinLabel;
	CCLabelBMFont *killLabel;
	CCLabelBMFont *deadLabel;

	CCLabelBMFont *KonoLabel;
	CCLabelBMFont *AkaLabel;

	CCLabelBMFont *gameClock;
	Menu *pauseNenu;
	Menu *gearMenu;

	Layer *miniLayer;
	JoyStick *_joyStick;

	Texture2D *texUI;
	SpriteBatchNode *uiBatch;

	void setHPLose(float percent);
	void setCKRLose(bool isCRK2);
	void setEXPLose();

	void initHeroInterface();
	void attackButtonClick(ABType type);
	void gearButtonClick(GearType type);
	void attackButtonRelease();
	void pauseButtonClick(Ref *sender);
	void gearButtonClick(Ref *sender);
	void setReport(const string &slayer, const string &dead, uint32_t killNum);
	void setReportCache();
	void setBuffDisplay(const char *buffName, float buffStayTime);
	void clearSPCReport();
	void clearBuffDisplay(Sprite *bs);

	void updateBuffDisplay(float dt);
	void updateBuffDisplay2(float dt);
	void stopSPCReport();
	void updateSPCReprot(float dt);
	void setTowerState(int charId);
	void playGameOpeningAnimation();

	CCLabelBMFont *bcdLabel1;
	CCLabelBMFont *bcdLabel2;

	void JoyStickRelease();
	void JoyStickUpdate(Vec2 direction);
	// arah kiri/kanan joystick yang sedang ditahan (0 = dilepas)
	float getJoyDirX() const { return _joyHeld ? _joyDirX : 0.0f; }
	Sprite *openingSprite;

	Sprite *createReport(const string &slayer, const string &dead, float &length);
	Sprite *createSPCReport(uint32_t killNum, int num);

	bool getSkillFinish();
	bool getOugisEnable(bool isCKR2);

	Layer *ougisLayer;
	void setOugis(const string &name, Group group);
	void removeOugis();

	bool _isAllButtonLocked;

	void addMapIcon(CharacterBase *guardian);

	void costCKR(uint32_t value, bool isCKR2);
	void setCoin(const char *value);
	// ---- Mode Menu (tombol Img/ModeMenu.png) ----
	// AI Mode: -1 = mati, selain itu = detik pemain tidak bermain sebelum AI mengambil alih (0 = langsung).
	static int s_aiDelay;
	// HP: 0 = mati, selain itu nilai HP yang dipilih di Mod Menu.
	static uint32_t s_hpPreset;
	// Cooldown: indeks 0-4 = skill01-05, 5-8 = item1-4. true = tanpa cooldown.
	static bool s_noCD[9];
	// True Damage: 0 = nAttack, 1-5 = Skill1-5 (pemain saja)
	static bool s_trueDmg[6];

	// Coins: setiap ditekan, coin pemain DITAMBAH sebesar amount (bukan di-set / di-reset).
	static void addCoins(uint32_t amount);
	static void applyHp(int choice); // 0 = matikan, -1 = GodMode, >0 = nilai HP
	static int s_hpChoice; // pilihan HP yang sedang menyala
	static bool s_hpLock;
	static uint32_t s_hpOldMax; // max HP sebelum fitur HP dinyalakan
	static void applyAIDelay(int delay);
	static void applyNoCD(int idx, bool on);

	// ---- Mod Menu: AI / Coins / HP / Cooldown untuk tim ----
	static vector<Hero *> modHeroes(bool enemy); // tanpa pemain, urutan sesuai pertandingan
	static void applyHeroHp(Hero *hero, int choice); // 0 = normal, -1 = GodMode, >0 = nilai HP
	void updateTeamNoCD();

	void onModeMenuClick(Ref *sender);
	void closeModeMenu();
	void updateAutoAI(float dt);
	void onPlayerInput();
	bool offCoin(const char *value);

	bool init();

	void updateGears();
	void initGearButton(const string &charName);

	void initSkillButtons();
	void setSkillButtons(bool isVisable);
	void updateSkillButtons();
	// Tombol skill01..03 menampilkan sisa cooldown asli milik currentPlayer (bukan cooldown tombol sebelumnya).
	void syncSkillCooldowns();
	void updateSpecialSkillButtons();
	// Tombol HUD memakai SpriteBatchNode bertekstur UI.png; sprite dengan tekstur lain (PNG lepas di Aris/UI) tidak
	// bisa tinggal di dalamnya (tampil sebagai potongan UI.png). Dua fungsi ini memindahkan tombol ke layer jika perlu.
	void addUIButton(ActionButton *button);
	void setButtonFrame(ActionButton *button, SpriteFrame *frame);
	void resetSkillButtons();

	CREATE_FUNC(HudLayer);

	// papan skor (ketuk angka skor tim)
	void onScoreBoardClick();
	void closeScoreBoard();

private:
	void onEnter();
	void onExit();

	bool _isInitPlayerHud = false;
	Layer *_modeMenuLayer = nullptr;
	Layer *_scoreBoardLayer = nullptr;
	float _idleTime = 0;
	bool _joyHeld = false;
	float _joyDirX = 0;
	bool _atkHeld = false;
	bool _autoAIOn = false;
	void disableAutoAI();
	vector<ReportData> _reportListArray;
	vector<MiniIcon *> _towerIconArray;
};
