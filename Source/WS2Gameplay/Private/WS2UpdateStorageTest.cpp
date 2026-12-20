#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "WS2UpdateResume.h"
#include "WS2UpdateStorage.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2UpdateStorageTest, "WS2.Update.StorageSpace",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2UpdateStorageTest::RunTest(const FString& Parameters)
{
	using namespace WS2UpdateStorage;

	// Real size of the published 1.1.53 Android APK from the release feed. The
	// required space is fed from FPackage::Size plus the configured part reserve,
	// not from a second copy of the APK size in production code.
	const int64 ReleaseApkSize = 323302007;
	const int64 Required = RequiredFreeBytes(ReleaseApkSize);
	TestEqual(TEXT("required space is the package size plus the default part reserve"),
		Required, ReleaseApkSize + DefaultPartReserveBytes);
	TestEqual(TEXT("required space uses the configured part reserve"),
		RequiredFreeBytes(1000, 0, 123), static_cast<int64>(1123));
	TestEqual(TEXT("negative reserves clamp to zero"),
		RequiredFreeBytes(1000, 0, -50), static_cast<int64>(1000));

	// Enough space: exactly the requirement and more.
	TestFalse(TEXT("exactly the required free space is not blocked"),
		EvaluateDownload(ReleaseApkSize, 0, true, static_cast<uint64>(Required)).bBlocked);
	TestFalse(TEXT("plenty of free space is not blocked"),
		EvaluateDownload(ReleaseApkSize, 0, true, static_cast<uint64>(Required + 512LL * 1024LL * 1024LL)).bBlocked);

	// Too little space: one byte below the requirement and the APK size alone
	// (without the .part reserve) both block the download.
	const FDownloadSpaceDecision Short = EvaluateDownload(ReleaseApkSize, 0, true, static_cast<uint64>(Required - 1));
	TestTrue(TEXT("one byte below the requirement blocks"), Short.bBlocked);
	TestEqual(TEXT("blocked decision reports the required bytes"), Short.RequiredBytes, Required);
	TestTrue(TEXT("the APK size without the .part reserve blocks"),
		EvaluateDownload(ReleaseApkSize, 0, true, static_cast<uint64>(ReleaseApkSize)).bBlocked);
	TestTrue(TEXT("empty storage blocks"),
		EvaluateDownload(ReleaseApkSize, 0, true, static_cast<uint64>(0)).bBlocked);
	TestFalse(TEXT("an unknown free-space query does not block"),
		EvaluateDownload(ReleaseApkSize, 0, false, static_cast<uint64>(0)).bBlocked);

	// A resumable .part file already on disk counts toward the requirement.
	const int64 ResumedBytes = 300LL * 1024LL * 1024LL;
	TestEqual(TEXT("resume credits the existing partial file"),
		RequiredFreeBytes(ReleaseApkSize, ResumedBytes),
		ReleaseApkSize - ResumedBytes + DefaultPartReserveBytes);
	TestFalse(TEXT("resume with enough remaining space is not blocked"),
		EvaluateDownload(ReleaseApkSize, ResumedBytes, true,
			static_cast<uint64>(ReleaseApkSize - ResumedBytes + DefaultPartReserveBytes)).bBlocked);
	TestEqual(TEXT("a complete partial file needs only the reserve"),
		RequiredFreeBytes(ReleaseApkSize, ReleaseApkSize), DefaultPartReserveBytes);
	TestEqual(TEXT("an oversized partial file (deleted before start) needs only the reserve"),
		RequiredFreeBytes(ReleaseApkSize, ReleaseApkSize + 100), DefaultPartReserveBytes);

	// The user-facing message names the release, both sizes and what to do.
	// 323302007 + 16 MiB = 324.33 MiB -> 325 MB rounded up.
	const FString Shortfall = InsufficientSpaceLabel(TEXT("1.1.53"), Required, static_cast<uint64>(120) * 1024ULL * 1024ULL);
	TestTrue(TEXT("shortfall message names the version"), Shortfall.Contains(TEXT("Version 1.1.53")));
	TestTrue(TEXT("shortfall message names the required megabytes"), Shortfall.Contains(TEXT("325 MB")));
	TestTrue(TEXT("shortfall message names the available megabytes"), Shortfall.Contains(TEXT("120 MB")));
	TestTrue(TEXT("shortfall message tells the user to free storage"), Shortfall.Contains(TEXT("Speicher freigeben")));

	// Stale ".part" leftovers: only partials of other packages are removed.
	TestEqual(TEXT("partial name is package plus .part"), WS2UpdateResume::PartialFileName(TEXT("Package.apk")), FString(TEXT("Package.apk.part")));
	TestFalse(TEXT("the current partial is not stale"), IsStalePartial(TEXT("Package.apk.part"), TEXT("Package.apk")));
	TestTrue(TEXT("a partial of another package is stale"), IsStalePartial(TEXT("Old-1.1.52.apk.part"), TEXT("Package.apk")));
	TestFalse(TEXT("a normal package is not a partial"), IsStalePartial(TEXT("Old-1.1.52.apk"), TEXT("Package.apk")));

	const FString Folder = FPaths::ProjectSavedDir() / (TEXT("WS2UpdateStorage-") + FGuid::NewGuid().ToString());
	TestTrue(TEXT("test folder can be created"), IFileManager::Get().MakeDirectory(*Folder, true));
	const FString CurrentPart = WS2UpdateResume::PartialPath(Folder, TEXT("Package.apk"));
	const FString OldPart = Folder / TEXT("Old-1.1.52.apk.part");
	const FString Kept = Folder / TEXT("Keep.apk");
	TestTrue(TEXT("current partial can be written"), FFileHelper::SaveStringToFile(TEXT("current"), *CurrentPart));
	TestTrue(TEXT("old partial can be written"), FFileHelper::SaveStringToFile(TEXT("old"), *OldPart));
	TestTrue(TEXT("normal file can be written"), FFileHelper::SaveStringToFile(TEXT("keep"), *Kept));

	TestEqual(TEXT("cleanup removes exactly the stale partial"), CleanupStalePartials(Folder, TEXT("Package.apk")), 1);
	TestFalse(TEXT("stale partial is gone"), IFileManager::Get().FileExists(*OldPart));
	TestTrue(TEXT("current partial stays for resume"), IFileManager::Get().FileExists(*CurrentPart));
	TestTrue(TEXT("normal files stay"), IFileManager::Get().FileExists(*Kept));

	IFileManager::Get().DeleteDirectory(*Folder, false, true);
	return true;
}
#endif
