--[[--
	Monsters.lua

	Registry "Clone AI" untuk Monster (dipakai oleh CharacterBase::setMon di C++).

	Arti:
		Monsters.CloneAI[<nama mon>] = <nama mon sumber AI>

	Contoh:
		Chibaku = 'JibakuEX'
		=> setMon("Chibaku") tetap memakai data/sprite/xml milik "Chibaku",
		   tetapi perilaku spawn & AI-nya (posisi, attack, doAI, dll)
		   disalin dari "JibakuEX".

	C++ memanggil: Monsters.getCloneAI(monName)
		- return string nama AI sumber, atau nil kalau tidak ada clone.
]]

Monsters = Monsters or {}

-- [nama mon] = nama mon yang AI-nya di-clone
Monsters.CloneAI = {
	Chibaku = 'JibakuEX',
	-- Tambah mon lain di sini:
	-- NamaMonBaru = 'NamaMonSumberAI',
}

--- Ambil nama AI sumber untuk sebuah mon.
-- @param monName string
-- @return string|nil
function Monsters.getCloneAI(monName)
	local ai = Monsters.CloneAI[monName]
	-- cegah clone ke diri sendiri
	if ai == nil or ai == monName then
		return nil
	end
	return ai
end

--- Daftarkan / ubah clone AI saat runtime.
-- Contoh: Monsters.setCloneAI('Chibaku', 'JibakuEX')
-- Kirim nil untuk menghapus.
function Monsters.setCloneAI(monName, aiName)
	Monsters.CloneAI[monName] = aiName
end

--- Cek apakah mon punya clone AI.
function Monsters.hasCloneAI(monName)
	return Monsters.getCloneAI(monName) ~= nil
end

return Monsters
