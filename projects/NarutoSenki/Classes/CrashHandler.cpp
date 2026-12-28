// Native crash handler (Android): menulis signal + backtrace ke
//   - logcat (tag ARIS_CRASH)
//   - /storage/emulated/0/Aris/crash/native_crash.txt
// Terpasang otomatis saat library game dimuat (constructor), tidak perlu dipanggil dari mana pun.
#include "CrashHandler.h"
#include <android/log.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <sys/syscall.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <unwind.h>

namespace
{
	// Konteks crash (diisi lewat setCrashContext). Dibaca dari signal handler, jadi hanya buffer statis biasa.
	char gCrashContext[320] = {0};
}

void setCrashContext(const char *fmt, ...)
{
	if (!fmt)
	{
		gCrashContext[0] = 0;
		return;
	}
	char tmp[sizeof(gCrashContext)];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(tmp, sizeof(tmp), fmt, ap);
	va_end(ap);
	memcpy(gCrashContext, tmp, sizeof(tmp));
}

namespace
{
	const int kSignals[] = {SIGSEGV, SIGABRT, SIGBUS, SIGFPE, SIGILL};
	const int kNumSignals = sizeof(kSignals) / sizeof(kSignals[0]);
	struct sigaction gOld[kNumSignals];
	volatile sig_atomic_t gInHandler = 0;

	struct Trace
	{
		void *pc[48];
		int n;
	};

	_Unwind_Reason_Code unwindCb(struct _Unwind_Context *ctx, void *arg)
	{
		Trace *t = (Trace *)arg;
		uintptr_t ip = _Unwind_GetIP(ctx);
		if (ip)
		{
			if (t->n >= 48)
				return _URC_END_OF_STACK;
			t->pc[t->n++] = (void *)ip;
		}
		return _URC_NO_REASON;
	}

	void emit(int fd, const char *fmt, ...)
	{
		char buf[512];
		va_list ap;
		va_start(ap, fmt);
		int n = vsnprintf(buf, sizeof(buf) - 1, fmt, ap);
		va_end(ap);
		if (n <= 0)
			return;
		__android_log_print(ANDROID_LOG_FATAL, "ARIS_CRASH", "%s", buf);
		if (fd >= 0)
		{
			buf[n] = '\n';
			write(fd, buf, n + 1);
		}
	}

	void handler(int sig, siginfo_t *si, void *)
	{
		if (gInHandler)
			_exit(128 + sig);
		gInHandler = 1;

		mkdir("/storage/emulated/0/Aris", 0777);
		mkdir("/storage/emulated/0/Aris/crash", 0777);
		int fd = open("/storage/emulated/0/Aris/crash/native_crash.txt", O_WRONLY | O_CREAT | O_TRUNC, 0666);

		emit(fd, "==== NATIVE CRASH ====");
		emit(fd, "signal %d (%s), code %d, fault addr %p, tid %d", sig, strsignal(sig), si ? si->si_code : 0,
			 si ? si->si_addr : 0, (int)syscall(__NR_gettid));

		if (gCrashContext[0])
			emit(fd, "context: %s", gCrashContext);

		Trace t;
		t.n = 0;
		_Unwind_Backtrace(unwindCb, &t);
		for (int i = 0; i < t.n; i++)
		{
			Dl_info info;
			if (dladdr(t.pc[i], &info) && info.dli_fname)
			{
				uintptr_t off = (uintptr_t)t.pc[i] - (uintptr_t)info.dli_fbase;
				emit(fd, "  #%02d pc %08lx  %s (%s+%lu)", i, (unsigned long)off, info.dli_fname,
					 info.dli_sname ? info.dli_sname : "?",
					 info.dli_saddr ? (unsigned long)((uintptr_t)t.pc[i] - (uintptr_t)info.dli_saddr) : 0UL);
			}
			else
				emit(fd, "  #%02d pc %p", i, t.pc[i]);
		}
		if (fd >= 0)
			close(fd);

		// beri waktu logcat menulis baris terakhir
		usleep(700 * 1000);

		// teruskan ke handler asli (tombstone Android)
		for (int i = 0; i < kNumSignals; i++)
			if (kSignals[i] == sig)
				sigaction(sig, &gOld[i], NULL);
		if (si && si->si_code <= 0)
			raise(sig);
		// untuk fault sinkron, kembali dari handler -> instruksi yang sama fault lagi -> handler asli
	}

	__attribute__((constructor)) void installCrashHandler()
	{
		struct sigaction sa;
		memset(&sa, 0, sizeof(sa));
		sigemptyset(&sa.sa_mask);
		sa.sa_sigaction = handler;
		sa.sa_flags = SA_SIGINFO;
		for (int i = 0; i < kNumSignals; i++)
			sigaction(kSignals[i], &sa, &gOld[i]);
	}
}
