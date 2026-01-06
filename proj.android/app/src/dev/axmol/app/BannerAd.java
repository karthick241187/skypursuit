package dev.axmol.app;

import android.app.Activity;
import android.view.Gravity;
import android.widget.FrameLayout;

import com.google.android.gms.ads.AdRequest;
import com.google.android.gms.ads.AdSize;
import com.google.android.gms.ads.AdView;

public class BannerAd {

    private static AdView adView;

    public static void show() {
        Activity activity = AppActivity.getInstance();
        if (activity == null) return;

        activity.runOnUiThread(() -> {
            if (adView == null) {
                adView = new AdView(activity);
                adView.setAdSize(AdSize.BANNER);

                // TEST banner ID (safe)
                adView.setAdUnitId("ca-app-pub-3940256099942544/6300978111");

                FrameLayout.LayoutParams params =
                    new FrameLayout.LayoutParams(
                        FrameLayout.LayoutParams.WRAP_CONTENT,
                        FrameLayout.LayoutParams.WRAP_CONTENT
                    );
                params.gravity = Gravity.BOTTOM | Gravity.CENTER_HORIZONTAL;

                FrameLayout root =
                    activity.findViewById(android.R.id.content);
                root.addView(adView, params);
            }

            adView.loadAd(new AdRequest.Builder().build());
            adView.setVisibility(AdView.VISIBLE);
        });
    }

    public static void hide() {
        Activity activity = AppActivity.getInstance();
        if (activity == null || adView == null) return;

        activity.runOnUiThread(() -> {
            adView.setVisibility(AdView.GONE);
        });
    }
}


