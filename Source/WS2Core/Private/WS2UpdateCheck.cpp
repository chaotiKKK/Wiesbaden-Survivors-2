#include "WS2UpdateCheck.h"

#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	bool IsDigits(const FString& Text)
	{
		if (Text.IsEmpty())
		{
			return false;
		}
		for (const TCHAR Character : Text)
		{
			if (!FChar::IsDigit(Character))
			{
				return false;
			}
		}
		return true;
	}

	bool IsValidPort(const FString& Text)
	{
		if (!IsDigits(Text) || Text.Len() > 5)
		{
			return false;
		}
		const int32 Port = FCString::Atoi(*Text);
		return Port >= 1 && Port <= 65535;
	}

	int32 CountIPv6Groups(const FString& Side)
	{
		if (Side.IsEmpty())
		{
			return 0;
		}
		TArray<FString> Groups;
		Side.ParseIntoArray(Groups, TEXT(":"), false);
		for (const FString& Group : Groups)
		{
			if (Group.IsEmpty() || Group.Len() > 4)
			{
				return INDEX_NONE;
			}
			for (const TCHAR Character : Group)
			{
				if (!FChar::IsHexDigit(Character))
				{
					return INDEX_NONE;
				}
			}
		}
		return Groups.Num();
	}

	bool IsValidIPv6Literal(const FString& Text)
	{
		if (Text.IsEmpty())
		{
			return false;
		}
		const int32 FirstCompression = Text.Find(TEXT("::"));
		if (FirstCompression == INDEX_NONE)
		{
			return CountIPv6Groups(Text) == 8;
		}
		if (Text.Find(TEXT("::"), ESearchCase::CaseSensitive, ESearchDir::FromEnd) != FirstCompression)
		{
			return false;
		}
		const int32 Left = CountIPv6Groups(Text.Left(FirstCompression));
		const int32 Right = CountIPv6Groups(Text.Mid(FirstCompression + 2));
		if (Left == INDEX_NONE || Right == INDEX_NONE)
		{
			return false;
		}
		return Left + Right <= 7;
	}

	int32 CompareNumericIdentifiers(const FString& A, const FString& B);

	/** Compares "Beta2" with "Beta10" by runs, so a trailing number counts numerically. */
	int32 CompareIdentifiers(const FString& A, const FString& B)
	{
		int32 IndexA = 0;
		int32 IndexB = 0;
		while (IndexA < A.Len() && IndexB < B.Len())
		{
			const bool bDigitA = FChar::IsDigit(A[IndexA]) != 0;
			const bool bDigitB = FChar::IsDigit(B[IndexB]) != 0;
			int32 EndA = IndexA;
			while (EndA < A.Len() && (FChar::IsDigit(A[EndA]) != 0) == bDigitA)
			{
				++EndA;
			}
			int32 EndB = IndexB;
			while (EndB < B.Len() && (FChar::IsDigit(B[EndB]) != 0) == bDigitB)
			{
				++EndB;
			}
			const FString RunA = A.Mid(IndexA, EndA - IndexA);
			const FString RunB = B.Mid(IndexB, EndB - IndexB);
			int32 Order = 0;
			if (bDigitA && bDigitB)
			{
				Order = CompareNumericIdentifiers(RunA, RunB);
			}
			else if (bDigitA != bDigitB)
			{
				Order = bDigitA ? -1 : 1;
			}
			else
			{
				Order = RunA.Compare(RunB, ESearchCase::IgnoreCase);
				Order = Order < 0 ? -1 : (Order > 0 ? 1 : 0);
			}
			if (Order != 0)
			{
				return Order;
			}
			IndexA = EndA;
			IndexB = EndB;
		}
		if (IndexA < A.Len())
		{
			return 1;
		}
		if (IndexB < B.Len())
		{
			return -1;
		}
		return 0;
	}

	/** Numeric identifiers can be arbitrarily long in JSON; compare without overflow. */
	int32 CompareNumericIdentifiers(const FString& A, const FString& B)
	{
		FString Left = A;
		FString Right = B;
		while (Left.Len() > 1 && Left[0] == TEXT('0'))
		{
			Left.RightChopInline(1);
		}
		while (Right.Len() > 1 && Right[0] == TEXT('0'))
		{
			Right.RightChopInline(1);
		}
		if (Left.Len() != Right.Len())
		{
			return Left.Len() < Right.Len() ? -1 : 1;
		}
		const int32 Order = Left.Compare(Right, ESearchCase::CaseSensitive);
		return Order < 0 ? -1 : (Order > 0 ? 1 : 0);
	}
}

