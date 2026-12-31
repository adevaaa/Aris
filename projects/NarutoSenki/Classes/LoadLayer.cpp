#include "LoadLayer.h"
#include "CrashHandler.h"
#include "GameMode/GameModeImpl.h"
#include "Systems/AiCompat.hpp"
#include "CharacterBase.h"

LoadLayer::LoadLayer()
{
	loadNum = 0;
	_hudLayer = nullptr;
	_bgLayer = nullptr;
	_hudLayer = nullptr;
	_isHardCoreMode = true;
	_enableGear = true;
}

bool LoadLayer::init()
{
	if (!Layer::init())
		return false;

	// Baca ulang AiCompat.lua (dari NarutoAris.zip) tiap pertandingan dimulai (belum ada unit hidup di titik ini).
	AiCompat::reload();
	// lua/class/AI/Shinobi/<Nama>.lua dimuat ulang bersama konfigurasi
	LuaAI::reload();
	// PNG lepas di {UI,Select,Result,Report,Record,Ougis} (di dalam NarutoAris.zip) dibaca ulang.
	SpriteFrameCache::sharedSpriteFrameCache()->purgeLooseFrames();

	// produce the menu_bar
	Sprite *menu_bar_b = Sprite::create("menu_bar2.png");
	menu_bar_b->setAnchorPoint(Vec2(0, 0));
	FULL_SCREEN_SPRITE(menu_bar_b);
	addChild(menu_bar_b, 2);

	Sprite *menu_bar_t = Sprite::create("menu_bar3.png");
	menu_bar_t->setAnchorPoint(Vec2(0, 0));
	menu_bar_t->setPosition(Vec2(0, winSize.height - menu_bar_t->getContentSize().height));
	FULL_SCREEN_SPRITE(menu_bar_t);
	addChild(menu_bar_t, 2);

	Sprite *loading_title = Sprite::createWithSpriteFrameName("loading_title.png");
	loading_title->setAnchorPoint(Vec2(0, 0));
	loading_title->setPosition(Vec2((winSize.width - loading_title->getContentSize().width) / 2, winSize.height - loading_title->getContentSize().height - 2));
	addChild(loading_title, 3);

	// produce the cloud
	Sprite *cloud_left = Sprite::createWithSpriteFrameName("cloud.png");
	cloud_left->setPosition(Vec2(0, winSize.height - (cloud_left->getContentSize().height + 15)));
	cloud_left->setFlipX(true);
	cloud_left->setAnchorPoint(Vec2(0, 0));
	addChild(cloud_left, 1);

	auto cmv1 = MoveBy::create(1, Vec2(-15, 0));
	auto cseq1 = RepeatForever::create(newSequence(cmv1, cmv1->reverse()));
	cloud_left->runAction(cseq1);

	Sprite *cloud_right = Sprite::createWithSpriteFrameName("cloud.png");
	cloud_right->setPosition(Vec2(winSize.width - cloud_right->getContentSize().width,
								  winSize.height - (cloud_right->getContentSize().height + 15)));
	cloud_right->setAnchorPoint(Vec2(0, 0));
	addChild(cloud_right, 1);

	auto cmv2 = MoveBy::create(1, Vec2(15, 0));
	auto cseq2 = RepeatForever::create(newSequence(cmv2, cmv2->reverse()));
	cloud_right->runAction(cseq2);

	const auto &gd = getGameModeHandler()->getGameData();
	_enableGear = gd.enableGear;
	_isHardCoreMode = gd.isHardCore;

	return true;
}

