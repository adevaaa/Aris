#pragma once
#include "Utils/Cocos2dxHelper.hpp"

#include <cstdio>
#include <string>
#include <vector>

#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
#include "platform/android/CCFileUtilsAndroid.h"
#include <sys/stat.h>
#include <sys/types.h>
#endif

/**
 * ArisFolder
 *
 * Data game (Resources + lua) dibaca LANGSUNG dari arsip /sdcard/Aris/NarutoAris.zip (hanya Android).
 * Tidak ada ekstrak ke /sdcard/Aris/ dan tidak ada folder yang dibuat di sana.
 *
 * Susunan di dalam zip (awalan "Resources/" boleh ada):
 *
 *   lua/main.lua, lua/ui/..., lua/core/..., lua/class/ (termasuk AiCompat.lua, Tutorial.ini)
 *   Maps/, Unit/, UI/, Audio/, Select/, Effects/, Fonts/, ...
 *
 * Cara kerja: CCFileUtilsAndroid membuka zip satu kali. Path relatif ("Maps/1.tmx", "lua/main.lua") dicari di
 * APK dulu, lalu di zip ini. Satu-satunya salinan ke penyimpanan adalah file AUDIO: MediaPlayer/SoundPool butuh
 * path file asli, jadi tiap file audio disalin sekali ke cache privat aplikasi (bukan ke /sdcard/Aris) saat
 * pertama dipakai.
 *
 * Zip diganti -> cukup buka ulang game; tidak ada langkah ekstrak.
 * prepare() aman dipanggil berulang. Jika izin penyimpanan belum diberikan atau zip belum ada, game memakai isi
 * APK saja; setelah izin diberikan dan game dibuka ulang, zip dipakai.
 */
class ArisFolder
{
public:
	static constexpr const char *kConfigName = "AiCompat.lua";
	static constexpr const char *kTutorialName = "Tutorial.ini";
	static constexpr const char *kArchiveName = "NarutoAris.zip"; // arsip Resources + lua
	// Lokasi di dalam zip / APK. Harus lengkap dengan awalan "lua/": pencarian di arsip memakai path apa adanya
	// (search path "assets/lua/" tidak cocok dengan nama entri zip), sama seperti "lua/main.lua".
	static constexpr const char *kBundledConfig = "lua/class/AiCompat.lua";
	static constexpr const char *kBundledTutorial = "lua/class/Tutorial.ini";

	// Folder tempat NarutoAris.zip diletakkan.
	static std::string root()
	{
#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
		return "/sdcard/Aris/";
#else
		return std::string();
#endif
	}

	static std::string archivePath() { return root() + kArchiveName; }

	static bool isReady() { return ready(); }

	// main.lua tersedia (di APK atau di dalam NarutoAris.zip).
	static bool mainLuaExists()
	{
#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
		return FileUtils::sharedFileUtils()->isFileExist("lua/main.lua");
#else
		return true;
#endif
	}

	// Buka NarutoAris.zip untuk dibaca langsung. Tidak mengekstrak apa pun.
	static bool prepare()
	{
#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID)
		if (ready())
			return true;

		const std::string zipPath = archivePath();
		struct stat st;
		if (stat(zipPath.c_str(), &st) != 0 || !S_ISREG(st.st_mode))
		{
			static bool logged = false;
			if (!logged)
			{
				logged = true;
				CCLOG("[Aris] %s tidak ditemukan (izin penyimpanan belum diberikan?), memakai isi APK", zipPath.c_str());
			}
			return false;
		}

		if (!CCFileUtilsAndroid::openArchive(zipPath))
			return false;

		// PNG lepas di Img/UI, Img/Avator, Img/Half, Img/Select, Img/Result, Img/Report, Img/Record, Img/Ougis di dalam zip dibaca sebagai frame (tanpa atlas).
		SpriteFrameCache::sharedSpriteFrameCache()->setLooseRoot("archive:");

		ready() = true;
		if (!mainLuaExists())
			CCLOG("[Aris] lua/main.lua tidak ada di dalam %s", zipPath.c_str());
		return true;
#else
		return false;
#endif
	}

	// Isi file teks dari path absolut. false jika tidak ada / tidak bisa dibaca.
	static bool readFile(const std::string &path, std::string &out)
	{
		FILE *fp = fopen(path.c_str(), "rb");
		if (!fp)
			return false;
		fseek(fp, 0, SEEK_END);
		long size = ftell(fp);
		fseek(fp, 0, SEEK_SET);
		if (size < 0)
		{
			fclose(fp);
			return false;
		}
		out.resize((size_t)size);
		size_t n = size > 0 ? fread(&out[0], 1, (size_t)size, fp) : 0;
		fclose(fp);
		out.resize(n);
		return true;
	}

private:
	static bool &ready()
	{
		static bool value = false;
		return value;
	}
};
