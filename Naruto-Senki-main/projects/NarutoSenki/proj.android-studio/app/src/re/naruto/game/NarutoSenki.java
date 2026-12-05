package re.naruto.game;

import android.Manifest;
import android.app.AlertDialog;
import android.content.Context;
import android.content.DialogInterface;
import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.provider.Settings;
import android.view.KeyEvent;
import android.view.WindowManager;

import java.io.File;

import org.cocos2dx.lib.Cocos2dxActivity;
import org.cocos2dx.lib.Cocos2dxGLSurfaceView;

public class NarutoSenki extends Cocos2dxActivity{
	// Resources dan lua dibaca dari penyimpanan eksternal (bukan dari APK):
	//   isi Resources/ -> /sdcard/Aris/        isi lua/ -> /sdcard/Aris/lua/  (wajib ada main.lua)
	private static final String ARIS_LUA_MAIN = "/sdcard/Aris/lua/main.lua";
	// Arsip berisi Resources + lua; diekstrak otomatis oleh game saat dibuka.
	private static final String ARIS_ARCHIVE = "/sdcard/Aris/NarutoAris.zip";

	private boolean readyAtLaunch = true;
	private boolean dialogShown = false;

	protected void onCreate(Bundle savedInstanceState){
		super.onCreate(savedInstanceState);
		getWindow().setFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON, WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
		readyAtLaunch = isDataReady();
		requestStorageAccess();
	}

	@Override
	protected void onResume() {
		super.onResume();
		// Game sudah terlanjur start tanpa data eksternal: libnya tidak bisa dimuat ulang, jadi game harus dibuka ulang.
		if (!readyAtLaunch && !dialogShown) {
			dialogShown = true;
			final boolean nowReady = isDataReady();
			new AlertDialog.Builder(this)
				.setTitle("Data game belum siap")
				.setMessage(nowReady
					? "Data ditemukan di /sdcard/Aris. Buka ulang game."
					: "Taruh NarutoAris.zip (berisi Resources dan lua) di /sdcard/Aris/, pastikan izin penyimpanan "
						+ "diberikan, lalu buka ulang game.")
				.setCancelable(false)
				.setPositiveButton("Keluar", new DialogInterface.OnClickListener() {
					public void onClick(DialogInterface d, int which) {
						android.os.Process.killProcess(android.os.Process.myPid());
					}
				})
				.show();
		}
	}

	// true jika game punya skrip Lua: dibundel di APK (PROP_BUNDLE_ASSETS=true), sudah ada di /sdcard/Aris/lua/,
	// atau ada arsip NarutoAris.zip yang akan diekstrak.
	private boolean isDataReady() {
		try {
			String[] bundled = getAssets().list("lua");
			if (bundled != null && bundled.length > 0) return true;
		} catch (Exception e) {
			// abaikan, lanjut cek folder eksternal
		}
		return new File(ARIS_LUA_MAIN).isFile() || new File(ARIS_ARCHIVE).isFile();
	}

	// Izin penyimpanan untuk folder data /sdcard/Aris (Resources & lua). Setelah izin diberikan, buka ulang game.
	private void requestStorageAccess() {
		try {
			if (Build.VERSION.SDK_INT >= 30) {
				if (!Environment.isExternalStorageManager()) {
					try {
						Intent intent = new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION,
								Uri.parse("package:" + getPackageName()));
						startActivity(intent);
					} catch (Exception e) {
						startActivity(new Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION));
					}
				}
			} else if (Build.VERSION.SDK_INT >= 23) {
				if (checkSelfPermission(Manifest.permission.WRITE_EXTERNAL_STORAGE) != android.content.pm.PackageManager.PERMISSION_GRANTED) {
					requestPermissions(new String[] {
							Manifest.permission.READ_EXTERNAL_STORAGE,
							Manifest.permission.WRITE_EXTERNAL_STORAGE }, 1001);
				}
			}
		} catch (Exception e) {
			e.printStackTrace();
		}
	}

	public Cocos2dxGLSurfaceView onCreateGLSurfaceView() {
		return new LuaGLSurfaceView(this);
	}

     static {
         System.loadLibrary("cocos2dcpp");
     }
}

class LuaGLSurfaceView extends Cocos2dxGLSurfaceView{

	public LuaGLSurfaceView(Context context){
		super(context);
	}

	public boolean onKeyDown(int keyCode, KeyEvent event) {
		// exit program when key back is entered
		if (keyCode == KeyEvent.KEYCODE_BACK) {
			android.os.Process.killProcess(android.os.Process.myPid());
		}
		return super.onKeyDown(keyCode, event);
	}
}
