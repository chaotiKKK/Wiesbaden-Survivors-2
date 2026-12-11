#pragma once

#include "CoreMinimal.h"

namespace WS2Share
{
	// Opens the Android system chooser when available; it never sends a message itself.
	void OpenAndroidChooser();
	void CopyAndroidLink();
	void OpenWhatsApp();
	void OpenTelegram();
}
