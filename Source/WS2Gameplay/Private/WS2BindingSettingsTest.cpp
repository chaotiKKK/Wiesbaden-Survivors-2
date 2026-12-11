#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "WS2Settings.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2BindingSettingsTest, "WS2.Options.KeyBindings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2BindingSettingsTest::RunTest(const FString& Parameters)
{
	using EBinding = WS2Settings::EBinding;
	if (!TestNotNull(TEXT("config cache"), GConfig))
	{
		return false;
	}
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World)) return false;
	APlayerController* Controller = World->SpawnActor<APlayerController>();
	if (!TestNotNull(TEXT("test controller"), Controller))
	{
		World->DestroyWorld(false);
		return false;
	}
	UPlayerInput* Input = NewObject<UPlayerInput>(Controller);
	if (!TestNotNull(TEXT("world-backed player input"), Input) || !TestTrue(TEXT("player input has test world"), Input->GetWorld() == World))
	{
		World->DestroyWorld(false);
		return false;
	}
	// Keep both the saved INI and the in-memory singleton isolated. Cleanup runs
	// even when an assertion fails; a unique file avoids concurrent test races.
	struct FScopedBindingFixture
	{
		FString OriginalIni;
		FString TestIni;
		FKey Original[static_cast<int32>(EBinding::Count)];
		UWorld* TestWorld;

		explicit FScopedBindingFixture(UWorld* InWorld) : OriginalIni(GGameUserSettingsIni), TestWorld(InWorld)
		{
			for (int32 Index = 0; Index < static_cast<int32>(EBinding::Count); ++Index)
			{
				Original[Index] = WS2Settings::Key(static_cast<EBinding>(Index));
			}
			TestIni = FConfigCacheIni::NormalizeConfigIniPath(FPaths::CreateTempFilename(*FPaths::ProjectSavedDir(), TEXT("WS2Input-"), TEXT(".ini")));
			GConfig->Add(TestIni, FConfigFile());
			GGameUserSettingsIni = TestIni;
		}
		~FScopedBindingFixture()
		{
			WS2Settings::ResetKeys();
			for (int32 Index = 0; Index < static_cast<int32>(EBinding::Count); ++Index)
			{
				WS2Settings::SetKey(static_cast<EBinding>(Index), Original[Index]);
			}
			GGameUserSettingsIni = OriginalIni;
			GConfig->UnloadFile(TestIni);
			IFileManager::Get().Delete(*TestIni, false, true);
			TestWorld->DestroyWorld(false);
		}
	} Fixture(World);
	WS2Settings::ResetKeys();
	if (GConfig)
	{
		// In older versions T could already be assigned to Ability, before
		// Chat became configurable. Loading must preserve a unique layout.
		GConfig->SetString(TEXT("WS2.Controls"), TEXT("Ability"), TEXT("T"), GGameUserSettingsIni);
		WS2Settings::ReloadKeysForTest();
		TestTrue(TEXT("old ability assignment survives migration"), WS2Settings::Key(EBinding::Ability) == EKeys::T);
		TestTrue(TEXT("new chat default moves out of the way"), WS2Settings::Key(EBinding::Chat) == EKeys::Q);
		WS2Settings::ResetKeys();
	}
	TestTrue(TEXT("chat key is configurable"), WS2Settings::SetKey(EBinding::Chat, EKeys::F));
	TestTrue(TEXT("shop slap key is configurable"), WS2Settings::SetKey(EBinding::ShopSlap, EKeys::G));
	TestTrue(TEXT("movement keys can be swapped"), WS2Settings::SetKey(EBinding::MoveUp, EKeys::S));
	TestTrue(TEXT("forward moved to S"), WS2Settings::Key(EBinding::MoveUp) == EKeys::S);
	TestTrue(TEXT("backward moved to W"), WS2Settings::Key(EBinding::MoveDown) == EKeys::W);
	TestTrue(TEXT("horizontal keys can be swapped"), WS2Settings::SetKey(EBinding::MoveLeft, EKeys::D));
	Input->AxisMappings.Reset();
	Input->AddAxisMapping(FInputAxisKeyMapping(TEXT("MoveForward"), EKeys::W, 1.f));
	Input->AddAxisMapping(FInputAxisKeyMapping(TEXT("MoveForward"), EKeys::S, -1.f));
	Input->AddAxisMapping(FInputAxisKeyMapping(TEXT("MoveForward"), EKeys::Up, 1.f));
	Input->AddAxisMapping(FInputAxisKeyMapping(TEXT("MoveRight"), EKeys::A, -1.f));
	Input->AddAxisMapping(FInputAxisKeyMapping(TEXT("MoveRight"), EKeys::D, 1.f));
	Input->AddAxisMapping(FInputAxisKeyMapping(TEXT("MoveRight"), EKeys::Gamepad_LeftX, 1.f));
	TArray<FKey> AppliedKeys;
	WS2Settings::ApplyMovementKeys(*Input, AppliedKeys);
	const auto HasMapping = [Input](FName Name, FKey Key, float Scale)
	{
		return Input->AxisMappings.ContainsByPredicate([=](const FInputAxisKeyMapping& Mapping)
		{
			return Mapping.AxisName == Name && Mapping.Key == Key && Mapping.Scale == Scale;
		});
	};
	TestTrue(TEXT("axis S moves forward after swap"), HasMapping(TEXT("MoveForward"), EKeys::S, 1.f));
	TestTrue(TEXT("axis W moves backward after swap"), HasMapping(TEXT("MoveForward"), EKeys::W, -1.f));
	TestTrue(TEXT("axis D moves left after swap"), HasMapping(TEXT("MoveRight"), EKeys::D, -1.f));
	TestTrue(TEXT("axis A moves right after swap"), HasMapping(TEXT("MoveRight"), EKeys::A, 1.f));
	TestTrue(TEXT("arrow fallback survives"), HasMapping(TEXT("MoveForward"), EKeys::Up, 1.f));
	TestTrue(TEXT("gamepad axis survives"), HasMapping(TEXT("MoveRight"), EKeys::Gamepad_LeftX, 1.f));
	TestTrue(TEXT("mouse button can fire"), WS2Settings::SetKey(EBinding::Fire, EKeys::LeftMouseButton));
	TestFalse(TEXT("swap cannot assign mouse movement"), WS2Settings::SetKey(EBinding::Fire, EKeys::S));
	TestTrue(TEXT("rejected swap leaves fire unchanged"), WS2Settings::Key(EBinding::Fire) == EKeys::LeftMouseButton);
	TestTrue(TEXT("shop offer key can be changed"), WS2Settings::SetKey(EBinding::ShopFour, EKeys::L));
	TestTrue(TEXT("former shop key can be reassigned"), WS2Settings::SetKey(EBinding::Chat, EKeys::Four));
	TestTrue(TEXT("reroll key can be changed"), WS2Settings::SetKey(EBinding::ShopReroll, EKeys::H));
	TestTrue(TEXT("additional pause key can be changed"), WS2Settings::SetKey(EBinding::Pause, EKeys::J));
	TestFalse(TEXT("escape remains reserved for navigation"), WS2Settings::SetKey(EBinding::Chat, EKeys::Escape));
	TestFalse(TEXT("middle mouse stays reserved for shop slap"), WS2Settings::SetKey(EBinding::Fire, EKeys::MiddleMouseButton));
	TestTrue(TEXT("controller shoulder can be reassigned"), WS2Settings::SetKey(EBinding::PadEvade, EKeys::Gamepad_RightShoulder));
	TestFalse(TEXT("keyboard action cannot take controller key"), WS2Settings::SetKey(EBinding::Chat, EKeys::Gamepad_RightShoulder));
	if (GConfig)
	{
		// Drop the cache and reload the temporary file, just like a fresh process.
		GConfig->UnloadFile(GGameUserSettingsIni);
		FString Saved;
		TestTrue(TEXT("chat binding written to settings"), GConfig->GetString(TEXT("WS2.Controls"), TEXT("Chat"), Saved, GGameUserSettingsIni));
		TestEqual(TEXT("saved chat key"), Saved, FString(TEXT("Four")));
		WS2Settings::ReloadKeysForTest();
		TestTrue(TEXT("reloaded forward binding"), WS2Settings::Key(EBinding::MoveUp) == EKeys::S);
		TestTrue(TEXT("reloaded backward binding"), WS2Settings::Key(EBinding::MoveDown) == EKeys::W);
		TestTrue(TEXT("reloaded mouse fire binding"), WS2Settings::Key(EBinding::Fire) == EKeys::LeftMouseButton);
		TestTrue(TEXT("reloaded chat binding"), WS2Settings::Key(EBinding::Chat) == EKeys::Four);
		TestTrue(TEXT("reloaded offer key"), WS2Settings::Key(EBinding::ShopFour) == EKeys::L);
		TestTrue(TEXT("reloaded gamepad binding"), WS2Settings::Key(EBinding::PadEvade) == EKeys::Gamepad_RightShoulder);
	}
	WS2Settings::ResetKeys();
	WS2Settings::ApplyMovementKeys(*Input, AppliedKeys);
	TestTrue(TEXT("forward axis returns to W after reset"), HasMapping(TEXT("MoveForward"), EKeys::W, 1.f));
	TestTrue(TEXT("backward axis returns to S after reset"), HasMapping(TEXT("MoveForward"), EKeys::S, -1.f));
	TestTrue(TEXT("left axis returns to A after reset"), HasMapping(TEXT("MoveRight"), EKeys::A, -1.f));
	TestTrue(TEXT("right axis returns to D after reset"), HasMapping(TEXT("MoveRight"), EKeys::D, 1.f));
	for (int32 Index = 0; Index < static_cast<int32>(EBinding::Count); ++Index)
	{
		const EBinding Binding = static_cast<EBinding>(Index);
		TestTrue(FString::Printf(TEXT("binding %d reset"), Index), WS2Settings::Key(Binding) == WS2Settings::DefaultKey(Binding));
	}
	return true;
}
#endif
