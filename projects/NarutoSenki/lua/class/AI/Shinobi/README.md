# lua/class/AI/Shinobi  -  AI karakter dalam Lua

File `lua/class/AI/Shinobi/<NamaKarakter>.lua` (di NarutoAris.zip atau APK) menggantikan fungsi C++ karakter itu.
Dibaca ulang tiap pertandingan dimulai.
Folder yang dicari berurutan: `lua/class/AI/Shinobi/<Nama>.lua` lalu `lua/class/AI/Kuchiyose/<Nama>.lua`
(Kuchiyose = summon / kugutsu seperti Karasu, Kurama, Slug; cermin `Classes/Core/Kuchiyose`). Contoh: `lua/class/AI/Kuchiyose/Karasu.lua.contoh`.
Di script summon, pemilik diakses lewat `self.master` (unit biasa, nil bila tidak ada) dan `self.isAI`.
Bila `<NamaKarakter>.lua` tidak ada, dicari script milik alias di `AiCompat.lua` (#Characters): `Madara = Kakashi` memakai `Kakashi.lua` untuk unit Madara. File bernama unit sendiri selalu diutamakan. Contoh: `Tsunade.lua.contoh` (ganti nama jadi `Tsunade.lua` untuk memakainya).

```lua
local Nama = {}
function Nama.perform(self) ... end            -- pengganti perform()
function Nama.changeAction(self) ... end       -- pengganti changeAction()
function Nama.resumeAction(self, dt) ... end   -- pengganti resumeAction(dt)
function Nama.createClone(self, cloneTime) ... return unit_atau_nil end
function Nama.setActionResume(self) ... end   -- pengganti setActionResume() (dari XML / buff)
function Nama.onCBuff(self, buffStayTime) ... return true_atau_false end  -- true = cBuff sudah ditangani
function Nama.healsSelfOnBuff(self) ... return bool end        -- heal buff menyembuhkan diri sendiri?
function Nama.isTowerPriorityTarget(self) ... return bool end  -- diprioritaskan saat menyerang tower?
function Nama.onHUDInitialized(self) ... end  -- dipanggil begitu HUD siap
function Nama.onDealloc(self) ... end         -- dipanggil saat unit dibuang (setelah C++ Hero::dealloc mulai)
return Nama
```

Fungsi yang tidak ditulis memakai versi C++. Lua error dicatat sekali di log, lalu versi C++ dipakai.
`self` hanya valid selama satu pemanggilan hook; memakainya sesudahnya memberi error Lua (bukan crash).
Unit hasil `target()`, `createSummon()`, `createKugutsu()` boleh disimpan: memorinya aman, dan `unit:isValid()`
menjadi false begitu unit dibuang. Simpan data milik unit di field `self` (mis. `self.nilai = 1`), bukan di `self` itu sendiri.
Error di hook dicatat maksimal 5 kali per unit beserta traceback, lalu versi C++ dipakai.

## Method (`self:nama(...)`)
| Method | Keterangan |
|---|---|
| clearTarget() / hasTarget() / setTarget(unit) | kosongkan / cek / tetapkan target |
| findHero(range[,master]) findFlog(..) findTower(..) | cari musuh dalam jarak (bool) |
| notFindHero(..) notFindFlog(..) notFindTower(..) | kebalikannya |
| findFlogHalf() notFindHeroHalf() notFindTowerHalf() | varian "half" |
| stepBack() stepOn() | |
| distanceIgnoreOriginY() / distanceTo(unit) | dx, dy |
| isValid() | false bila unit sudah dibuang |
| setCloneOffset(px) | jarak spawn clone/kugutsu dari pemilik (bawaan 32, kembali 32 setelah dipakai) |
| target() | target saat ini / nil |
| distance() | sx, sy menuju target |
| walk(sx, sy) / changeSide(sx, sy) | jalan / hadap ke arah itu |
| attack('NAttack'/'SKILL1'..'SKILL3'/'OUGIS1'/'OUGIS2') | serang |
| idle(), stepBack2() | diam, mundur (bool) |
| scheduleResume(detik) / cancelResumeAction() | jadwalkan / batalkan resumeAction |
| useGear('Gear03'), tryBuyGear(g1, g2, g3) | gear |
| findHeroHalf(), findTowerHalf(), notFindFlogHalf() | cari target (bool) |
| needBackToTowerToRestoreHP(), needBackToDefendTower() | bool |
| checkHealingState() | |
| lockOugisButtons(), unlockOugisButtons() | |
| startHealBuff(nilai, interval) | _healBuffValue + jadwal healBuff |
| setAction(slot, array, fps, loop, kembaliIdle) | slot: idle walk hurt airhurt knockdown float dead nattack skill1..skill5 (juga skill01..skill05). array: slot yang sama + spc1..spc5 atau nama action XML skill01..skill20 (huruf besar/kecil bebas). Padanan XML: skill10=spc1, skill11=spc2, skill12=spc3, skill09=spc4, skill08=spc5, skill06/07 dan skill13..skill20 = action XML #13/#14 dan #20..#27. Tanpa array = kembali ke animasi bawaan slot |
| stopHealBuff() | hentikan heal buff (kebalikan startHealBuff), efek hBuff dilepas |
| baseChangeAction() | CharacterBase::changeAction() tanpa lewat versi Lua |
| data() | tabel Lua milik unit ini (sama dengan field bebas `self.xxx`) |
| baseResumeAction(dt) | CharacterBase::resumeAction(dt) |
| createSummon('Slug') | unit baru / nil (baru 'Slug' yang terdaftar) |
| createKugutsu(nama) | unit baru / nil. Karasu / Sanshouuo / Saso = kelas C++; nama lain (mis. EdoTensei1) dibuat generik: data Unit/Kugutsu/<nama>/<nama>.xml, AI = lua/class/AI/Shinobi/<nama>.lua bila ada |
| hasMonster('Karasu') / addMonster(unit) | cek / tambah _monsterArray |
| tryUseGear6() | |
| lockSkillButton(1..5) / unlockSkillButton(1..5) | tombol HUD (hanya pemain) |
| lockSkill4Button() unlockSkill4Button() lockSkill5Button() unlockSkill5Button() | |
| setSkill1Double(bool) | tombol skill1 mode double (klik tanpa cooldown) |
| setCanSkill1(bool) | |
| setSkillButtonFrame(1..5, 'Nama_skill1_1.png') | ganti gambar tombol (hanya pemain) |

## Properti
Semua unit (juga hasil target()): isPlayer isCom isPlayerOrCom isTower isClone isKugutsu isSummon isMon hp maxHp level exp x y walkSpeed role group name
Baca: skillChangeBuffValue isFreeState isControlled isArmored isHealing isBaseDanger isFlog isNotFlog isNotTower isOnlySkillLocked
isOugis2Game canSkill1 canSkill2 canSkill3 canOugis1 canOugis2 canGear00 canGear03 canGear06 def gearCount
enemyCombatPoint friendCombatPoint nAttackValue nAttackRangeX nAttackRangeY hpPercent name nAttackType
spcAttackType1/2/3 state ckr ckr2 coin height isBullet isGuardian isInvincible healBuffValue master isAI

Tulis: healBuffValue walkSpeed cloneOffset skillChangeBuffValue canSkill1 isArmored isOnlySkillLocked nAttackValue nAttackRangeX nAttackRangeY nAttackType state

`state`: DEAD IDLE WALK NATTACK SATTACK OATTACK O2ATTACK HURT KNOCKDOWN FLOAT JUMP AIRHURT.
Nama lain boleh diisi bebas (mis. `self.originNAttackType = ...`); tersimpan per unit.
