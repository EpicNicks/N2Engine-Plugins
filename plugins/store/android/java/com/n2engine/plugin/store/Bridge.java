package com.n2engine.plugin.store;

import android.app.Activity;
import android.content.Context;
import android.content.SharedPreferences;
import com.android.billingclient.api.AcknowledgePurchaseParams;
import com.android.billingclient.api.BillingClient;
import com.android.billingclient.api.BillingClientStateListener;
import com.android.billingclient.api.BillingFlowParams;
import com.android.billingclient.api.BillingResult;
import com.android.billingclient.api.PendingPurchasesParams;
import com.android.billingclient.api.ProductDetails;
import com.android.billingclient.api.Purchase;
import com.android.billingclient.api.QueryProductDetailsParams;
import com.android.billingclient.api.QueryPurchasesParams;
import java.util.Collections;
import java.util.List;

/** Between src/store.cpp and Google Play. The game's thread calls the public methods, so none of them may wait. */
public final class Bridge {
    private static final int UNKNOWN = -1;
    private static final int NO = 0;
    private static final int YES = 1;
    private static final String FILE = "n2engine.store";

    // Everything but the volatile fields belongs to the UI thread
    private static BillingClient client;
    private static boolean connecting;
    private static ProductDetails details;
    private static SharedPreferences kept;
    private static volatile String product = "";
    private static volatile String price = "";
    private static volatile int owned = UNKNOWN;
    private static volatile boolean onSale;

    private Bridge() {}

    /** Connects to Google Play and asks what is owned. Until the answer is there, owned() is the last one of an earlier run. */
    public static int start(Activity activity, String id) {
        if (!product.isEmpty()) return YES;
        if (id.isEmpty()) return NO;
        product = id;
        kept = activity.getApplicationContext().getSharedPreferences(FILE, Context.MODE_PRIVATE);
        owned = kept.getInt(id, UNKNOWN);
        final Context app = activity.getApplicationContext();
        activity.runOnUiThread(() -> {
            client = BillingClient.newBuilder(app)
                .setListener(Bridge::purchasesUpdated)
                .enablePendingPurchases(PendingPurchasesParams.newBuilder().enableOneTimeProducts().build())
                .enableAutoServiceReconnection()
                .build();
            ask();
        });
        return YES;
    }

    /** Asks Google Play again: for a purchase on another device, one that was pending, or after a failure. */
    public static int refresh(Activity activity) {
        if (product.isEmpty()) return NO;
        activity.runOnUiThread(Bridge::ask);
        return YES;
    }

    public static int owned(Activity activity) { return owned; }

    public static int onSale(Activity activity) { return onSale ? YES : NO; }

    /** With its currency, as Google Play writes it. "" when it is not known. */
    public static String price() { return price; }

    /** Opens Google Play's window. One event "bought" follows: "yes", "no" (cancelled), "pending" or "failed". */
    public static int buy(Activity activity) {
        if (!onSale || owned == YES) return NO;
        activity.runOnUiThread(() -> {
            final BillingFlowParams.ProductDetailsParams.Builder what = BillingFlowParams.ProductDetailsParams.newBuilder().setProductDetails(details);
            final ProductDetails.OneTimePurchaseOfferDetails offer = details.getOneTimePurchaseOfferDetails();
            if (offer != null && offer.getOfferToken() != null && !offer.getOfferToken().isEmpty()) what.setOfferToken(offer.getOfferToken());
            final BillingResult result = client.launchBillingFlow(activity,
                BillingFlowParams.newBuilder().setProductDetailsParamsList(Collections.singletonList(what.build())).build());
            if (result.getResponseCode() != BillingClient.BillingResponseCode.OK) purchasesUpdated(result, null);
        });
        return YES;
    }

    // ---- The UI thread from here on ------------------------------------------------------------------------------------------

