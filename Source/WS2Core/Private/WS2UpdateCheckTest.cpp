#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2UpdateCheck.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2UpdateVersionTest, "WS2.Update.VersionComparison",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2UpdateVersionTest::RunTest(const FString& Parameters)
{
	using namespace WS2Update;
	TestTrue(TEXT("plain version"), ParseVersion(TEXT("0.6.0")).bValid);
	TestTrue(TEXT("v prefix"), ParseVersion(TEXT("v0.6.0")).bValid);
	TestTrue(TEXT("prerelease"), ParseVersion(TEXT("0.6.0-Beta1")).bValid);
	TestFalse(TEXT("text is rejected"), ParseVersion(TEXT("beta")).bValid);
	TestFalse(TEXT("empty is rejected"), ParseVersion(TEXT("")).bValid);

	TestTrue(TEXT("beta1 older than beta2"), IsNewer(TEXT("0.6.0-Beta1"), TEXT("v0.6.0-Beta2")));
	TestTrue(TEXT("beta older than final"), IsNewer(TEXT("0.6.0-Beta2"), TEXT("0.6.0")));
	TestTrue(TEXT("patch bump"), IsNewer(TEXT("0.6.0"), TEXT("v0.6.1")));
	TestTrue(TEXT("minor beats patch"), IsNewer(TEXT("0.6.9"), TEXT("0.7.0")));
	TestTrue(TEXT("numeric identifiers compare as numbers"), IsNewer(TEXT("0.6.0-Beta2"), TEXT("0.6.0-Beta10")));
	TestFalse(TEXT("same version is not newer"), IsNewer(TEXT("0.6.0"), TEXT("v0.6.0")));
	TestFalse(TEXT("older remote is not newer"), IsNewer(TEXT("0.6.1"), TEXT("0.6.0")));
	TestFalse(TEXT("unparsable remote is not newer"), IsNewer(TEXT("0.6.0"), TEXT("nightly")));
	TestEqual(TEXT("display strips the tag prefix"), DisplayVersion(TEXT("v0.6.0-Beta1")), FString(TEXT("0.6.0-Beta1")));

	TestTrue(TEXT("major dominates"), CompareVersions(ParseVersion(TEXT("1.0.0")), ParseVersion(TEXT("0.99.99"))) > 0);
	TestTrue(TEXT("two-part versions parse"), ParseVersion(TEXT("0.6")).bValid);

	TestFalse(TEXT("current release never shows"), ShouldShowNotice(TEXT("0.6.1"), TEXT("0.6.1"), TEXT("")));
	TestFalse(TEXT("dismissed release stays hidden"), ShouldShowNotice(TEXT("0.6.0"), TEXT("v0.6.1"), TEXT("0.6.1")));
	TestFalse(TEXT("dismissed tag with v prefix still matches"), ShouldShowNotice(TEXT("0.6.0"), TEXT("0.6.1"), TEXT("v0.6.1")));
	TestTrue(TEXT("next release returns after dismissal"), ShouldShowNotice(TEXT("0.6.0"), TEXT("0.6.2"), TEXT("0.6.1")));
	TestTrue(TEXT("fresh release shows"), ShouldShowNotice(TEXT("0.6.0-Beta1"), TEXT("0.6.0-Beta2"), TEXT("")));
	TestFalse(TEXT("Brandmauer release is not a base notice"),
		ShouldShowNotice(TEXT("0.6.0-Beta1"), TEXT("v1.0.0-Brandmauer"), TEXT("")));
	TestFalse(TEXT("base release is not a Brandmauer notice"),
		ShouldShowNotice(TEXT("1.0.0-Brandmauer"), TEXT("v9.0.0"), TEXT("")));
	TestTrue(TEXT("newer Brandmauer release shows to the mod"),
		ShouldShowNotice(TEXT("1.0.0-Brandmauer"), TEXT("v1.0.1-Brandmauer"), TEXT("")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2UpdateReleaseTest, "WS2.Update.ReleaseSelection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2UpdateReleaseTest::RunTest(const FString& Parameters)
{
	using namespace WS2Update;
	const FString Feed = TEXT(R"([
		{"tag_name":"v0.6.0-Beta1","name":"Beta 1","html_url":"https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v0.6.0-Beta1","draft":false,"prerelease":true},
		{"tag_name":"v0.6.0","name":"Final","html_url":"https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v0.6.0","draft":false},
		{"tag_name":"v0.7.0","name":"Insecure","html_url":"http://example.invalid/releases/tag/v0.7.0","draft":false},
		{"tag_name":"v0.8.0","name":"No page","draft":false},
		{"tag_name":"v0.9.0","name":"Draft","html_url":"https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v0.9.0","draft":true}
	])");

	TArray<FRelease> Releases;
	FString Error;
	if (!TestTrue(TEXT("feed parses"), ParseReleases(Feed, Releases, Error))) return false;
	TestEqual(TEXT("draft, insecure and pageless entries are dropped"), Releases.Num(), 2);
	TestFalse(TEXT("feed keeps no entry without release page"), Releases.ContainsByPredicate(
		[](const FRelease& Release) { return Release.Tag == TEXT("v0.8.0"); }));

	FRelease Newest;
	TestTrue(TEXT("newer final release is found"), SelectNewest(Releases, TEXT("0.6.0-Beta1"), Newest));
	TestEqual(TEXT("newest wins"), Newest.Tag, FString(TEXT("v0.6.0")));
	TestFalse(TEXT("up-to-date build sees no update"), SelectNewest(Releases, TEXT("0.6.0"), Newest));
	TestFalse(TEXT("unknown local version sees no update"), SelectNewest(Releases, TEXT(""), Newest));

	const FString TwoNewer = TEXT(R"([
		{"tag_name":"v0.6.1","html_url":"https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v0.6.1","draft":false},
		{"tag_name":"v0.7.0","html_url":"https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v0.7.0","draft":false}
	])");
	TArray<FRelease> NewerReleases;
	TestTrue(TEXT("multi-release feed parses"), ParseReleases(TwoNewer, NewerReleases, Error));
	TestTrue(TEXT("highest of several newer releases wins"), SelectNewest(NewerReleases, TEXT("0.6.0"), Newest));
	TestEqual(TEXT("highest tag selected"), Newest.Tag, FString(TEXT("v0.7.0")));

	const FString MixedFeed = TEXT(R"([
		{"tag_name":"v1.0.0-Brandmauer","html_url":"https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.0.0-Brandmauer","draft":false},
		{"tag_name":"v0.7.0","html_url":"https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v0.7.0","draft":false},
		{"tag_name":"v1.0.1-Brandmauer","html_url":"https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.0.1-Brandmauer","draft":false}
	])");
	TArray<FRelease> Mixed;
	TestTrue(TEXT("mixed feed parses"), ParseReleases(MixedFeed, Mixed, Error));
	TestTrue(TEXT("base build finds its own newest release"), SelectNewest(Mixed, TEXT("0.6.0-Beta1"), Newest));
	TestEqual(TEXT("base build ignores Brandmauer"), Newest.Tag, FString(TEXT("v0.7.0")));
	TestTrue(TEXT("mod build finds its own newest release"), SelectNewest(Mixed, TEXT("1.0.0-Brandmauer"), Newest));
	TestEqual(TEXT("mod build ignores base releases"), Newest.Tag, FString(TEXT("v1.0.1-Brandmauer")));

	TArray<FRelease> BrandmauerOnly;
	TestTrue(TEXT("Brandmauer-only feed parses"), ParseReleases(TEXT(R"([
		{"tag_name":"v9.0.0-Brandmauer","html_url":"https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v9.0.0-Brandmauer","draft":false}
	])"), BrandmauerOnly, Error));
	TestFalse(TEXT("base build ignores a Brandmauer-only feed"),
		SelectNewest(BrandmauerOnly, TEXT("0.6.0-Beta1"), Newest));

	TArray<FRelease> BaseOnly;
	TestTrue(TEXT("base-only feed parses"), ParseReleases(TEXT(R"([
		{"tag_name":"v9.0.0","html_url":"https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v9.0.0","draft":false}
	])"), BaseOnly, Error));
	TestFalse(TEXT("mod build ignores a base-only feed"),
		SelectNewest(BaseOnly, TEXT("1.0.0-Brandmauer"), Newest));

	TArray<FRelease> Broken;
	FString BrokenError;
	TestFalse(TEXT("broken json is rejected"), ParseReleases(TEXT("{"), Broken, BrokenError));
	TestFalse(TEXT("error text is set"), BrokenError.IsEmpty());
	TestFalse(TEXT("non-array json is rejected"), ParseReleases(TEXT("{}"), Broken, BrokenError));

	FString NoUsableError;
	TArray<FRelease> None;
	TestTrue(TEXT("array without usable releases is a valid empty feed"),
		ParseReleases(TEXT("[{\"tag_name\":\"\",\"html_url\":\"https://github.com/x\"}]"), None, NoUsableError));
	TestEqual(TEXT("filtered entries leave no releases"), None.Num(), 0);
	TestTrue(TEXT("empty array is a valid empty feed"), ParseReleases(TEXT("[]"), None, NoUsableError));
	TestEqual(TEXT("empty feed has no releases"), None.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2UpdateNoticeStateTest, "WS2.Update.NoticeState",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2UpdateNoticeStateTest::RunTest(const FString& Parameters)
{
	using namespace WS2Update;
	const FString NewerFeed = TEXT(R"([{"tag_name":"v0.7.0-Beta1","html_url":"https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases"}])");
	const FString OlderFeed = TEXT(R"([{"tag_name":"v0.5.5","html_url":"https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases"}])");
	TArray<FRelease> Newer;
	TArray<FRelease> Older;
	TArray<FRelease> Empty;
	FString Error;
	TestTrue(TEXT("newer feed parses"), ParseReleases(NewerFeed, Newer, Error));
	TestTrue(TEXT("older feed parses"), ParseReleases(OlderFeed, Older, Error));

	FNoticeState State;
	ApplyCheckResult(Newer, TEXT("0.6.0-Beta1"), State);
	TestTrue(TEXT("newer feed shows the notice"), State.bUpdateAvailable);
	TestEqual(TEXT("newer feed keeps its tag"), State.Release.Tag, FString(TEXT("v0.7.0-Beta1")));

	ApplyCheckResult(Older, TEXT("0.6.0-Beta1"), State);
	TestFalse(TEXT("older feed clears the notice"), State.bUpdateAvailable);
	TestTrue(TEXT("older feed clears the tag"), State.Release.Tag.IsEmpty());
	TestTrue(TEXT("older feed clears the url"), State.Release.Url.IsEmpty());

	ApplyCheckResult(Newer, TEXT("0.6.0-Beta1"), State);
	TestTrue(TEXT("a later newer feed raises the notice again"), State.bUpdateAvailable);
	ApplyCheckResult(Empty, TEXT("0.6.0-Beta1"), State);
	TestFalse(TEXT("empty feed clears the notice"), State.bUpdateAvailable);
	TestTrue(TEXT("empty feed clears the release"), State.Release.Tag.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ReleaseNotesTest, "WS2.Update.ReleaseNotes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ReleaseNotesTest::RunTest(const FString& Parameters)
{
	using namespace WS2Update;
	const FString Feed = TEXT(R"([{"tag_name":"v1.1.16","html_url":"https://github.com/x/y/releases/tag/v1.1.16","body":"Alt"},
		{"tag_name":"v1.1.17","html_url":"https://github.com/x/y/releases/tag/v1.1.17","body":"# Geburtstagsedition\n\n## Änderungen\n- [Trefferfeedback](https://example.com/a) &amp; Musik\n<script>Text</script>"},
		{"tag_name":"v1.1.18","html_url":"https://github.com/x/y/releases/tag/v1.1.18","draft":true,"body":"Entwurf"}])");
	TArray<FRelease> Releases;
	FRelease Latest;
	FString Error;
	TestTrue(TEXT("GitHub feed parses"), ParseReleases(Feed, Releases, Error));
	TestTrue(TEXT("same installed version remains visible"), SelectLatestPublished(Releases, TEXT("1.1.17"), Latest));
	TestEqual(TEXT("draft excluded"), Latest.Tag, FString(TEXT("v1.1.17")));
	TestTrue(TEXT("link label retained"), Latest.Notes.Contains(TEXT("Trefferfeedback & Musik")));
	TestFalse(TEXT("link destination removed"), Latest.Notes.Contains(TEXT("https://")));
	TestFalse(TEXT("HTML not rendered as markup"), Latest.Notes.Contains(TEXT("<script>")));
	TestFalse(TEXT("Markdown markers removed"), Latest.Notes.Contains(TEXT("#")));
	TestTrue(TEXT("old published version also selectable"), SelectLatestPublished(Releases, TEXT("1.2.0"), Latest));
	TestEqual(TEXT("old release is correctly labelled"), Latest.Tag, FString(TEXT("v1.1.17")));
	TestTrue(TEXT("oversized description bounded"), PlainReleaseNotes(FString::ChrN(16000, TEXT('x'))).Len() <= 6000);
	FRelease Cached;
	Cached.Tag = TEXT("v1.1.17");
	Cached.Notes = TEXT("Cache");
	FRelease Bundled;
	Bundled.Tag = TEXT("v1.1.18");
	Bundled.Notes = TEXT("Paket");
	TArray<FRelease> Offline{Cached, Bundled};
	TestTrue(TEXT("offline notes available"), SelectLatestPublished(Offline, TEXT("1.1.18"), Latest));
	TestEqual(TEXT("newer bundled beats older cache"), Latest.Notes, FString(TEXT("Paket")));
	Offline[0].Tag = TEXT("v1.1.19");
	TestTrue(TEXT("newer cache available"), SelectLatestPublished(Offline, TEXT("1.1.18"), Latest));
	TestEqual(TEXT("newer cache beats bundled"), Latest.Notes, FString(TEXT("Cache")));
	Offline[0].Tag = TEXT("v1.1.18-Brandmauer");
	TestTrue(TEXT("different product line ignored"), SelectLatestPublished(Offline, TEXT("1.1.18"), Latest));
	TestEqual(TEXT("base build uses matching product line"), Latest.Notes, FString(TEXT("Paket")));
	Offline[0].Tag = TEXT("v1.1.18");
	TestTrue(TEXT("equal versions available"), SelectLatestPublished(Offline, TEXT("1.1.18"), Latest));
	TestEqual(TEXT("first equal version retains full cached or refreshed notes"), Latest.Notes, FString(TEXT("Cache")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2UpdateEndpointTest, "WS2.Update.EndpointPolicy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2UpdateEndpointTest::RunTest(const FString& Parameters)
{
	using namespace WS2Update;
	TestTrue(TEXT("GitHub https endpoint"), IsAllowedEndpoint(TEXT("https://api.github.com/repos/chaotiKKK/Wiesbaden-Survivors-2/releases?per_page=20")));
	TestTrue(TEXT("https with port"), IsAllowedEndpoint(TEXT("https://example.com:443/releases")));
	TestTrue(TEXT("loopback ipv4"), IsAllowedEndpoint(TEXT("http://127.0.0.1:8765/releases")));
	TestTrue(TEXT("loopback localhost"), IsAllowedEndpoint(TEXT("http://localhost/releases")));
	TestTrue(TEXT("loopback ipv6"), IsAllowedEndpoint(TEXT("http://[::1]:8765/releases")));
	TestFalse(TEXT("plain http is loopback only"), IsAllowedEndpoint(TEXT("http://192.168.1.10:8765/releases")));
	TestFalse(TEXT("lookalike host is rejected"), IsAllowedEndpoint(TEXT("http://127.0.0.1.example/releases")));
	TestFalse(TEXT("trailing dot is not localhost"), IsAllowedEndpoint(TEXT("http://localhost.:8765/releases")));
	TestFalse(TEXT("userinfo is rejected"), IsAllowedEndpoint(TEXT("http://127.0.0.1@example.com/releases")));
	TestFalse(TEXT("malformed bracket host is rejected"), IsAllowedEndpoint(TEXT("http://[::1]example.com/releases")));
	TestFalse(TEXT("missing https host is rejected"), IsAllowedEndpoint(TEXT("https:///releases")));
	TestFalse(TEXT("empty bracket host is rejected"), IsAllowedEndpoint(TEXT("https://[]")));
	TestFalse(TEXT("non-ip bracket host is rejected"), IsAllowedEndpoint(TEXT("https://[x]")));
	TestTrue(TEXT("ipv6 https host is accepted"), IsAllowedEndpoint(TEXT("https://[2001:db8::1]/releases")));
	TestTrue(TEXT("compressed ipv6 host is accepted"), IsAllowedEndpoint(TEXT("https://[1::2]/releases")));
	TestFalse(TEXT("three colons in bracket are rejected"), IsAllowedEndpoint(TEXT("https://[:::]/releases")));
	TestFalse(TEXT("two compressions in bracket are rejected"), IsAllowedEndpoint(TEXT("https://[1::2::3]/releases")));
	TestFalse(TEXT("dots-only bracket is rejected"), IsAllowedEndpoint(TEXT("https://[.:.]/releases")));
	TestTrue(TEXT("highest port is accepted"), IsAllowedEndpoint(TEXT("https://example.com:65535/releases")));
	TestFalse(TEXT("port zero is rejected"), IsAllowedEndpoint(TEXT("https://example.com:0/releases")));
	TestFalse(TEXT("port above the range is rejected"), IsAllowedEndpoint(TEXT("https://example.com:99999/releases")));
	TestFalse(TEXT("ipv6 port above the range is rejected"), IsAllowedEndpoint(TEXT("https://[::1]:99999/releases")));
	TestFalse(TEXT("non-http schemes are rejected"), IsAllowedEndpoint(TEXT("ftp://github.com/releases")));
	TestFalse(TEXT("whitespace is rejected"), IsAllowedEndpoint(TEXT("https://api.github.com/releases x")));
	TestFalse(TEXT("empty endpoint is rejected"), IsAllowedEndpoint(TEXT("")));
	TestEqual(TEXT("uppercase display prefix"), DisplayVersion(TEXT("V0.6.0-Beta1")), FString(TEXT("0.6.0-Beta1")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2PairedReleaseTest, "WS2.Update.PairedRelease",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2PairedReleaseTest::RunTest(const FString& Parameters)
{
	using namespace WS2Update;
	const FString Hash = FString::ChrN(64, TEXT('a'));
	const FString Url = TEXT("https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/");
	const auto Asset = [&Hash, &Url](const TCHAR* Name)
	{
		return FString::Printf(TEXT(R"({"name":"%s","size":42,"digest":"sha256:%s","browser_download_url":"%sdownload/v1.2.0/%s"})"),
			Name, *Hash, *Url, Name);
	};
	const FString Feed = FString::Printf(TEXT(R"([{"tag_name":"v1.2.0","html_url":"%stag/v1.2.0","assets":[%s,%s]},
		{"tag_name":"v1.3.0","html_url":"%stag/v1.3.0","assets":[]}])"),
		*Url, *Asset(TEXT("WiesbadenSurvivors2-1.2.0-Windows-x64.zip")),
		*Asset(TEXT("WiesbadenSurvivors2-1.2.0-Android-arm64.apk")), *Url);
	TArray<FRelease> Releases;
	FRelease Result;
	FString Error;
	TestTrue(TEXT("paired feed parses"), ParseReleases(Feed, Releases, Error));
	TestTrue(TEXT("an incomplete newer upload is skipped"), SelectNewest(Releases, TEXT("1.1.0"), Result, true));
	TestEqual(TEXT("latest complete pair"), Result.Tag, FString(TEXT("v1.2.0")));
	TestEqual(TEXT("digest is retained"), Result.Android.Sha256, Hash);
	TestTrue(TEXT("legacy notice can still show an incomplete release"), SelectNewest(Releases, TEXT("0.6.0"), Result));
	TestEqual(TEXT("legacy latest tag"), Result.Tag, FString(TEXT("v1.3.0")));
	Releases.Reset();
	TestTrue(TEXT("wrong origin feed parses"), ParseReleases(
		Feed.Replace(TEXT("github.com/chaotiKKK/"), TEXT("github.com/another-owner/")), Releases, Error));
	TestFalse(TEXT("files from another GitHub repository are rejected"), SelectNewest(Releases, TEXT("1.1.0"), Result, true));

	const auto SizedAsset = [&Hash, &Url](const TCHAR* Name, int64 Size)
	{
		return FString::Printf(TEXT(R"({"name":"%s","size":%lld,"digest":"sha256:%s","browser_download_url":"%sdownload/v1.2.0/%s"})"),
			Name, Size, *Hash, *Url, Name);
	};
	const TCHAR* const DeltaName = TEXT("WiesbadenSurvivors2-1.1.0-to-1.2.0-Windows-x64-delta.zip");
	const FString DeltaFeed = FString::Printf(TEXT(R"([{"tag_name":"v1.2.0","html_url":"%stag/v1.2.0","assets":[%s,%s,%s]}])"),
		*Url, *Asset(TEXT("WiesbadenSurvivors2-1.2.0-Windows-x64.zip")),
		*Asset(TEXT("WiesbadenSurvivors2-1.2.0-Android-arm64.apk")), *SizedAsset(DeltaName, 20));
	TestTrue(TEXT("delta feed parses"), ParseReleases(DeltaFeed, Releases, Error));
	TestEqual(TEXT("delta asset is kept beside the full pair"), Releases.Num(), 1);
	if (Releases.Num() == 1)
	{
		Result = Releases[0];
		TestEqual(TEXT("delta asset name"), Result.WindowsDelta.Name, FString(DeltaName));
		TestEqual(TEXT("delta base version"), Result.WindowsDeltaBaseVersion, FString(TEXT("1.1.0")));
		const FPackage* Delta = SelectWindowsDelta(Result, TEXT("1.1.0"));
		const FPackage* Prefixed = SelectWindowsDelta(Result, TEXT("v1.1.0"));
		TestTrue(TEXT("matching base selects the delta"), Delta && Delta->Name == DeltaName && Delta->Size == 20);
		TestTrue(TEXT("tag prefix still matches the base"), Prefixed && Prefixed->Name == DeltaName);
		TestFalse(TEXT("other base versions get the full package"), SelectWindowsDelta(Result, TEXT("1.0.0")) != nullptr);
		TestFalse(TEXT("current target does not select a delta"), SelectWindowsDelta(Result, TEXT("1.2.0")) != nullptr);
		TestFalse(TEXT("unknown base strings do not match"), SelectWindowsDelta(Result, TEXT("1.1")) != nullptr);
	}
	const FString LargeDelta = FString::Printf(TEXT(R"([{"tag_name":"v1.2.0","html_url":"%stag/v1.2.0","assets":[%s,%s,%s]}])"),
		*Url, *Asset(TEXT("WiesbadenSurvivors2-1.2.0-Windows-x64.zip")),
		*Asset(TEXT("WiesbadenSurvivors2-1.2.0-Android-arm64.apk")), *SizedAsset(DeltaName, 50));
	TestTrue(TEXT("large delta feed parses"), ParseReleases(LargeDelta, Releases, Error));
	if (Releases.Num() == 1)
	{
		TestFalse(TEXT("a delta larger than the full archive is ignored"), SelectWindowsDelta(Releases[0], TEXT("1.1.0")) != nullptr);
	}
	const FString BadBase = FString::Printf(TEXT(R"([{"tag_name":"v1.2.0","html_url":"%stag/v1.2.0","assets":[%s]}])"),
		*Url, *SizedAsset(TEXT("WiesbadenSurvivors2-nightly-to-1.2.0-Windows-x64-delta.zip"), 20));
	TestTrue(TEXT("bad base feed parses"), ParseReleases(BadBase, Releases, Error));
	if (Releases.Num() == 1)
	{
		TestTrue(TEXT("unparsable delta base is ignored"), Releases[0].WindowsDelta.Name.IsEmpty());
	}
	return true;
}

#endif
