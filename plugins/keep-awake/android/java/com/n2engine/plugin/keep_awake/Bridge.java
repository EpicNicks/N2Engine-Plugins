package com.n2engine.plugin.keep_awake;

import android.app.Activity;
import android.view.WindowManager;

/** Between src/keep_awake.cpp and Android. The game's thread calls the public methods, so none of them may wait. */
public final class Bridge {
    private Bridge() {}

    /** The phone doesn't turn its screen off by itself while the game's window is in front. */
    public static int hold(Activity activity) {
        activity.runOnUiThread(() -> activity.getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON));
        return 1;
    }

    /** Its own time-out counts again. */
    public static int release(Activity activity) {
        activity.runOnUiThread(() -> activity.getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON));
        return 1;
    }

    /** src/android_bridge.hpp registers it. */
    private static native void event(String name, String data);
}
