#pragma once
// Konteks tambahan untuk laporan crash native (Android).
// setCrashContext("...") menyimpan satu baris teks; kalau game crash (SIGSEGV dst.), baris itu ikut ditulis
// ke logcat (tag ARIS_CRASH) dan Aris/crash/native_crash.txt, tepat di bawah baris "signal ...".
// Panggil setCrashContext(nullptr) kalau bagian kode yang dicurigai sudah lewat dengan aman.

#ifdef __ANDROID__
void setCrashContext(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
#else
inline void setCrashContext(const char *, ...) {}
#endif

// Pasang di awal fungsi: konteks dicatat sekarang dan otomatis dihapus saat fungsi selesai normal.
struct CrashContextScope
{
	~CrashContextScope() { setCrashContext(nullptr); }
};
