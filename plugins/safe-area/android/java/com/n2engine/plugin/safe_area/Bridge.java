package com.n2engine.plugin.safe_area;

import android.app.Activity;
import android.os.Build;
import android.view.DisplayCutout;
import android.view.WindowInsets;

/** Between src/safe_area.cpp and Android. The game's thread calls the public methods, so none of them may wait. */
public final class Bridge {
    private static volatile int left, top, right, bottom;

    private Bridge() {}

    /** Reads the screen's edges on the UI thread; "changed" follows when they differ from the last time. */
    public static int refresh(Activity activity) {
        activity.runOnUiThread(() -> {
            final WindowInsets insets = activity.getWindow().getDecorView().getRootWindowInsets();
            if (insets == null) return;   // the window is not on the screen yet
            int l = 0, t = 0, r = 0, b = 0;
            if (Build.VERSION.SDK_INT >= 30) {
                // The bars count while they are there: the player hides them, and a swipe brings them back over the game
                final android.graphics.Insets all = insets.getInsets(WindowInsets.Type.displayCutout() | WindowInsets.Type.systemBars());
                l = all.left; t = all.top; r = all.right; b = all.bottom;
            } else if (Build.VERSION.SDK_INT >= 28) {
                final DisplayCutout cut = insets.getDisplayCutout();
                if (cut != null) { l = cut.getSafeInsetLeft(); t = cut.getSafeInsetTop(); r = cut.getSafeInsetRight(); b = cut.getSafeInsetBottom(); }
            }
            if (l == left && t == top && r == right && b == bottom) return;
            left = l; top = t; right = r; bottom = b;
            event("changed", l + " " + t + " " + r + " " + b);
        });
        return 1;
    }

    public static int left(Activity activity) { return left; }
    public static int top(Activity activity) { return top; }
    public static int right(Activity activity) { return right; }
    public static int bottom(Activity activity) { return bottom; }

    /** src/android_bridge.hpp registers it. Any thread. */
    private static native void event(String name, String data);
}
