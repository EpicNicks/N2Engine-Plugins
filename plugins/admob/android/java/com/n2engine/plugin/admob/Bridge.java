package com.n2engine.plugin.admob;

import android.app.Activity;
import com.google.android.libraries.ads.mobile.sdk.MobileAds;
import com.google.android.libraries.ads.mobile.sdk.common.AdRequest;
import com.google.android.libraries.ads.mobile.sdk.common.FullScreenContentError;
import com.google.android.libraries.ads.mobile.sdk.common.LoadAdError;
import com.google.android.libraries.ads.mobile.sdk.common.PreloadCallback;
import com.google.android.libraries.ads.mobile.sdk.common.PreloadConfiguration;
import com.google.android.libraries.ads.mobile.sdk.common.ResponseInfo;
import com.google.android.libraries.ads.mobile.sdk.initialization.InitializationConfig;
import com.google.android.libraries.ads.mobile.sdk.interstitial.InterstitialAd;
import com.google.android.libraries.ads.mobile.sdk.interstitial.InterstitialAdEventCallback;
import com.google.android.libraries.ads.mobile.sdk.interstitial.InterstitialAdPreloader;
import com.google.android.ump.ConsentInformation;
import com.google.android.ump.ConsentRequestParameters;
import com.google.android.ump.UserMessagingPlatform;

/** Between src/admob.cpp and Google's SDKs. The game's thread calls the public methods, so none of them may wait. */
public final class Bridge {
    private static final int NO = 0;
    private static final int YES = 1;

    private static String unit = "";
    private static volatile boolean asked;      // start() was called
    private static volatile boolean loading;    // the SDK is starting or has started
    private static volatile boolean started;    // ads are being loaded
    private static volatile boolean stopped;    // the player has paid: nothing is asked for any more
    private static volatile boolean showing;
    private static volatile boolean privacy;    // the player must be able to change their choice

    private Bridge() {}

    /** `ids`: the app's id and the ad unit, with a line break between them. Asks for consent where the law wants it, then loads ads. */
    public static int start(Activity activity, String ids) {
        if (asked) return YES;
        final String[] parts = ids.split("\n");
        if (parts.length != 2) return NO;
        asked = true;
        unit = parts[1];
        activity.runOnUiThread(() -> {
            final ConsentInformation consent = UserMessagingPlatform.getConsentInformation(activity);
            consent.requestConsentInfoUpdate(activity, new ConsentRequestParameters.Builder().build(),
                () -> UserMessagingPlatform.loadAndShowConsentFormIfRequired(activity, error -> {
                    if (error != null) event("problem", "consent: " + error.getMessage());
                    settled(activity, consent, parts[0]);
                }),
                error -> {
                    event("problem", "consent: " + error.getMessage());
                    settled(activity, consent, parts[0]);   // the choice of an earlier start still counts
                });
            // Consent given at an earlier start: no need to wait for the answer
            settled(activity, consent, parts[0]);
        });
        return YES;
    }

    /** On the UI thread */
    private static void settled(Activity activity, ConsentInformation consent, String appId) {
        privacy = consent.getPrivacyOptionsRequirementStatus() == ConsentInformation.PrivacyOptionsRequirementStatus.REQUIRED;
        if (privacy) event("privacy", "required");
        if (loading || stopped || !consent.canRequestAds()) return;
        loading = true;
        final android.content.Context app = activity.getApplicationContext();
        // Google asks for a thread other than the UI's
        new Thread(() -> {
            MobileAds.initialize(app, new InitializationConfig.Builder(appId).build());
            activity.runOnUiThread(Bridge::load);
        }, "admob").start();
    }

    private static void load() {
        if (stopped) return;
        // One ad is kept ready; the SDK loads the next one, tries again and replaces one that is too old by itself
        InterstitialAdPreloader.start(unit, new PreloadConfiguration(new AdRequest.Builder(unit).build(), 1), new PreloadCallback() {
            @Override public void onAdPreloaded(String id, ResponseInfo info) { event("loaded", ""); }
            @Override public void onAdFailedToPreload(String id, LoadAdError error) { event("problem", "load: " + error.getMessage()); }
        });
        started = true;
    }

    public static int isReady(Activity activity) {
        return started && !stopped && !showing && InterstitialAdPreloader.isAdAvailable(unit) ? YES : NO;
    }

    /** YES: an ad opens, and one event "closed" follows. NO: nothing happens and nothing follows. */
    public static int show(Activity activity) {
        if (isReady(activity) != YES) return NO;
        showing = true;
        activity.runOnUiThread(() -> {
            final InterstitialAd ad = activity.isFinishing() || activity.isDestroyed() ? null : InterstitialAdPreloader.pollAd(unit);
            if (ad == null) {
                closed("none");
                return;
            }
            ad.setImmersiveMode(true);
            ad.setAdEventCallback(new InterstitialAdEventCallback() {
                @Override public void onAdDismissedFullScreenContent() { closed("shown"); }
                @Override public void onAdFailedToShowFullScreenContent(FullScreenContentError error) {
                    event("problem", "show: " + error.getMessage());
                    closed("none");
                }
            });
            ad.show(activity);
        });
        return YES;
    }

    private static void closed(String how) {
        if (!showing) return;
        showing = false;
        event("closed", how);
    }

    /** No ad is loaded or shown any more in this run of the app. */
    public static int stop(Activity activity) {
        stopped = true;
        if (started) activity.runOnUiThread(() -> InterstitialAdPreloader.destroy(unit));
        return YES;
    }

    public static int privacyRequired(Activity activity) {
        return privacy ? YES : NO;
    }

    public static int showPrivacy(Activity activity) {
        if (!privacy) return NO;
        activity.runOnUiThread(() -> UserMessagingPlatform.showPrivacyOptionsForm(activity, error -> {
            if (error != null) event("problem", "privacy: " + error.getMessage());
        }));
        return YES;
    }

    /** src/android_bridge.hpp registers it. Any thread. */
    private static native void event(String name, String data);
}
