package re.naruto.game;

import android.os.Environment;

import java.io.BufferedReader;
import java.io.BufferedWriter;
import java.io.File;
import java.io.FileWriter;
import java.io.InputStreamReader;
import java.io.PrintWriter;
import java.io.StringWriter;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.Locale;

/**
 * Menulis logcat game ini ke /storage/emulated/0/Aris/crash/logcat.txt
 * (log sebelumnya dipindah ke logcat_prev.txt). Java exception yang tidak
 * tertangkap juga ditulis ke sana.
 * Panggil CrashLogger.start() dari onCreate dan onResume (aman dipanggil berulang).
 */
public final class CrashLogger {
	private static boolean sStarted = false;
	private static BufferedWriter sWriter;
	private static final Object LOCK = new Object();

	private CrashLogger() {}

	public static synchronized void start() {
		if (sStarted) return;
		try {
			File dir = new File(Environment.getExternalStorageDirectory(), "Aris/crash");
			if (!dir.exists() && !dir.mkdirs()) return; // izin storage belum ada -> coba lagi nanti
			File log = new File(dir, "logcat.txt");
			File prev = new File(dir, "logcat_prev.txt");
			if (log.exists()) {
				prev.delete();
				log.renameTo(prev);
			}
			sWriter = new BufferedWriter(new FileWriter(log, false));
			write("==== Aris log " + new SimpleDateFormat("yyyy-MM-dd HH:mm:ss", Locale.US).format(new Date())
					+ " | " + android.os.Build.MANUFACTURER + " " + android.os.Build.MODEL
					+ " | Android " + android.os.Build.VERSION.RELEASE + " (API " + android.os.Build.VERSION.SDK_INT + ") ====");
			sStarted = true;
		} catch (Throwable t) {
			return;
		}

		final Thread.UncaughtExceptionHandler old = Thread.getDefaultUncaughtExceptionHandler();
		Thread.setDefaultUncaughtExceptionHandler(new Thread.UncaughtExceptionHandler() {
			@Override
			public void uncaughtException(Thread t, Throwable e) {
				StringWriter sw = new StringWriter();
				e.printStackTrace(new PrintWriter(sw));
				write("==== JAVA CRASH in thread " + t.getName() + " ====\n" + sw);
				if (old != null) old.uncaughtException(t, e);
			}
		});

		Thread th = new Thread(new Runnable() {
			@Override
			public void run() {
				try {
					Process p = Runtime.getRuntime().exec(new String[]{"logcat", "-v", "threadtime"});
					BufferedReader r = new BufferedReader(new InputStreamReader(p.getInputStream()));
					String line;
					while ((line = r.readLine()) != null) write(line);
				} catch (Throwable ignored) {
				}
			}
		}, "CrashLogger");
		th.setDaemon(true);
		th.start();
	}

	private static void write(String s) {
		synchronized (LOCK) {
			try {
				if (sWriter == null) return;
				sWriter.write(s);
				sWriter.newLine();
				sWriter.flush(); // flush tiap baris supaya log terakhir sebelum crash tidak hilang
			} catch (Throwable ignored) {
			}
		}
	}
}
