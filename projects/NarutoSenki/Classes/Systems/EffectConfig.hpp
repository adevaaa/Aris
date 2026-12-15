#pragma once
#include <cctype>
#include <cstdlib>
#include <string>
#include <unordered_map>
#include <vector>

/**
 * EffectConfig
 *
 * Section #EffectsBuff di lua/class/AiCompat.lua.
 *
 *   HsBuff2   = {HsBuff, 9}              nama baru, perilaku hsBuff, frame HsBuff2_Effect_01..09
 *   DcBuff2   = DcBuff                   jumlah frame ikut bawaan
 *   GroupHeal = {Kagura2, 4, Kisame}     khusus Kisame: heal seperti Karin, frame Kagura2_01..04
 */
struct EffectDef
{
	std::string behavior; // tipe bawaan yang dipinjam (hsBuff, Kagura, Bagua, ...)
	std::string prefix;	  // awalan nama frame milik sendiri, mis. "HsBuff2_Effect_"
	int frames = 0;		  // jumlah frame
	std::string owner;	  // kosong = semua karakter
};

class EffectConfig
{
public:
	struct Base
	{
		const char *name;
		const char *prefix;
		int frames;
	};

	// Sama dengan nilai di Effect.cpp. Nama tipe tidak membedakan huruf besar/kecil.
	static const Base *base(const std::string &name)
	{
		static const Base list[] = {
			{"hBuff", "hBuff_Effect_", 3},
			{"sBuff", "sBuff_Effect_", 10},
			{"hsBuff", "hsBuff_Effect_", 12},
			{"tBuff", "tBuff_Effect_", 12},
			{"dcBuff", "dcBuff_Effect_", 10},
			{"jdBuff", "jdBuff_Effect_", 8},
			{"bmBuff", "bmBuff_Effect_", 8},
			{"dhBuff", "FireEffect_", 4},
			{"Bagua", "Bagua_", 23},
			{"Kagura", "Kagura_", 8},
			{"Hupo", "Hupo_", 6},
			{"hp_restore", "hp_restore_", 4},
			{"speedUp", "speedUp_", 4},
		};
		for (auto &b : list)
			if (lower(b.name) == lower(name))
				return &b;
		return nullptr;
	}

	static void clear() { defs().clear(); }

	// Satu baris "Nama = Tipe" atau "Nama = {Tipe|Tampilan, frame, Pemakai}" (komentar sudah dibuang).
	static bool parse(const std::string &line)
	{
		auto eq = line.find('=');
		if (eq == std::string::npos)
			return false;
		const std::string key = clean(line.substr(0, eq));
		std::string rhs = line.substr(eq + 1);
		for (auto &c : rhs)
			if (c == '{' || c == '}')
				c = ' ';

		std::vector<std::string> parts;
		size_t start = 0;
		while (true)
		{
			auto comma = rhs.find(',', start);
			parts.push_back(clean(rhs.substr(start, comma == std::string::npos ? std::string::npos : comma - start)));
			if (comma == std::string::npos)
				break;
			start = comma + 1;
		}
		if (key.empty() || parts[0].empty())
			return false;

		EffectDef d;
		const Base *b = base(parts[0]);
		if (b)
		{
			// "HsBuff2 = HsBuff": nama di kiri adalah efek baru
			d.prefix = base(key) ? std::string(base(key)->prefix) : framePrefix(key, *b);
		}
		else
		{
			// "GroupHeal = Kagura2": nama di kanan adalah tampilan baru
			if (lower(key) == "groupheal")
				b = base("Kagura");
			else if (lower(key) == "groupbuff")
				b = base("Hupo");
			else
				b = base(key);
			if (!b)
				return false;
			d.prefix = framePrefix(parts[0], *b);
		}
		d.behavior = b->name;
		d.frames = parts.size() > 1 ? atoi(parts[1].c_str()) : 0;
		if (d.frames <= 0 || d.frames > 99)
			d.frames = b->frames;
		if (parts.size() > 2)
			d.owner = parts[2];

		// pemakai yang sama ditulis ulang -> baris terakhir berlaku
		auto &list = defs()[lower(key)];
		for (auto &old : list)
			if (old.owner == d.owner)
			{
				old = d;
				return true;
			}
		list.push_back(d);
		return true;
	}

	// Aturan khusus pemakai didahulukan, lalu aturan umum.
	static const EffectDef *find(const std::string &owner, const std::string &key)
	{
		auto it = defs().find(lower(key));
		if (it == defs().end())
			return nullptr;
		const EffectDef *common = nullptr;
		for (auto &d : it->second)
		{
			if (d.owner == owner)
				return &d;
			if (d.owner.empty())
				common = &d;
		}
		return common;
	}

private:
	// Kagura2 + Kagura -> "Kagura2_", HsBuff2 + hsBuff -> "HsBuff2_Effect_"
	static std::string framePrefix(const std::string &look, const Base &b)
	{
		return look + (std::string(b.prefix).find("_Effect_") != std::string::npos ? "_Effect_" : "_");
	}

	static std::string clean(const std::string &s)
	{
		const char *ws = " \t\r\n'\"";
		auto a = s.find_first_not_of(ws);
		if (a == std::string::npos)
			return "";
		return s.substr(a, s.find_last_not_of(ws) - a + 1);
	}

	static std::string lower(std::string s)
	{
		for (auto &c : s)
			c = (char)tolower((unsigned char)c);
		return s;
	}

	static std::unordered_map<std::string, std::vector<EffectDef>> &defs()
	{
		static std::unordered_map<std::string, std::vector<EffectDef>> map;
		return map;
	}
};
