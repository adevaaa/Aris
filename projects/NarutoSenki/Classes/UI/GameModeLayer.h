#pragma once
#include "GameMode/GameModeImpl.h"

extern "C"
{
#include "lauxlib.h"
#include "lua.h"
}

class ModeMenuButton;

class GameModeLayer : public Layer
{
public:
	static const int kMenuCount = 5;

	bool init();
	void backToMenu(Ref *sender);
	// Tombol Options (Img/Options.png): kotak Guardian & Gears
	void openOptions(Ref *sender);

	void initModeData();
	bool pushMode(const GameModeData &data);
	void removeMode(const GameModeData &data);
	void selectMode(GameMode mode);

	CREATE_FUNC(GameModeLayer);

	// Fungsi untuk GameModeLayer.lua
	static void registerLua(lua_State *L);
	static bool prepareMode(GameMode mode);

private:
	static int luaPrepare(lua_State *L);
	static int luaApply(lua_State *L);

	inline bool setSelect(GameMode mode);

	CCLabelTTF *menuLabel = nullptr;

	vector<ModeMenuButton *> menuButtons = vector<ModeMenuButton *>(static_cast<size_t>(GameMode::__Internal_Max_Length));
	vector<GameModeData> modes = vector<GameModeData>(static_cast<size_t>(GameMode::__Internal_Max_Length));
};