    private static void ask() {
        if (client == null || connecting) return;
        if (client.isReady()) {
            askWhatIsOwned();
            askForThePrice();
            return;
        }
        connecting = true;
        client.startConnection(new BillingClientStateListener() {
            @Override public void onBillingSetupFinished(BillingResult result) {
                ui(() -> {
                    connecting = false;
                    if (!good(result, "connect")) return;
                    askWhatIsOwned();
                    askForThePrice();
                });
            }
            @Override public void onBillingServiceDisconnected() { ui(() -> connecting = false); }
        });
    }

    private static void askWhatIsOwned() {
        client.queryPurchasesAsync(QueryPurchasesParams.newBuilder().setProductType(BillingClient.ProductType.INAPP).build(),
            (result, purchases) -> ui(() -> {
                // Without an answer nothing is taken away from a player who has paid
                if (good(result, "purchases")) setOwned(take(purchases) == Purchase.PurchaseState.PURCHASED);
            }));
    }

    private static void askForThePrice() {
        final QueryProductDetailsParams.Product one = QueryProductDetailsParams.Product.newBuilder()
            .setProductId(product).setProductType(BillingClient.ProductType.INAPP).build();
        client.queryProductDetailsAsync(QueryProductDetailsParams.newBuilder().setProductList(Collections.singletonList(one)).build(),
            (result, found) -> ui(() -> {
                if (!good(result, "product")) return;
                if (found.getProductDetailsList().isEmpty()) {
                    event("problem", "product: Google Play has no '" + product + "' for this app");
                    return;
                }
                details = found.getProductDetailsList().get(0);
                final ProductDetails.OneTimePurchaseOfferDetails offer = details.getOneTimePurchaseOfferDetails();
                price = offer != null ? offer.getFormattedPrice() : "";
                onSale = true;
                event("changed", "");
            }));
    }

    private static void purchasesUpdated(BillingResult result, List<Purchase> purchases) {
        ui(() -> {
            switch (result.getResponseCode()) {
                case BillingClient.BillingResponseCode.OK: {
                    final int state = take(purchases);
                    if (state == Purchase.PurchaseState.PURCHASED) setOwned(true);
                    event("bought", state == Purchase.PurchaseState.PURCHASED ? "yes" : state == Purchase.PurchaseState.PENDING ? "pending" : "failed");
                    break;
                }
                case BillingClient.BillingResponseCode.ITEM_ALREADY_OWNED:
                    askWhatIsOwned();
                    event("bought", "yes");
                    break;
                case BillingClient.BillingResponseCode.USER_CANCELED:
                    event("bought", "no");
                    break;
                default:
                    good(result, "buy");
                    event("bought", "failed");
            }
        });
    }

    /** The state of the product among these purchases. Google gives the money back for one that is not acknowledged in three days. */
    private static int take(List<Purchase> purchases) {
        int state = Purchase.PurchaseState.UNSPECIFIED_STATE;
        for (Purchase p : purchases != null ? purchases : Collections.<Purchase>emptyList()) {
            if (!p.getProducts().contains(product)) continue;
            if (p.getPurchaseState() == Purchase.PurchaseState.PURCHASED) {
                state = Purchase.PurchaseState.PURCHASED;
                if (!p.isAcknowledged()) {
                    client.acknowledgePurchase(AcknowledgePurchaseParams.newBuilder().setPurchaseToken(p.getPurchaseToken()).build(),
                        answer -> good(answer, "acknowledge"));   // one that fails is tried again at the next start
                }
            } else if (state != Purchase.PurchaseState.PURCHASED) {
                state = p.getPurchaseState();
            }
        }
        return state;
    }

    private static void setOwned(boolean yes) {
        final int now = yes ? YES : NO;
        if (now == owned) return;
        owned = now;
        kept.edit().putInt(product, now).apply();
        event("changed", "");
    }

    private static boolean good(BillingResult result, String what) {
        if (result.getResponseCode() == BillingClient.BillingResponseCode.OK) return true;
        event("problem", what + ": " + result.getResponseCode() + " " + result.getDebugMessage());
        return false;
    }

    private static void ui(Runnable work) {
        new android.os.Handler(android.os.Looper.getMainLooper()).post(work);
    }

    /** src/android_bridge.hpp registers it. Any thread. */
    private static native void event(String name, String data);
}
