# Resources & lua di NarutoAris.zip (dibaca langsung, tanpa ekstrak)

APK tidak membawa `Resources` dan `lua`. Letakkan satu arsip di HP:

    /sdcard/Aris/NarutoAris.zip

Isi zip:

    lua/main.lua, lua/ui/..., lua/core/..., lua/class/ (termasuk Characters.ini, Tutorial.ini)   <- isi folder lua proyek
    Maps/, Unit/, UI/, Audio/, Select/, ...                                                      <- isi folder Resources proyek (awalan "Resources/" boleh)

Game membaca file langsung dari zip itu. TIDAK ada ekstrak ke /sdcard/Aris/ dan tidak ada folder yang dibuat di sana.
Zip diganti -> cukup buka ulang game.

Satu-satunya salinan: file AUDIO (Audio/...). MediaPlayer/SoundPool Android butuh path file asli, jadi tiap file
audio disalin sekali ke cache privat aplikasi (bukan ke /sdcard/Aris) saat pertama diputar.

Butuh izin "Akses semua file" untuk membaca zip. Kalau izin baru diberikan, buka ulang game.
Kembali membundel ke APK: PROP_BUNDLE_ASSETS=true di proj.android-studio/gradle.properties.