namespace WS2Update
{
	FVersion ParseVersion(const FString& Text)
	{
		FVersion Version;
		FString Remaining = Text.TrimStartAndEnd();
		if (Remaining.Len() > 1 && (Remaining[0] == TEXT('v') || Remaining[0] == TEXT('V')) && FChar::IsDigit(Remaining[1]))
		{
			Remaining.RightChopInline(1);
		}
		if (Remaining.IsEmpty())
		{
			return Version;
		}

		FString Core = Remaining;
		FString Prerelease;
		int32 Dash = INDEX_NONE;
		if (Remaining.FindChar(TEXT('-'), Dash))
		{
			Core = Remaining.Left(Dash);
			Prerelease = Remaining.Mid(Dash + 1);
			if (Prerelease.IsEmpty())
			{
				return Version;
			}
		}
		if (Core.IsEmpty())
		{
			return Version;
		}

		TArray<FString> Parts;
		Core.ParseIntoArray(Parts, TEXT("."), true);
		if (Parts.Num() < 1 || Parts.Num() > 3)
		{
			return Version;
		}
		int32 Numbers[3] = {0, 0, 0};
		for (int32 Index = 0; Index < Parts.Num(); ++Index)
		{
			if (!IsDigits(Parts[Index]) || Parts[Index].Len() > 6)
			{
				return Version;
			}
			Numbers[Index] = FCString::Atoi(*Parts[Index]);
		}
		Version.Major = Numbers[0];
		Version.Minor = Numbers[1];
		Version.Patch = Numbers[2];

		if (!Prerelease.IsEmpty())
		{
			TArray<FString> Identifiers;
			Prerelease.ParseIntoArray(Identifiers, TEXT("."), true);
			if (Identifiers.Num() == 0)
			{
				return Version;
			}
			for (const FString& Identifier : Identifiers)
			{
				if (Identifier.IsEmpty() || Identifier.Len() > 32)
				{
					return Version;
				}
				for (const TCHAR Character : Identifier)
				{
					if (!FChar::IsAlnum(Character) && Character != TEXT('-'))
					{
						return Version;
					}
				}
			}
			Version.Prerelease = MoveTemp(Identifiers);
		}
		Version.bValid = true;
		return Version;
	}

	int32 CompareVersions(const FVersion& A, const FVersion& B)
	{
		if (A.Major != B.Major)
		{
			return A.Major < B.Major ? -1 : 1;
		}
		if (A.Minor != B.Minor)
		{
			return A.Minor < B.Minor ? -1 : 1;
		}
		if (A.Patch != B.Patch)
		{
			return A.Patch < B.Patch ? -1 : 1;
		}
		if (A.Prerelease.Num() == 0 || B.Prerelease.Num() == 0)
		{
			if (A.Prerelease.Num() == B.Prerelease.Num())
			{
				return 0;
			}
			// A final release outranks any pre-release of the same core version.
			return A.Prerelease.Num() == 0 ? 1 : -1;
		}
		const int32 Shared = FMath::Min(A.Prerelease.Num(), B.Prerelease.Num());
		for (int32 Index = 0; Index < Shared; ++Index)
		{
			const FString& Left = A.Prerelease[Index];
			const FString& Right = B.Prerelease[Index];
			const int32 Order = CompareIdentifiers(Left, Right);
			if (Order != 0)
			{
				return Order;
			}
		}
		if (A.Prerelease.Num() == B.Prerelease.Num())
		{
			return 0;
		}
		return A.Prerelease.Num() < B.Prerelease.Num() ? -1 : 1;
	}

	bool IsNewer(const FString& LocalVersion, const FString& RemoteTag)
	{
		const FVersion Local = ParseVersion(LocalVersion);
		const FVersion Remote = ParseVersion(RemoteTag);
		if (!Local.bValid || !Remote.bValid)
		{
			return false;
		}
		return CompareVersions(Remote, Local) > 0;
	}

	bool ShouldShowNotice(const FString& LocalVersion, const FString& RemoteTag, const FString& DismissedTag)
	{
		if (!IsNewer(LocalVersion, RemoteTag))
		{
			return false;
		}
		return DismissedTag.IsEmpty()
			|| !DisplayVersion(RemoteTag).Equals(DisplayVersion(DismissedTag), ESearchCase::IgnoreCase);
	}

