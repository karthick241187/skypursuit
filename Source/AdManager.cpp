#include "AdManager.h"

#if (AX_TARGET_PLATFORM == AX_PLATFORM_ANDROID)
 // #    include "platform/android/jni/JniHelper.h"
#endif

void AdManager::showBanner()
{
#if defined(AX_PLATFORM_ANDROID)
    ax::JniHelper::callStaticVoidMethod("dev/axmol/app/BannerAd", "show");
#endif
}

void AdManager::hideBanner()
{
#if defined(AX_PLATFORM_ANDROID)
    ax::JniHelper::callStaticVoidMethod("dev/axmol/app/BannerAd", "hide");
#endif
}

void AdManager::loadInterstitial()
{
#if defined(AX_PLATFORM_ANDROID)
    ax::JniHelper::callStaticVoidMethod("dev/axmol/app/InterstitialAdManager", "load");
#endif
}

void AdManager::showInterstitial()
{
#if defined(AX_PLATFORM_ANDROID)
    ax::JniHelper::callStaticVoidMethod("dev/axmol/app/InterstitialAdManager", "show");
#endif
}

bool AdManager::isInterstitialLoaded()
{
#if defined(AX_PLATFORM_ANDROID)
    return ax::JniHelper::callStaticBooleanMethod("dev/axmol/app/InterstitialAdManager", "isLoaded");
#else
    return false;
#endif
}
