#include "KTools.h"
#include <set>
#include "MyUtils/CMD5Checksum.h"
#include "Systems/HeroRoster.hpp"
#include <set>
#include "Utils/Cocos2dxHelper.hpp"
#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
#include "../../../cocos2dx/platform/android/jni/JniHelper.h"
#endif

// Kotak pesan error tanpa tombol OK, hilang sendiri setelah 1 detik.
// Kotak lama diganti yang baru supaya tidak menumpuk.
static void showErrorToast(const string &title, const string &message)
{
	CCLOG("%s: %s", title.c_str(), message.c_str());
	auto scene = Director::sharedDirector()->getRunningScene();
	if (!scene)
		return;

	static const int kToastTag = 0x7E5701;
	scene->removeChildByTag(kToastTag);

	// Gaya dialog: kotak hitam bertepi putih, judul di kiri atas, garis pemisah, lalu pesan
	const float width = winSize.width * 0.4f;
	// Huruf digambar seukuran piksel layar lalu diperkecil, supaya tidak buram saat layar memperbesar game
	const float k = MAX(1.f, CCEGLView::sharedOpenGLView()->getScaleY() / Director::sharedDirector()->getContentScaleFactor());
	auto titleLabel = CCLabelTTF::create(title.c_str(), FONT_NAME, 11 * k);
	titleLabel->setScale(1 / k);
	titleLabel->setColor(ccc3(255, 255, 255));
	// lebar tetap, tinggi 0: path yang panjang turun baris
	auto textLabel = CCLabelTTF::create(message.c_str(), FONT_NAME, 9 * k, CCSizeMake((width - 16) * k, 0), kCCTextAlignmentCenter);
	textLabel->setScale(1 / k);

	const float titleH = titleLabel->getContentSize().height / k + 8;
	const float textH = textLabel->getContentSize().height / k + 12;
	const float height = titleH + textH;

	auto box = CCLayerColor::create(ccc4(0, 0, 0, 255), width, height);
	box->setPosition(Vec2((winSize.width - width) / 2, (winSize.height - height) / 2));

	auto addLine = [&box](float x, float y, float w, float h, const ccColor4B &color) {
		auto line = CCLayerColor::create(color, w, h);
		line->setPosition(Vec2(x, y));
		box->addChild(line);
	};
	const ccColor4B white = ccc4(255, 255, 255, 255);
	addLine(0, 0, width, 1, white);			 // bawah
	addLine(0, height - 1, width, 1, white); // atas
	addLine(0, 0, 1, height, white);		 // kiri
	addLine(width - 1, 0, 1, height, white); // kanan
	addLine(1, textH, width - 2, 1, ccc4(90, 90, 90, 255)); // pemisah judul

	titleLabel->setAnchorPoint(Vec2(0, 0.5f));
	titleLabel->setPosition(Vec2(8, textH + titleH / 2));
	textLabel->setPosition(Vec2(width / 2, textH / 2));
	box->addChild(titleLabel);
	box->addChild(textLabel);
	box->runAction(Sequence::create(DelayTime::create(1.0f), CCRemoveSelf::create(), nullptr));
	scene->addChild(box, 10000, kToastTag);
}

bool KTools::validateUnitXml(const string &filePath, CCArray *array, std::initializer_list<int> actionIndexes, bool toast)
{
	bool ok = array != nullptr;
	if (ok)
	{
		for (int idx : actionIndexes)
		{
			auto action = idx < (int)array->count() ? dynamic_cast<CCArray *>(array->objectAtIndex(idx)) : nullptr;
			if (!action || action->count() < 2 || !action->objectAtIndex(0) || !action->objectAtIndex(1))
			{
				ok = false;
				break;
			}
		}
	}
	if (!ok)
	{
		const string message = format("Data {} kosong atau tidak lengkap, unit dilewati", filePath);
		static std::set<string> shown;
		if (toast)
			showErrorToast("Unit XML Error", message);
		else if (shown.insert("valid:" + filePath).second)
			CCMessageBox(message.c_str(), "Unit XML Error");
	}
	return ok;
}

