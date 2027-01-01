package com.n2engine.plugin.play_games;

import android.app.Activity;
import com.google.android.gms.games.AchievementsClient;
import com.google.android.gms.games.AuthenticationResult;
import com.google.android.gms.games.GamesSignInClient;
import com.google.android.gms.games.PlayGames;
import com.google.android.gms.tasks.Task;

/** Between src/play_games.cpp and Google Play Games. The game's thread calls the public methods, so none of them may wait. */
public final class Bridge {
    private static final int NO = 0;
    private static final int YES = 1;
    private static final int ACHIEVEMENTS = 9003;   // the request code of Google's window; nothing reads its result

    private static volatile boolean signedIn;

    private Bridge() {}

    /** Google signs the player in by itself as the app starts: this asks how that went. One event "signed_in" follows. */
    public static int start(Activity activity) {
        return ui(activity, "start", () -> client(activity).isAuthenticated().addOnCompleteListener(Bridge::answered));
    }

    /** Asks the player to sign in, for a button. One event "signed_in" follows. */
    public static int signIn(Activity activity) {
        return ui(activity, "sign in", () -> client(activity).signIn().addOnCompleteListener(Bridge::answered));
    }

    public static int signedIn(Activity activity) { return signedIn ? YES : NO; }

    /** Google keeps it on the phone and sends it when there is a connection. One that is unlocked already stays so. */
    public static int unlock(Activity activity, String id) {
        if (!signedIn || id.isEmpty()) return NO;
        return ui(activity, "unlock", () -> achievements(activity).unlock(id));
    }

    /** Opens Google's list of the game's achievements, over the game. */
    public static int show(Activity activity) {
        if (!signedIn) return NO;
        return ui(activity, "show", () -> achievements(activity).getAchievementsIntent()
            // Google wants startActivityForResult: it is how its window knows which game asks
            .addOnSuccessListener(intent -> ui(activity, "show", () -> activity.startActivityForResult(intent, ACHIEVEMENTS)))
            .addOnFailureListener(why -> event("problem", "show: " + why)));
    }

    // ---- The UI thread from here on ------------------------------------------------------------------------------------------

    private static GamesSignInClient client(Activity activity) { return PlayGames.getGamesSignInClient(activity); }

    private static AchievementsClient achievements(Activity activity) { return PlayGames.getAchievementsClient(activity); }

    private static void answered(Task<AuthenticationResult> task) {
        signedIn = task.isSuccessful() && task.getResult().isAuthenticated();
        if (!task.isSuccessful()) event("problem", "sign in: " + task.getException());
        event("signed_in", signedIn ? "yes" : "no");
    }

    /** An SDK that throws, such as on a phone without Google Play, must not take the game with it. */
    private static int ui(Activity activity, String what, Runnable work) {
        activity.runOnUiThread(() -> {
            try {
                work.run();
            } catch (RuntimeException why) {
                event("problem", what + ": " + why);
            }
        });
        return YES;
    }

    /** src/android_bridge.hpp registers it. Any thread. */
    private static native void event(String name, String data);
}
