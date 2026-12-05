# Resources & lua di penyimpanan eksternal (NarutoAris.zip)

APK tidak lagi membawa `Resources` dan `lua`. Letakkan satu arsip di HP:

    /sdcard/Aris/NarutoAris.zip

Isi zip (sama dengan susunan /sdcard/Aris/):

    lua/main.lua, lua/ui/..., lua/core/..., lua/class/ (termasuk Characters.ini, Tutorial.ini)   <- isi folder lua proyek
    Unit/, UI/, Audio/, Select/, ...                          <- isi folder Resources proyek (awalan "Resources/" boleh)

Saat game dibuka, arsip diekstrak otomatis ke /sdcard/Aris/ (hanya jika zip baru/berubah atau main.lua hilang).
Zip diganti -> lua/ lama dipindah ke lua_old/; file lain dengan nama sama ditimpa.
Butuh izin "Akses semua file". Kalau izin baru diberikan, buka ulang game.

Tanpa zip, folder /sdcard/Aris/ yang sudah terisi manual juga tetap dipakai.
Kembali membundel ke APK: PROP_BUNDLE_ASSETS=true di proj.android-studio/gradle.properties.