bool KTools::readXMLToArray(const string &filePath, CCArray *&array, bool toast, CCArray **spawnFrames)
{
	unsigned long nSize;
	auto data = (const char *)FileUtils::sharedFileUtils()->getFileData(filePath.c_str(), "r", &nSize);
	if (data == nullptr)
	{
		static std::set<string> shown; // pop up sekali per file, supaya tidak berulang tiap skill dipakai
		if (toast)
			showErrorToast("Read XML Error", format("Data {} tidak ada", filePath));
		else if (shown.insert(filePath).second)
			CCMessageBox(format("Data {} is null", filePath).c_str(), "Read XML Error");
		return false;
	}
	tinyxml2::XMLDocument doc;
	auto err = doc.Parse(data, nSize);
	delete data;
	if (err)
	{
		const string message = format("XML Error: {}", tinyxml2::XMLDocument::ErrorIDToName(err));
		if (toast)
			showErrorToast("Parse XML Error", message + " (" + filePath + ")");
		else
			CCMessageBox(message.c_str(), "Parse XML Error");
		return false;
	}

	auto rootEle = doc.RootElement();
	auto actionEle = rootEle->FirstChildElement();

	while (actionEle)
	{
		// const char *actionName = actionEle->FirstAttribute()->Value();
		// CCLog("[%s]",actionName);

		auto actionNodeEle = actionEle->FirstChildElement();
		auto actionArray = CCArray::create();
		auto actionData = CCArray::create();
		auto actionFrame = CCArray::create();
		while (actionNodeEle)
		{
			// CCLog("+[%s]",actionNodeEle->Name());
			if (!is_same(actionNodeEle->Name(), "frame"))
			{
				auto dataEle = actionNodeEle->FirstChildElement();

				while (dataEle)
				{
					const char *nodeKey = dataEle->FirstAttribute()->Value();
					CCString *nodeValue = CCString::create(dataEle->GetText());

					// CCLog("%s:%s",nodeKey,nodeValue->getCString());
					auto dataDic = CCDictionary::create();
					dataDic->setObject(nodeValue, nodeKey);

					actionData->addObject(dataDic);
					dataEle = dataEle->NextSiblingElement();
				}
			}
			else
			{
				auto frameEle = actionNodeEle->FirstChildElement();

				while (frameEle)
				{
					const char *nodeKey;
					if (is_same(frameEle->Name(), "f"))
						nodeKey = frameEle->Name();
					else
						nodeKey = frameEle->FirstAttribute()->Value();

					CCString *nodeValue = CCString::create(frameEle->GetText());

					// CCLog("%s:%s",nodeKey,nodeValue->getCString());
					auto frameDic = CCDictionary::create();
					frameDic->setObject(nodeValue, nodeKey);
					actionFrame->addObject(frameDic);

					frameEle = frameEle->NextSiblingElement();
				}
			}
			actionNodeEle = actionNodeEle->NextSiblingElement();
		}
		actionArray->addObject(actionData);
		actionArray->addObject(actionFrame);

		// "Spawn" dikenali lewat NAMA dan disimpan terpisah, supaya urutan action lain tidak bergeser.
		const char *actionName = actionEle->Attribute("name");
		if (actionName && is_same(actionName, "Spawn"))
		{
			if (spawnFrames)
				*spawnFrames = actionFrame;
		}
		else
			array->addObject(actionArray);
		actionEle = actionEle->NextSiblingElement();
	}

	return true;
}

int isExisted(void *para, int n_column, char **column_value, char **column_name)
{
	bool *isExisted_ = (bool *)para;
	*isExisted_ = (**column_value) != '0';
	return 0;
}

void KTools::encode(string &str, int radomKey)
{
	for (size_t i = 0; i < str.length(); i++)
	{
		int ch = str[i];
		ch += radomKey;
		str[i] = ch;
	}
	str += radomKey;
}

void KTools::decode(string &str)
{
	size_t num = str.length() - 1;
	int key = str[num];
	str = str.substr(0, num);

	for (size_t i = 0; i < str.length(); i++)
	{
		int ch = str[i];
		ch -= key;
		str[i] = ch;
	}
}

