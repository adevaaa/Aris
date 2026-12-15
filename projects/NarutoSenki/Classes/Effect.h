#pragma once
#include "Defines.h"

class CharacterBase;
struct EffectDef;

class Effect : public Sprite
{
public:
	bool init(const string &szImage, CharacterBase *attacker, const EffectDef *def = nullptr);

	// def: aturan #EffectsBuff (nullptr = tampilan bawaan szImage)
	static Effect *create(const string &szImage, CharacterBase *attacker, const EffectDef *def = nullptr);

private:
	FiniteTimeAction *createEffectAnimation(const string &file, size_t frameCount, uint8_t fps, bool isLoop);
	FiniteTimeAction *createFontAnimation();
	void removeEffect();
	void removeFontEffect();

	CharacterBase *at = nullptr;
	const EffectDef *_def = nullptr; // hanya dipakai selama init
};