void LoadLayer::preloadIMG()
{
	auto herosDataVector = getGameModeHandler()->getHerosArray();
	int allyCount = 0;
	int enemyCount = 0;
	for (const auto &data : herosDataVector)
	{
		auto name = data.name;
		if (std::find(loadVector.begin(), loadVector.end(), name) == loadVector.end())
		{
			perloadCharIMG(name.c_str());
			loadVector.push_back(name);
		}

		// entri pertama = pemain; yang satu grup dengannya = tim sendiri
		const bool isEnemy = data.group != herosDataVector[0].group;
		int &slot = isEnemy ? enemyCount : allyCount;
		if (slot < 4)
			setLoadingAnimation(name.c_str(), slot++, isEnemy);
	}

	if (_isHardCoreMode)
	{
		addSprites(kGuardian_Juubi);
		KTools::prepareFileOGG(GuardianEnum::Juubi);
	}
	addSprites(kFlog_Kotetsu);
	addSprites(kFlog_FemalePain);

	addSprites(kFlog_Izumo);
	addSprites(kFlog_Kakashi);

	addSprites(kFlog_Pain);
	addSprites(kFlog_Obito);

	KTools::prepareFileOGG("Effect");
	KTools::prepareFileOGG("Ougis");

	setRand();
	int num = rand() % 3 + 1;
	Sprite *tips = Sprite::createWithSpriteFrameName(format("tip{}.png", num).c_str());
	tips->setPosition(Vec2(winSize.width / 2, winSize.height / 2 + 15));
	addChild(tips);

	Sprite *loading = Sprite::createWithSpriteFrameName("loading_font.png");
	loading->setPosition(Vec2(winSize.width / 2, 45));
	auto fade = FadeOut::create(1.0f);
	auto fadeseq = RepeatForever::create(newSequence(fade, fade->reverse()));
	addChild(loading);
	loading->runAction(fadeseq);

	scheduleOnce(schedule_selector(LoadLayer::playBGM), 1.0f);
	scheduleOnce(schedule_selector(LoadLayer::onLoadFinish), 3.0f);
}

// Plist skill tambahan milik karakter: <Nama>_Skill2.plist, <Nama>_Skill3.plist, <Nama>_Skill4.plist, ...
// Tidak ada batas jumlah: nomor dicari berurutan mulai dari 2 sampai ada nomor yang tidak ditemukan.
static vector<string> collectExtraSkillPlists(const string &name)
{
	vector<string> result;
	auto fileUtils = FileUtils::sharedFileUtils();
	for (int i = 2; i < 1000; ++i)
	{
		auto path = format("Unit/Ninja/{}/{}_Skill{}.plist", name, name, i);
		if (!fileUtils->isFileExist(path.c_str()))
			break;
		result.push_back(path);
	}
	return result;
}

// Muat satu bentuk karakter (mis. Guy8Gates): plist utama, _Skill.plist, _Skill2+.plist, dan audio.
static void preloadFormAssets(const string &form)
{
	auto fileUtils = FileUtils::sharedFileUtils();
	auto main = format("Unit/Ninja/{}/{}.plist", form, form);
	auto skill = format("Unit/Ninja/{}/{}_Skill.plist", form, form);
	if (fileUtils->isFileExist(main.c_str()))
		addSprites(main);
	if (fileUtils->isFileExist(skill.c_str()))
		addSprites(skill);
	for (const auto &extra : collectExtraSkillPlists(form))
		addSprites(extra);
	KTools::prepareFileOGG(form);
}

static void unloadFormAssets(const string &form)
{
	auto fileUtils = FileUtils::sharedFileUtils();
	auto main = format("Unit/Ninja/{}/{}.plist", form, form);
	auto skill = format("Unit/Ninja/{}/{}_Skill.plist", form, form);
	if (fileUtils->isFileExist(main.c_str()))
		removeSprites(main);
	if (fileUtils->isFileExist(skill.c_str()))
		removeSprites(skill);
	for (const auto &extra : collectExtraSkillPlists(form))
		removeSprites(extra);
	KTools::prepareFileOGG(form, true);
}

// Karakter alias ("Zetsu = Kankuro") memakai kelas AI karakter asal, dan kelas itu membuat summon bawaannya sendiri
// (Kankuro -> Karasu/Sanshouuo/Saso, Chiyo -> Parents, dst). perloadCharIMG hanya memuat plist summon itu untuk nama
// aslinya, sehingga untuk alias frame-nya tidak ada di cache dan pembuatan summon crash. Daftar ini melengkapinya.
// Unit #Clone yang datanya meminjam AI ("WhiteZetsu = Karasu") ikut terbantu karena memakai plist yang sama.
static void forEachAiSummonPlist(const string &ai, const std::function<void(const string &)> &fn)
{
	struct Item
	{
		const char *ai;
		const char *kind;
		const char *unit;
	};
	static const Item kItems[] = {
		{"Kankuro", "kugutsu", "Karasu"},	  {"Kankuro", "kugutsu", "Sanshouuo"},	  {"Kankuro", "kugutsu", "Saso"},
		{"Chiyo", "kugutsu", "Parents"},	  {"Kakuzu", "kugutsu", "MaskRaiton"},	  {"Kakuzu", "kugutsu", "MaskFuton"},
		{"Kakuzu", "kugutsu", "MaskKaton"},	  {"Tsunade", "kuchiyose", "Slug"},		  {"Kakashi", "kuchiyose", "DogWall"},
		{"Deidara", "kuchiyose", "Centipede"}, {"Kiba", "kuchiyose", "Akamaru"},	  {"Naruto", "kuchiyose", "Kurama"},
		{"RikudoNaruto", "kuchiyose", "Kurama"},
		{"Naruto", "ninja", "RikudoNaruto"},  {"Naruto", "ninja", "SageNaruto"},	  {"Jiraiya", "ninja", "SageJiraiya"},
		{"Sasuke", "ninja", "ImmortalSasuke"}, {"Lee", "ninja", "RockLee"}};
	auto fileUtils = FileUtils::sharedFileUtils();
	for (const auto &it : kItems)
	{
		if (ai != it.ai)
			continue;
		const string path = AiCompat::plistPath(it.kind, it.unit);
		if (!path.empty() && fileUtils->isFileExist(path.c_str()))
			fn(path);
	}
}

