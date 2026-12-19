#include "WS2Share.h"
#include "WS2AndroidDownloadQr.h"

#include "GenericPlatform/GenericPlatformHttp.h"
#include "HAL/PlatformApplicationMisc.h"
#include "HAL/PlatformProcess.h"
#if PLATFORM_ANDROID
#include "Android/AndroidApplication.h"
#include "Android/AndroidJNI.h"
#endif

namespace WS2Share
{
	static FString ShareText()
	{
		return FString(TEXT("Spiele Wiesbaden Survivors 2 auf Android: ")) + WS2AndroidDownloadQr::Url;
	}

	void OpenAndroidChooser()
	{
#if PLATFORM_ANDROID
		if (JNIEnv* Env = FAndroidApplication::GetJavaEnv())
		{
			const jmethodID Share = FJavaWrapper::FindMethod(Env, FJavaWrapper::GameActivityClassID,
				"AndroidThunkJava_WS2ShareText", "(Ljava/lang/String;)V", false);
			if (Share)
			{
				const FString Text = ShareText();
				jstring JavaText = Env->NewStringUTF(TCHAR_TO_UTF8(*Text));
				FJavaWrapper::CallVoidMethod(Env, FJavaWrapper::GameActivityThis, Share, JavaText);
				Env->DeleteLocalRef(JavaText);
			}
		}
#endif
	}

	void CopyAndroidLink()
	{
		FPlatformApplicationMisc::ClipboardCopy(WS2AndroidDownloadQr::Url);
	}

	void OpenAndroidDownload()
	{
		FString LaunchError;
		FPlatformProcess::LaunchURL(WS2AndroidDownloadQr::Url, nullptr, &LaunchError);
		if (!LaunchError.IsEmpty())
		{
			UE_LOG(LogTemp, Warning, TEXT("WS2 SHARE download open failed error=%s"), *LaunchError);
		}
	}

	void OpenWhatsApp()
	{
		const FString Url = TEXT("https://wa.me/?text=") + FGenericPlatformHttp::UrlEncode(ShareText());
		FPlatformProcess::LaunchURL(*Url, nullptr, nullptr);
	}

	void OpenTelegram()
	{
		const FString Url = TEXT("https://t.me/share/url?url=") + FGenericPlatformHttp::UrlEncode(WS2AndroidDownloadQr::Url)
			+ TEXT("&text=") + FGenericPlatformHttp::UrlEncode(TEXT("Spiele Wiesbaden Survivors 2 auf Android"));
		FPlatformProcess::LaunchURL(*Url, nullptr, nullptr);
	}
}
