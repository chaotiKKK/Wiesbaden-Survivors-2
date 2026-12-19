#pragma once

#include "CoreMinimal.h"

namespace WS2Share
{
	// Opens the Android system chooser when available; it never sends a message itself.
	void OpenAndroidChooser();
	void CopyAndroidLink();
	/** Opens the public Android download page/browser with the QR alias URL. */
	void OpenAndroidDownload();
	void OpenWhatsApp();
	void OpenTelegram();
}
