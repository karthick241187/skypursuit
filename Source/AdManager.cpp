#include "AdManager.h"

#if (AX_TARGET_PLATFORM == AX_PLATFORM_ANDROID)
#    include "platform/android/jni/JniHelper.h"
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