void KTools::initTableInDB()
{
	sqlite3 *pDB = nullptr;
	char *errorMsg = nullptr;
	string path = FileUtils::sharedFileUtils()->getWritablePath() + "sql.db";
	int result = sqlite3_open(path.c_str(), &pDB);
	if (result != SQLITE_OK)
	{
		CCLOG("open sql file Failed!");
		return;
	}

	string sql = "drop table IF EXISTS Achievement";

	sqlite3_exec(pDB, sql.c_str(), nullptr, nullptr, &errorMsg);

	sql = "create table if not exists CharRecord (name char(20)  primary key ,column1 char(10),column2 char(10),column3 char(10))";
	sqlite3_exec(pDB, sql.c_str(), nullptr, nullptr, &errorMsg);

	sql = "select * from  GameRecord";

	sqlite3_exec(pDB, sql.c_str(), nullptr, nullptr, &errorMsg);

	if (errorMsg != nullptr)
	{
		errorMsg = nullptr;
		sql = "create table if not exists GameRecord (id char(10) primary key,coin char(20),version char(20))";
		sqlite3_exec(pDB, sql.c_str(), nullptr, nullptr, &errorMsg);

		auto coin = "n>";
		sql = format("insert into GameRecord values(1,'{}','1')", coin);
		int result = sqlite3_exec(pDB, sql.c_str(), nullptr, nullptr, &errorMsg);

		if (errorMsg != nullptr)
		{
			CCLOG("exec sql %s failed with mgs: %s", sql.c_str(), errorMsg);
			sqlite3_close(pDB);
			return;
		}
	}

	bool isExisted_;

	sql = "select count(*) from  CharRecord";
	sqlite3_exec(pDB, sql.c_str(), isExisted, &isExisted_, &errorMsg);

	if (!isExisted_)
	{
		for (size_t i = 0; i < HeroRoster::size(); i++)
		{
			string name = HeroRoster::at(i);
			int key = rand() % 50 + 40;
			encode(name, key);

			string column1DB = "0";
			key = rand() % 60 + 40;
			encode(column1DB, key);

			string column2DB = "0";
			key = rand() % 60 + 40;
			encode(column2DB, key);

			string column3DB = "";
			key = rand() % 60 + 40;
			encode(column3DB, key);

			sql = format("insert into  CharRecord values('{}','{}','{}','{}')", name, column1DB, column2DB, column3DB);
			sqlite3_exec(pDB, sql.c_str(), nullptr, nullptr, &errorMsg);

			if (errorMsg != nullptr)
			{
				CCLOG("exec sql %s failed with mgs: %s", sql.c_str(), errorMsg);
				sqlite3_close(pDB);
				return;
			}
		}
	}

	// Nama di #Swap punya catatan sendiri; tambahkan baris yang belum ada (baris lama tidak diubah).
	std::set<string> existing;
	char **rows = nullptr;
	int rowNum = 0;
	int columnNum = 0;
	if (sqlite3_get_table(pDB, "select name from CharRecord", &rows, &rowNum, &columnNum, nullptr) == SQLITE_OK)
	{
		for (int i = 1; i <= rowNum; i++)
		{
			string str = rows[i];
			decode(str);
			existing.insert(str);
		}
		sqlite3_free_table(rows);

		std::set<string> wanted;
		for (const auto &kv : AiCompat::swapChains())
		{
			wanted.insert(kv.first);
			wanted.insert(kv.second.begin(), kv.second.end());
		}

		for (const auto &swapName : wanted)
		{
			if (existing.count(swapName))
				continue;

			string name = swapName;
			int key = rand() % 50 + 40;
			encode(name, key);

			string column1DB = "0";
			key = rand() % 60 + 40;
			encode(column1DB, key);

			string column2DB = "0";
			key = rand() % 60 + 40;
			encode(column2DB, key);

			string column3DB = "";
			key = rand() % 60 + 40;
			encode(column3DB, key);

			const string insert = format("insert into  CharRecord values('{}','{}','{}','{}')", name, column1DB, column2DB, column3DB);
			sqlite3_exec(pDB, insert.c_str(), nullptr, nullptr, nullptr);
		}
	}

	sqlite3_close(pDB);
}

void KTools::initColumeInDB()
{
	sqlite3 *pDB = nullptr;
	char *errorMsg = nullptr;
	string path = FileUtils::sharedFileUtils()->getWritablePath() + "sql.db";
	int result = sqlite3_open(path.c_str(), &pDB);
	if (result != SQLITE_OK)
	{
		CCLOG("open sql file Failed!");
		return;
	}

	char **result2;
	int row = 0;
	int column = 0;

	string sql = "select coin from GameRecord";
	sqlite3_get_table(pDB, sql.c_str(), &result2, &row, &column, nullptr);
	string str2 = result2[1];
	decode(str2);

	string str3 = "uuuuu<";
	decode(str3);
	if (to_int(str2.c_str()) > to_int(str3.c_str()))
	{
		auto coin = "uuuuu<";
		sql = format("update GameRecord set coin='{}'", coin);
		sqlite3_exec(pDB, sql.c_str(), nullptr, nullptr, &errorMsg);
	}
}