// AiCompat.lua (#Load/UnloadChar): plist tambahan milik karakter `name`
// (ninja, skill, skill2.., kuchiyose, kugutsu, guardian).
static void loadConfiguredPlists(const string &name)
{
	auto fileUtils = FileUtils::sharedFileUtils();
	for (const auto &entry : AiCompat::plistConfig(name))
	{
		auto path = AiCompat::plistPath(entry.first, entry.second);
		if (path.empty() || !fileUtils->isFileExist(path.c_str()))
		{
			CCLOG("[LoadLayer] %s: plist %s (%s) tidak ditemukan", name.c_str(), entry.second.c_str(), entry.first.c_str());
			continue;
		}
		addSprites(path);
		if (entry.first == "ninja")
			KTools::prepareFileOGG(entry.second);
	}
}

static void unloadConfiguredPlists(const string &name)
{
	auto fileUtils = FileUtils::sharedFileUtils();
	for (const auto &entry : AiCompat::plistConfig(name))
	{
		auto path = AiCompat::plistPath(entry.first, entry.second);
		if (path.empty() || !fileUtils->isFileExist(path.c_str()))
			continue;
		removeSprites(path);
		if (entry.first == "ninja")
			KTools::prepareFileOGG(entry.second, true);
	}
}

void LoadLayer::perloadCharIMG(const string &name)
{
	Texture2D::PVRImagesHavePremultipliedAlpha(true);

	auto path = format("Unit/Ninja/{}/{}_Skill.plist", name, name);
	if (FileUtils::sharedFileUtils()->isFileExist(path.c_str()))
		addSprites(path);
	// else
	// CCLOG("Not found file %s", path);

	// _Skill2.plist, _Skill3.plist, ... (opsional, tak terbatas)
	for (const auto &extra : collectExtraSkillPlists(name))
	{
		addSprites(extra);
	}

	KTools::prepareFileOGG(name);

	path = format("Unit/Ninja/{}/{}.plist", name, name);
	addSprites(path);
	// Add extra sprites
	if (name == HeroEnum::Jiraiya)
	{
		addSprites(mk_ninja_plist("SageJiraiya"));
		KTools::prepareFileOGG(HeroEnum::SageJiraiya);
	}
	else if (name == HeroEnum::Kankuro)
	{
		addSprites(mk_kugutsu_plist("Karasu"));
		addSprites(mk_kugutsu_plist("Sanshouuo"));
		addSprites(mk_kugutsu_plist("Saso"));
	}
	else if (name == HeroEnum::Chiyo)
	{
		addSprites(mk_kugutsu_plist("Parents"));
	}
	else if (name == HeroEnum::Kakuzu)
	{
		addSprites(mk_kugutsu_plist("MaskRaiton"));
		addSprites(mk_kugutsu_plist("MaskFuton"));
		addSprites(mk_kugutsu_plist("MaskKaton"));
	}
	else if (name == HeroEnum::Naruto)
	{
		addSprites(mk_ninja_plist("RikudoNaruto"));
		addSprites(mk_ninja_plist("SageNaruto"));
		addSprites(mk_kuchiyose_plist("Kurama"));
		KTools::prepareFileOGG(HeroEnum::SageNaruto);
		KTools::prepareFileOGG(HeroEnum::RikudoNaruto);
	}
	else if (name == HeroEnum::Lee)
	{
		addSprites(mk_ninja_plist("RockLee"));
	}
	else if (name == HeroEnum::Tsunade)
	{
		addSprites(mk_kuchiyose_plist("Slug"));
	}
	else if (name == HeroEnum::Kakashi)
	{
		addSprites(mk_kuchiyose_plist("DogWall"));
	}
	else if (name == HeroEnum::Deidara)
	{
		addSprites(mk_kuchiyose_plist("Centipede"));
	}
	else if (name == HeroEnum::Pain)
	{
		addSprites(mk_ninja_plist("AnimalPath"));
		addSprites(mk_ninja_plist("AsuraPath"));
		addSprites(mk_ninja_plist("NarakaPath"));
		// addSprites(mk_ninja_plist("HumanPath"));
		// addSprites(mk_ninja_plist("PertaPath"));
		addSprites(mk_ninja_plist("Nagato"));
		KTools::prepareFileOGG(HeroEnum::Nagato);
	}
	else if (name == HeroEnum::Sasuke)
	{
		addSprites(mk_ninja_plist("ImmortalSasuke"));
		KTools::prepareFileOGG(HeroEnum::ImmortalSasuke);
	}
	else if (name == HeroEnum::Kiba)
	{
		addSprites(mk_kuchiyose_plist("Akamaru"));
	}

	// Alias ("Zetsu = Kankuro"): plist summon bawaan kelas AI-nya (lihat forEachAiSummonPlist)
	{
		const string aiName = AiCompat::resolveChar(name);
		if (aiName != name)
			forEachAiSummonPlist(aiName, [](const string &path)
								 { addSprites(path); });
	}

	// AiCompat.lua: #Load/UnloadChar dan bentuk tujuan #Transform
	loadConfiguredPlists(name);
	for (const auto &form : AiCompat::transformForward(name))
	{
		preloadFormAssets(form);
		loadConfiguredPlists(form);
	}
}

