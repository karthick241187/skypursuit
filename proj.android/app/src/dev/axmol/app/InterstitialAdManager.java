package dev.axmol.app;

import android.app.Activity;
import com.google.android.gms.ads.AdRequest;
import com.google.android.gms.ads.FullScreenContentCallback;
import com.google.android.gms.ads.LoadAdError;
import com.google.android.gms.ads.interstitial.InterstitialAd;
import com.google.android.gms.ads.interstitial.InterstitialAdLoadCallback;
import android.util.Log;

public class InterstitialAdManager {

    private static InterstitialAd interstitialAd;

    public static void load() {
        Activity activity = AppActivity.getInstance();
        if (activity == null) return;

        activity.runOnUiThread(() -> {
            AdRequest adRequest = new AdRequest.Builder().build();

            InterstitialAd.load(
                activity,
                "ca-app-pub-3940256099942544/1033173712", // TEST ID
                adRequest,
                new InterstitialAdLoadCallback() {

                    @Override
                    public void onAdLoaded(InterstitialAd ad) {
                        Log.d("AdMob", "Interstitial LOADED");

                        interstitialAd = ad;
                    }

                    @Override
                    public void onAdFailedToLoad(LoadAdError error) {
                        Log.e("AdMob", "Interstitial FAILED: " + error.getMessage());

                        interstitialAd = null;
                    }
                }
            );
        });
    }


    public static boolean isLoaded() {
        return interstitialAd != null;
    }

    public static void show() {
        Activity activity = AppActivity.getInstance();
        if (activity == null || interstitialAd == null) return;

        activity.runOnUiThread(() -> {
            interstitialAd.show(activity);
            interstitialAd = null; // must reload next time
        });
    }
}