void KTools::prepareFileOGG(const string &listName, bool unload /* =false */)
{
	if (!UserDefault::sharedUserDefault()->getBoolForKey("isPreload"))
	{
		return;
	}

	// MD5
	const string md5Path = "Audio/list.xml";
	bool isExisted = FileUtils::sharedFileUtils()->isFileExist(md5Path);
	if (!isExisted)
	{
		return;
	}

	unsigned long nSize;
	const char *pXmlBuffer = (const char *)FileUtils::sharedFileUtils()->getFileData(md5Path.c_str(), "r", &nSize);
	tinyxml2::XMLDocument doc;
	doc.Parse(pXmlBuffer);
	delete pXmlBuffer;

	auto rootEle = doc.RootElement();
	auto fileEle = rootEle->FirstChildElement();

	while (fileEle)
	{
		auto pathSrc = fileEle->FirstAttribute()->Value();
		auto soundPath = fileEle->GetText();
		if (pathSrc == listName)
		{
			if (!unload)
			{
				SimpleAudioEngine::sharedEngine()->preloadEffect(soundPath);
			}
			else if (unload)
			{
				SimpleAudioEngine::sharedEngine()->unloadEffect(soundPath);
			}
		}

		fileEle = fileEle->NextSiblingElement();
	}
}

sqlite3 *KTools::prepareTableInDB()
{
	sqlite3 *pDB = nullptr;

	string path = FileUtils::sharedFileUtils()->getWritablePath() + "sql.db";
	int result = sqlite3_open(path.c_str(), &pDB);

	if (result != SQLITE_OK)
	{
		CCMessageBox(path.c_str(), "open sql file Failed!");
		return nullptr;
	}

	return pDB;
}

bool KTools::saveToSQLite(const char *table /* ="GameRecord"*/, const char *column /* =nullptr */, const char *value /* =nullptr */, bool isBuy /*= false */)
{
	sqlite3 *pDB = prepareTableInDB();
	char *errorMsg = nullptr;
	if (pDB != nullptr)
	{
		int key = rand() % 60 + 40;
		string coin = value;
		encode(coin, key);

		string sql = format("update {} set {}='{}'", table, column, coin);
		sqlite3_exec(pDB, sql.c_str(), nullptr, nullptr, &errorMsg);

		if (errorMsg != nullptr)
		{
			sqlite3_close(pDB);
			return false;
		}

		return true;
	}

	sqlite3_close(pDB);
	return false;
}

string KTools::readFromSQLite(const char *table /* ="GameRecord" */, const char *column /* =nullptr */, const char *value /* =nullptr */)
{
	sqlite3 *pDB = prepareTableInDB();

	if (pDB != nullptr)
	{
		char **result;

		string sql = format("select {} from  GameRecord", "coin");
		int row = 0;
		int column = 0;

		sqlite3_get_table(pDB, sql.c_str(), &result, &row, &column, nullptr);

		string str = result[1];
		decode(str);
		sqlite3_free_table(result);
		sqlite3_close(pDB);
		return str;
	}
	sqlite3_close(pDB);
	return "";
}

string KTools::readSQLite(const char *table, const char *column, const char *value, const char *targetColumn)
{
	sqlite3 *pDB = prepareTableInDB();

	if (pDB != nullptr)
	{
		char **result;

		string sql = format("select {},{} from  {}", column, targetColumn, table);
		int row = 0;
		int column = 0;

		sqlite3_get_table(pDB, sql.c_str(), &result, &row, &column, nullptr);

		string target;
		for (int i = 0; i <= row * 2; i++)
		{
			string str = result[i];

			decode(str);
			if (str == value)
			{
				target = result[i + 1];
				decode(target);
				break;
			}
		}

		if (!is_same(targetColumn, "column3") &&
			!is_same(targetColumn, "column4"))
		{
			target = std::to_string(to_int(target.c_str()));
		}

		sqlite3_free_table(result);
		sqlite3_close(pDB);
		return target;
	}
	sqlite3_close(pDB);
	return "";
}