void LoadLayer::unloadCharIMG(CharacterBase *c)
{
	if (c == nullptr || c->isClone() || c->isSummon() || c->isKugutsu() || c->isGuardian())
	{
		return;
	}

	auto name = c->getName();
	auto path = format("Unit/Ninja/{}/{}.plist", name, name);
	removeSprites(path);

	for (const auto &extra : collectExtraSkillPlists(name))
	{
		removeSprites(extra);
	}

	if (c->isPlayerOrCom())
	{
		KTools::prepareFileOGG(name, true);
	}

	if (name == HeroEnum::Jiraiya)
	{
		removeSprites(mk_ninja_plist("SageJiraiya"));
		KTools::prepareFileOGG(HeroEnum::SageJiraiya, true);
	}
	else if (name == HeroEnum::Kankuro)
	{
		removeSprites(mk_kugutsu_plist("Karasu"));
		removeSprites(mk_kugutsu_plist("Sanshouuo"));
		removeSprites(mk_kugutsu_plist("Saso"));
	}
	else if (name == HeroEnum::Kakuzu)
	{
		removeSprites(mk_kugutsu_plist("MaskFuton"));
		removeSprites(mk_kugutsu_plist("MaskRaiton"));
		removeSprites(mk_kugutsu_plist("MaskKaton"));
	}
	else if (name == HeroEnum::Naruto)
	{
		removeSprites(mk_ninja_plist("SageNaruto"));
		removeSprites(mk_ninja_plist("RikudoNaruto"));
		KTools::prepareFileOGG(HeroEnum::SageNaruto, true);
		KTools::prepareFileOGG(HeroEnum::RikudoNaruto, true);
	}
	else if (name == HeroEnum::RockLee)
	{
		removeSprites(mk_ninja_plist("Lee"));
	}
	else if (name == HeroEnum::Lee)
	{
		removeSprites(mk_ninja_plist("RockLee"));
	}
	else if (name == HeroEnum::Sasuke)
	{
		KTools::prepareFileOGG(HeroEnum::ImmortalSasuke, true);
		removeSprites(mk_ninja_plist("ImmortalSasuke"));
	}
	else if (name == HeroEnum::Pain)
	{
		KTools::prepareFileOGG(HeroEnum::Nagato, true);
		removeSprites(mk_ninja_plist("AnimalPath"));
		removeSprites(mk_ninja_plist("AsuraPath"));
		removeSprites(mk_ninja_plist("NarakaPath"));
		// addSprites(mk_ninja_plist("HumanPath"));
		// addSprites(mk_ninja_plist("PertaPath"));
		removeSprites(mk_ninja_plist("Nagato"));
	}
	else if (name == HeroEnum::Nagato)
	{
		removeSprites(mk_ninja_plist("AnimalPath"));
		removeSprites(mk_ninja_plist("AsuraPath"));
		removeSprites(mk_ninja_plist("NarakaPath"));
	}

	// Alias: lepas plist summon bawaan kelas AI-nya (dimuat di perloadCharIMG)
	{
		const string aiName = AiCompat::resolveChar(name);
		if (aiName != name)
			forEachAiSummonPlist(aiName, [](const string &path)
								 { removeSprites(path); });
	}

	// AiCompat.lua: #Load/UnloadChar, plus bentuk asal/tujuan #Transform (mis. Guy <-> Guy8Gates)
	unloadConfiguredPlists(name);
	for (const auto &form : AiCompat::transformGroup(name))
	{
		unloadFormAssets(form);
		unloadConfiguredPlists(form);
	}
}

