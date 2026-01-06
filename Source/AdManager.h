#pragma once

class AdManager
{
public:
    static void showBanner();
    static void hideBanner();
    static void loadInterstitial();
    static void showInterstitial();
    static bool isInterstitialLoaded();
};