void KTools::saveSQLite(const char *table, const char *relatedColumn, const char *value, const char *targetColumn, const string &targetValue, bool isPlus)
{
	char *errorMsg = nullptr;
	sqlite3 *pDB = prepareTableInDB();

	if (pDB != nullptr)
	{
		char **result;

		string sql = format("select {},{} from {}", relatedColumn, targetColumn, table);
		int row = 0;
		int column = 0;

		sqlite3_get_table(pDB, sql.c_str(), &result, &row, &column, nullptr);

		string target;
		string columnValue;
		for (int i = 0; i <= row * 2; i++)
		{
			string str = result[i];
			decode(str);
			if (str == value)
			{
				columnValue = result[i];
				target = result[i + 1];
				decode(target);
				break;
			}
		}

		string saveValue;
		if (isPlus)
		{
			saveValue = targetValue + target;
			sql = format(("update {} set {}='{}' where {}='{}'"), table, targetColumn, saveValue, relatedColumn, columnValue);
		}
		else
		{
			saveValue = targetValue;
		}
		int key = rand() % 50 + 40;
		encode(saveValue, key);
		sql = format("update {} set {}='{}' where {}='{}'", table, targetColumn, saveValue, relatedColumn, columnValue);
		sqlite3_exec(pDB, sql.c_str(), nullptr, nullptr, nullptr);

		if (isPlus)
		{
			char **result2;
			sql = "select coin from GameRecord";
			sqlite3_get_table(pDB, sql.c_str(), &result2, &row, &column, nullptr);
			string str2 = result2[1];
			decode(str2);

			string str3 = "uuuuu<";
			decode(str3);

			if (to_int(str2.c_str()) > to_int(str3.c_str()))
			{
				auto coin = "uuuuu<";
				sql = format("update GameRecord set coin='{}'", coin);
				sqlite3_exec(pDB, sql.c_str(), nullptr, nullptr, &errorMsg);
			}
		}

		sqlite3_free_table(result);
		sqlite3_close(pDB);
		return;
	}
	sqlite3_close(pDB);
}

int KTools::readWinNumFromSQL(const char *heroName)
{
	const string winNum = readSQLite("CharRecord", "name", heroName, "column1");
	return to_int(winNum.c_str());
}

int KTools::readCoinFromSQL()
{
	auto coins = readFromSQLite();
	return to_int(coins.c_str());
}

const char *KTools::readRecordTimeFromSQL(const char *heroName)
{
	// static: teksnya harus tetap ada setelah fungsi selesai (dibaca oleh Lua)
	static string recordTime;
	recordTime = readSQLite("CharRecord", "name", heroName, "column3");
	return recordTime.c_str();
}

string KTools::encodeData(string data)
{
	// SHA1 *sha1;
	// unsigned char *digest;
	string dataMD5 = CMD5Checksum::GetMD5OfString(data);

	// sha1=new SHA1;
	////sha1->addBytes( "goldlion" ,strlen( "goldlion" ));//
	// string result=(char*) digest;
	// delete sha1;
	// free(digest);
	return dataMD5;
}

bool CCTips::init(const char *tips)
{
	RETURN_FALSE_IF(!Sprite::init());

	setAnchorPoint(Vec2(0.5, 0.5));
	auto strings = CCDictionary::createWithContentsOfFile("Config/strings.xml");
	const char *reply = ((CCString *)strings->objectForKey(tips))->m_sString.c_str();

	CCLabelTTF *tipLabel = CCLabelTTF::create(reply, FONT_NAME, 12);
	addChild(tipLabel, 5000);
	setPosition(Vec2(winSize.width / 2, 50));
	auto call = CallFunc::create(std::bind(&CCTips::onDestroy, this));

	auto mv = MoveBy::create(0.2f, Vec2(0, 12));
	auto fadeOut = FadeOut::create(0.2f);
	auto delay = DelayTime::create(2.0f);
	auto sp = Spawn::create(fadeOut, mv, nullptr);
	auto seq = newSequence(sp, delay, call);
	runAction(seq);

	return true;
}

void CCTips::onDestroy()
{
	removeAllChildren();
	removeFromParent();
}

CCTips *CCTips::create(const char *tips)
{
	CCTips *ab = new CCTips();
	if (ab && ab->init(tips))
	{
		ab->autorelease();
		return ab;
	}
	else
	{
		delete ab;
		return nullptr;
	}
}