void LoadLayer::unloadAllCharsIMG(const vector<Hero *> &players)
{
	vector<string> unloadVector(players.size());
	for (auto player : players)
	{
		auto name = player->getName();
		if (std::find(unloadVector.begin(), unloadVector.end(), name) == unloadVector.end())
		{
			unloadCharIMG(player);
			unloadVector.push_back(name);
		}
	}
}

void LoadLayer::setLoadingAnimation(const char *player, int slot, bool isEnemy)
{
	// Kalau frame {Hero}_Walk_01 tidak ada, sprite bernilai null dan game crash: catat hero-nya di log.
	CrashContextScope crashScope;
	setCrashContext("LoadLayer::setLoadingAnimation hero='%s' slot=%d frame='%s_Walk_01'", player, slot, player);

	auto loadingAvator = Sprite::createWithSpriteFrameName(format("{}_Walk_01", player).c_str());
	// musuh di kiri menghadap kanan, tim sendiri di kanan menghadap kiri
	const float textHalf = Sprite::createWithSpriteFrameName("loading_font.png")->getContentSize().width / 2;
	const float offset = textHalf + 24 + slot * 24;
	loadingAvator->setFlipX(!isEnemy);
	loadingAvator->setAnchorPoint(Vec2(0.5f, 0));
	loadingAvator->setPosition(Vec2(winSize.width / 2 + (isEnemy ? -offset : offset), 30));

	// Jumlah frame jalan: #WalkLoading di AiCompat.lua; bila tidak ditulis, dihitung dari atlas (<Nama>_Walk_01, _02, ...)
	ssize_t available = 0;
	while (getSpriteFrame("{}_Walk_{:02d}", player, available + 1))
		available++;

	ssize_t frameCount = AiCompat::walkLoadingFrames(player);
	if (frameCount <= 0 || frameCount > available)
		frameCount = available;
	if (frameCount < 1)
		frameCount = 1;

	Vector<SpriteFrame *> animeFrames(frameCount);
	for (int i = 1; i <= frameCount; i++)
	{
		auto frame = getSpriteFrame("{}_Walk_{:02d}", player, i);
		animeFrames.pushBack(frame);
	}

	auto tempAnimation = Animation::createWithSpriteFrames(animeFrames, 1.0f / 10.0f);
	auto tempAction = Animate::create(tempAnimation);
	auto animAction = RepeatForever::create(tempAction);

	addChild(loadingAvator, 4); // di depan awan dan bar bawah
	loadingAvator->runAction(animAction);
}

void LoadLayer::playBGM(float dt)
{
	SimpleAudioEngine::sharedEngine()->playBackgroundMusic(LOADING_MUSIC, false);
}

void LoadLayer::preloadAudio()
{
	auto bg_src = _enableGear ? "blue_bg.png" : "red_bg.png";
	Sprite *bgSprite = Sprite::create(bg_src);

	FULL_SCREEN_SPRITE(bgSprite);
	bgSprite->setAnchorPoint(Vec2(0, 0));
	bgSprite->setPosition(Vec2(0, 0));
	addChild(bgSprite, -5);

	preloadIMG();
}

void LoadLayer::onLoadFinish(float dt)
{
	Scene *gameScene = Scene::create();

	_hudLayer = HudLayer::create();

	_gameLayer = GameLayer::create();
	_gameLayer->setHudLayer(_hudLayer);
	_gameLayer->setTotalKills(0);
	_gameLayer->setTotalTime(0);
	_gameLayer->initHeros();

	_bgLayer = BGLayer::create();
	_bgLayer->initBg(_gameLayer->mapId);

	_hudLayer->initHeroInterface();
	_gameLayer->invokeAllCallbacks();

	gameScene->addChild(_bgLayer, kBgOrder);
	gameScene->addChild(_gameLayer, kGameLayerOrder);
	gameScene->addChild(_hudLayer, kHudLayerOrder);

	Director::sharedDirector()->replaceScene(TransitionFade::create(0.5f, gameScene));
}