	bool ParseReleases(const FString& Json, TArray<FRelease>& OutReleases, FString& OutError)
	{
		OutReleases.Reset();
		OutError.Reset();
		TArray<TSharedPtr<FJsonValue>> Values;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
		if (!FJsonSerializer::Deserialize(Reader, Values))
		{
			OutError = TEXT("invalid JSON");
			return false;
		}
		for (const TSharedPtr<FJsonValue>& Value : Values)
		{
			if (OutReleases.Num() >= 100)
			{
				break;
			}
			const TSharedPtr<FJsonObject>* Object = nullptr;
			if (!Value.IsValid() || !Value->TryGetObject(Object) || Object == nullptr || !Object->IsValid())
			{
				continue;
			}
			bool bDraft = false;
			(*Object)->TryGetBoolField(TEXT("draft"), bDraft);
			if (bDraft)
			{
				continue;
			}
			FRelease Release;
			if (!(*Object)->TryGetStringField(TEXT("tag_name"), Release.Tag) || Release.Tag.IsEmpty())
			{
				continue;
			}
			if (!(*Object)->TryGetStringField(TEXT("html_url"), Release.Url)
				|| !Release.Url.StartsWith(TEXT("https://github.com/"), ESearchCase::IgnoreCase))
			{
				// Only hand a GitHub HTTPS page to the platform launcher.
				continue;
			}
			OutReleases.Add(MoveTemp(Release));
		}
		// An empty array (or one with only drafts/pageless entries) is a valid
		// answer: the caller must clear a previously shown notice.
		return true;
	}

	bool SelectNewest(const TArray<FRelease>& Releases, const FString& LocalVersion, FRelease& OutRelease)
	{
		bool bFound = false;
		FVersion Best;
		for (const FRelease& Release : Releases)
		{
			if (!IsNewer(LocalVersion, Release.Tag))
			{
				continue;
			}
			const FVersion Candidate = ParseVersion(Release.Tag);
			if (!Candidate.bValid)
			{
				continue;
			}
			if (!bFound || CompareVersions(Candidate, Best) > 0)
			{
				Best = Candidate;
				OutRelease = Release;
				bFound = true;
			}
		}
		return bFound;
	}

	void ApplyCheckResult(const TArray<FRelease>& Releases, const FString& LocalVersion, FNoticeState& State)
	{
		FRelease Newest;
		State.bUpdateAvailable = SelectNewest(Releases, LocalVersion, Newest);
		State.Release = State.bUpdateAvailable ? Newest : FRelease();
	}

	FString DisplayVersion(const FString& Tag)
	{
		FString Result = Tag.TrimStartAndEnd();
		if (Result.Len() > 1 && (Result[0] == TEXT('v') || Result[0] == TEXT('V')) && FChar::IsDigit(Result[1]))
		{
			Result.RightChopInline(1);
		}
		return Result;
	}

	bool IsAllowedEndpoint(const FString& Url)
	{
		const FString Value = Url.TrimStartAndEnd();
		if (Value.IsEmpty())
		{
			return false;
		}
		for (const TCHAR Character : Value)
		{
			if (FChar::IsWhitespace(Character))
			{
				return false;
			}
		}
		const bool bHttps = Value.StartsWith(TEXT("https://"), ESearchCase::IgnoreCase);
		const bool bHttp = Value.StartsWith(TEXT("http://"), ESearchCase::IgnoreCase);
		if (!bHttps && !bHttp)
		{
			return false;
		}

		FString Authority = Value.Mid(bHttps ? 8 : 7);
		int32 AuthorityEnd = Authority.Len();
		for (const TCHAR Separator : { TEXT('/'), TEXT('?'), TEXT('#') })
		{
			int32 Index = INDEX_NONE;
			if (Authority.FindChar(Separator, Index))
			{
				AuthorityEnd = FMath::Min(AuthorityEnd, Index);
			}
		}
		Authority.LeftInline(AuthorityEnd);
		if (Authority.IsEmpty() || Authority.Contains(TEXT("@")))
		{
			return false;
		}

		FString Host;
		if (Authority.StartsWith(TEXT("[")))
		{
			int32 Close = INDEX_NONE;
			if (!Authority.FindChar(TEXT(']'), Close))
			{
				return false;
			}
			Host = Authority.Left(Close + 1);
			const FString Inner = Host.Mid(1, Host.Len() - 2);
			if (!IsValidIPv6Literal(Inner))
			{
				return false;
			}
			const FString Rest = Authority.Mid(Close + 1);
			if (!Rest.IsEmpty() && (!Rest.StartsWith(TEXT(":")) || !IsValidPort(Rest.Mid(1))))
			{
				return false;
			}
		}
		else
		{
			int32 Colon = INDEX_NONE;
			if (Authority.FindChar(TEXT(':'), Colon))
			{
				Host = Authority.Left(Colon);
				if (!IsValidPort(Authority.Mid(Colon + 1)))
				{
					return false;
				}
			}
			else
			{
				Host = Authority;
			}
			if (Host.IsEmpty())
			{
				return false;
			}
		}
		if (bHttps)
		{
			return true;
		}
		return Host.Equals(TEXT("127.0.0.1"), ESearchCase::IgnoreCase)
			|| Host.Equals(TEXT("localhost"), ESearchCase::IgnoreCase)
			|| Host.Equals(TEXT("[::1]"), ESearchCase::IgnoreCase);
	}
}
