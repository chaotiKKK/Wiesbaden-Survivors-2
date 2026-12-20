"""Contract tests for opening a verified APK in the Android package installer."""

from __future__ import annotations

import io
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET
import zipfile
from pathlib import Path
from unittest.mock import patch

TOOLS = Path(__file__).resolve().parent
ROOT = TOOLS.parent
if str(TOOLS) not in sys.path:
    sys.path.insert(0, str(TOOLS))

import package_android  # noqa: E402
UPL = ROOT / "Source/WS2Gameplay/Android/WS2StudioSplash_UPL.xml"
PATHS = ROOT / "Source/WS2Gameplay/Android/res/xml/ws2_update_paths.xml"
SERVICE = ROOT / "Source/WS2Gameplay/Private/WS2UpdateService.cpp"


class AndroidUpdateInstallContractTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.tree = ET.parse(UPL)
        cls.raw = UPL.read_text(encoding="utf-8")
        cls.java = "\n".join(node.text or "" for node in cls.tree.getroot().iter("insert"))

    def test_manifest_requests_install_and_declares_a_private_provider(self) -> None:
        self.assertIn("android.permission.REQUEST_INSTALL_PACKAGES", self.raw)
        self.assertIn("androidx.core.content.FileProvider", self.raw)
        self.assertIn("${applicationId}.ws2update", self.raw)
        self.assertIn('android:exported="false"', self.raw)
        self.assertIn('android:grantUriPermissions="true"', self.raw)
        self.assertIn('android:resource="@xml/ws2_update_paths"', self.raw)
        self.assertIn("res/xml/ws2_update_paths.xml", self.raw)

    def test_provider_exposes_only_the_update_folder(self) -> None:
        paths = ET.parse(PATHS).getroot()
        exposed = {(node.tag, node.attrib.get("path")) for node in paths}
        self.assertEqual(exposed, {("external-files-path", "Updates/"),
                                  ("files-path", "Updates/")})

    def test_installer_gets_a_content_uri_with_a_temporary_read_grant(self) -> None:
        self.assertIn("FileProvider.getUriForFile", self.java)
        self.assertIn('getPackageName() + ".ws2update"', self.java)
        self.assertIn("Intent.ACTION_VIEW", self.java)
        self.assertIn('"application/vnd.android.package-archive"', self.java)
        self.assertIn("FLAG_GRANT_READ_URI_PERMISSION", self.java)
        self.assertIn("ClipData.newRawUri", self.java)
        self.assertNotIn("file://", self.java)

    def test_gate_checks_identity_version_code_and_signing_key(self) -> None:
        self.assertIn("getPackageArchiveInfo", self.java)
        self.assertIn("getPackageName().equals(candidate.packageName)", self.java)
        self.assertIn("ws2UpdateVersionCode(candidate) <= ws2UpdateVersionCode(installed)", self.java)
        self.assertIn("ws2UpdateSignerSet", self.java)
        self.assertIn("candidateSigners.equals(installedSigners)", self.java)
        self.assertIn("getApkContentsSigners", self.java)
        self.assertIn("getSigningCertificateHistory", self.java)
        self.assertIn("GET_SIGNING_CERTIFICATES", self.java)
        self.assertIn("GET_SIGNATURES", self.java)

    def test_installer_only_accepts_the_apps_update_folder(self) -> None:
        self.assertIn("ws2IsUpdatePath", self.java)
        self.assertIn("getExternalFilesDir(null)", self.java)
        self.assertIn("getFilesDir()", self.java)
        self.assertIn("getCanonicalPath()", self.java)
        self.assertIn("!ws2IsUpdatePath(path)", self.java)

    def test_permission_return_and_resume_recheck_the_pending_package(self) -> None:
        self.assertIn("ws2CheckUpdatePackage(path, pendingName)", self.java)

    def test_unknown_sources_permission_opens_settings_and_retries(self) -> None:
        self.assertIn("canRequestPackageInstalls", self.java)
        self.assertIn("ACTION_MANAGE_UNKNOWN_APP_SOURCES", self.java)
        self.assertIn('android.net.Uri.parse("package:" + getPackageName())', self.java)
        self.assertIn("WS2_UPDATE_INSTALL_PERMISSION_REQUEST", self.java)
        self.assertIn("ws2FinishUpdateInstallPermission", self.java)
        self.assertIn("Installation bleibt gesperrt", self.java)

    def test_cancel_error_and_resume_paths_are_kept(self) -> None:
        self.assertIn("ActivityNotFoundException", self.java)
        self.assertIn("ws2SaveVerifiedApk(path, name)", self.java)
        self.assertIn("REQUEST_INSTALL_PACKAGES", self.raw)
        self.assertIn("ws2ResumeUpdateInstall", self.java)
        self.assertIn("ws2UpdateInstallPrefs", self.java)
        self.assertIn("WS2_UPDATE_INSTALL_SETTINGS", self.java)
        self.assertIn('outState.putString("ws2UpdateInstallPath"', self.java)
        self.assertIn('savedInstanceState.getString("ws2UpdateInstallPath")', self.java)

    def test_cpp_uses_the_install_entry_point_and_keeps_windows_behaviour(self) -> None:
        service = SERVICE.read_text(encoding="utf-8")
        self.assertIn('"AndroidThunkJava_WS2InstallUpdate", "(Ljava/lang/String;Ljava/lang/String;)I"',
                      service)
        self.assertIn("FJavaWrapper::CallIntMethod", service)
        self.assertIn("FPlatformProcess::ExploreFolder", service)
        self.assertIn('"UPDATE ÖFFNEN"', service)
        self.assertIn('"UPDATE INSTALLIEREN"', service)

    def test_android_update_download_needs_an_explicit_tap(self) -> None:
        service = SERVICE.read_text(encoding="utf-8")
        consent = (ROOT / "Source/WS2Gameplay/Private/WS2UpdateConsent.h").read_text(encoding="utf-8")
        self.assertIn('"HERUNTERLADEN"', service)
        self.assertIn("WS2UpdateConsent::CanAutoStart", service)
        self.assertIn("WS2UpdateConsent::SelectAction", service)
        self.assertIn("WS2UpdateConsent::PendingLabel", service)
        self.assertIn("WS2 UPDATE download waiting reason=consent", service)
        self.assertIn("Download über WLAN empfohlen.", consent)

    def test_android_update_checks_free_space_and_cleans_stale_partials(self) -> None:
        service = SERVICE.read_text(encoding="utf-8")
        storage = (ROOT / "Source/WS2Gameplay/Private/WS2UpdateStorage.h").read_text(encoding="utf-8")
        resume = (ROOT / "Source/WS2Gameplay/Private/WS2UpdateResume.h").read_text(encoding="utf-8")
        config = (ROOT / "Config/DefaultGame.ini").read_text(encoding="utf-8")
        self.assertIn("FPlatformMisc::GetDiskTotalAndFreeSpace", service)
        self.assertIn("WS2UpdateStorage::EvaluateDownload", service)
        self.assertIn("WS2UpdateStorage::CleanupStalePartials", service)
        self.assertIn("WS2UpdateStorage::InsufficientSpaceLabel", service)
        self.assertIn("WS2 UPDATE download blocked reason=storage", service)
        self.assertIn('GConfig->GetInt64(TEXT("WS2.Update"), TEXT("PartReserveBytes")', service)
        self.assertIn("PartReserveBytes=16777216", config)
        self.assertIn("PartialFileName", storage)
        self.assertIn("PartialFileName", resume)

    def test_brandmauer_banner_uses_the_dynamic_action_label(self) -> None:
        screen = (ROOT / "Source/WS2Gameplay/Private/WS2BrandmauerScreen.cpp").read_text(encoding="utf-8")
        header = (ROOT / "Source/WS2Gameplay/Public/WS2BrandmauerScreen.h").read_text(encoding="utf-8")
        controller = (ROOT / "Source/WS2Gameplay/Private/WS2PlayerController.cpp").read_text(encoding="utf-8")
        self.assertNotIn('BannerButton(TEXT("UPDATE ÖFFNEN")', screen)
        self.assertIn("BannerButton(UpdateActionLabel, OpenAction, true)", screen)
        self.assertIn("UpdateActionLabel(UpdateActions.ActionLabel)", screen)
        self.assertIn("TAttribute<FText> ActionLabel;", header)
        self.assertIn("UpdateActions.ActionLabel = TAttribute<FText>::CreateLambda", controller)
        self.assertIn("Service->GetActionLabel()", controller)

    def test_release_gate_starts_with_the_next_version_and_can_be_overridden(self) -> None:
        source = (ROOT / "Tools/check_android_release.py").read_text(encoding="utf-8")
        self.assertIn("package_android.installer_required(version, args.require_installer)", source)
        self.assertFalse(package_android.installer_required("1.1.12"))
        self.assertFalse(package_android.installer_required("1.1.9"))
        self.assertTrue(package_android.installer_required("1.1.13"))
        self.assertTrue(package_android.installer_required("1.2.0"))
        self.assertTrue(package_android.installer_required("1.1.12", True))
        self.assertFalse(package_android.installer_required("1.1.13", False))

    def test_check_android_release_exposes_the_gate_override(self) -> None:
        result = subprocess.run(
            [sys.executable, str(ROOT / "Tools/check_android_release.py"), "--help"],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("--require-installer", result.stdout)
        self.assertIn("--no-require-installer", result.stdout)
        self.assertIn("1.1.13", result.stdout)

    def test_embedded_java_compiles_against_the_android_api(self) -> None:
        """Catch Java syntax and API mistakes without a full UE Android build."""
        sdk = Path(os.environ.get("ANDROID_HOME") or os.environ.get("ANDROID_SDK_ROOT")
                   or Path(os.environ.get("LOCALAPPDATA", "")) / "Android/Sdk")
        jars = (sorted((sdk / "platforms").glob("android-*/android.jar"),
                       key=lambda path: [int(part) for part in re.findall(r"\d+", path.parent.name)])
                if (sdk / "platforms").is_dir() else [])
        javac = (package_android.find_java_home(None) / "bin/javac.exe"
                 if package_android.find_java_home(None) else None)
        if javac is None or not javac.is_file():
            javac = Path(shutil.which("javac") or "")
        if not jars or not javac.is_file():
            self.skipTest("Android SDK and JDK are required for the Java compile check")

        def section(name: str) -> str:
            node = self.tree.getroot().find(name)
            return "".join((item.text or "") for item in node.iter("insert"))

        body = section("gameActivityClassAdditions")
        body += "\nvoid __checkCreate(android.os.Bundle savedInstanceState) {\n" + section("gameActivityOnCreateAdditions") + "\n}\n"
        body += "\nvoid __checkSave(android.os.Bundle outState) {\n" + section("gameActivityOnSaveInstanceStateAdditions") + "\n}\n"
        body += "\nvoid __checkResume() {\n" + section("gameActivityOnResumeAdditions") + "\n}\n"
        body += "\nvoid __checkResult(int requestCode, int resultCode, android.content.Intent data) {\n"
        body += section("gameActivityOnActivityResultAdditions") + "\n}\n"

        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            source = root / "src/ws2check/Ws2UplCheck.java"
            source.parent.mkdir(parents=True)
            source.write_text("package ws2check;\npublic class Ws2UplCheck extends android.app.Activity {\n"
                              + body + "\n}\n", encoding="utf-8")
            stub = root / "src/androidx/core/content/FileProvider.java"
            stub.parent.mkdir(parents=True)
            stub.write_text("package androidx.core.content;\n"
                            "public class FileProvider {\n"
                            "  public static android.net.Uri getUriForFile(android.content.Context c, "
                            "String authority, java.io.File file) { return null; }\n"
                            "}\n", encoding="utf-8")
            result = subprocess.run(
                [str(javac), "--release", "8", "-Xlint:-options", "-cp", str(jars[-1]),
                 "-d", str(root / "out"), str(source), str(stub)],
                capture_output=True, text=True,
            )
            self.assertEqual(result.returncode, 0, result.stderr)


class AndroidUpdateApkGateTest(unittest.TestCase):
    def _apk(self, work: Path) -> Path:
        apk = work / "test.apk"
        obb = io.BytesIO()
        with zipfile.ZipFile(obb, "w") as archive:
            archive.writestr("WiesbadenSurvivors2/Content/Paks/Game.pak", b"cooked")
        with zipfile.ZipFile(apk, "w") as archive:
            archive.writestr("lib/arm64-v8a/libUnreal.so", b"native")
            archive.writestr("assets/main.obb.png", obb.getvalue())
        return apk

    def _run(self, permissions: str, manifest_xml: str,
             signer_digest: str = package_android.RELEASE_SIGNER_SHA256, signers: int = 1):
        def run(args, **_kwargs):
            if "badging" in args:
                stdout = ("package: name='de.wiesbadensurvivors.ws2' versionCode='30' versionName='1.1.13'\n"
                          "launchable-activity: name='com.epicgames.unreal.SplashActivity'\n"
                          "uses-permission: name='android.permission.INTERNET'\n"
                          "uses-permission: name='android.permission.CHANGE_WIFI_MULTICAST_STATE'\n"
                          + permissions)
            elif "xmltree" in args:
                stdout = manifest_xml
            else:
                stdout = "Verified using v2 scheme (APK Signature Scheme v2): true\n"
                for index in range(1, signers + 1):
                    stdout += (f"Signer #{index} certificate DN: C=US, O=Android, CN=Android Debug\n"
                               f"Signer #{index} certificate SHA-256 digest: {signer_digest}\n")
            return subprocess.CompletedProcess(args, 0, stdout, "")
        return run

    def test_release_gate_requires_install_permission_and_provider(self) -> None:
        manifest = ('E: provider (line=1)\n'
                    '  A: http://schemas.android.com/apk/res/android:name(0x01010003)='
                    '"androidx.core.content.FileProvider"\n'
                    '  A: http://schemas.android.com/apk/res/android:exported(0x01010010)=false\n'
                    '  A: http://schemas.android.com/apk/res/android:authorities(0x01010018)='
                    '"de.wiesbadensurvivors.ws2.ws2update"\n'
                    '  A: http://schemas.android.com/apk/res/android:grantUriPermissions(0x0101001b)=true\n'
                    '    E: meta-data (line=2)\n'
                    '      A: http://schemas.android.com/apk/res/android:name(0x01010003)='
                    '"android.support.FILE_PROVIDER_PATHS"\n'
                    '      A: http://schemas.android.com/apk/res/android:resource(0x01010025)=@0x7f0e0000\n')
        permission = "uses-permission: name='android.permission.REQUEST_INSTALL_PACKAGES'\n"
        tools = (Path("aapt2"), Path("apksigner.jar"), Path("jdk"), "arm64")
        with tempfile.TemporaryDirectory() as work:
            apk = self._apk(Path(work))
            with patch.object(package_android.subprocess, "run", side_effect=self._run(permission, manifest)):
                info = package_android.verify_apk(apk, *tools, expected_version="1.1.13",
                                                  expected_version_code="30", require_v2=True,
                                                  require_installer=True,
                                                  expected_signer_sha256=package_android.RELEASE_SIGNER_SHA256)
                self.assertEqual(info["package"], "de.wiesbadensurvivors.ws2")
                self.assertEqual(info["signer_sha256"], package_android.RELEASE_SIGNER_SHA256)
            with patch.object(package_android.subprocess, "run", side_effect=self._run("", manifest)):
                with self.assertRaisesRegex(RuntimeError, "REQUEST_INSTALL_PACKAGES"):
                    package_android.verify_apk(apk, *tools, require_installer=True)
            with patch.object(package_android.subprocess, "run", side_effect=self._run(permission, "")):
                with self.assertRaisesRegex(RuntimeError, "FileProvider authority"):
                    package_android.verify_apk(apk, *tools, require_installer=True)
            exposed = manifest.replace(":exported(0x01010010)=false", ":exported(0x01010010)=true")
            with patch.object(package_android.subprocess, "run", side_effect=self._run(permission, exposed)):
                with self.assertRaisesRegex(RuntimeError, "exported=false"):
                    package_android.verify_apk(apk, *tools, require_installer=True)

    def test_release_gate_pins_the_android_signer_certificate(self) -> None:
        tools = (Path("aapt2"), Path("apksigner.jar"), Path("jdk"), "arm64")
        with tempfile.TemporaryDirectory() as work:
            apk = self._apk(Path(work))
            with patch.object(package_android.subprocess, "run",
                              side_effect=self._run("", "", signer_digest=package_android.RELEASE_SIGNER_SHA256.upper())):
                info = package_android.verify_apk(
                    apk, *tools, require_v2=True,
                    expected_signer_sha256=package_android.RELEASE_SIGNER_SHA256)
            self.assertEqual(info["signer_sha256"], package_android.RELEASE_SIGNER_SHA256)
            wrong = "0" * 64
            with patch.object(package_android.subprocess, "run",
                              side_effect=self._run("", "", signer_digest=wrong)):
                with self.assertRaisesRegex(RuntimeError, "signer certificate"):
                    package_android.verify_apk(
                        apk, *tools, require_v2=True,
                        expected_signer_sha256=package_android.RELEASE_SIGNER_SHA256)
            with patch.object(package_android.subprocess, "run",
                              side_effect=self._run("", "", signers=0)):
                with self.assertRaisesRegex(RuntimeError, "exactly one APK signer"):
                    package_android.verify_apk(
                        apk, *tools, require_v2=True,
                        expected_signer_sha256=package_android.RELEASE_SIGNER_SHA256)
            with patch.object(package_android.subprocess, "run",
                              side_effect=self._run("", "", signers=2)):
                with self.assertRaisesRegex(RuntimeError, "exactly one APK signer"):
                    package_android.verify_apk(
                        apk, *tools, require_v2=True,
                        expected_signer_sha256=package_android.RELEASE_SIGNER_SHA256)


    def test_debug_keystore_is_checked_before_the_build(self) -> None:
        pin = package_android.RELEASE_SIGNER_SHA256
        colon = ":".join(pin[i:i + 2] for i in range(0, len(pin), 2)).upper()
        with tempfile.TemporaryDirectory() as work:
            keystore = Path(work) / "debug.keystore"
            keystore.write_bytes(b"keystore")
            output = ("Alias name: androiddebugkey\nOwner: C=US, O=Android, CN=Android Debug\n"
                      f"\t SHA256: {colon}\nSignature algorithm name: SHA256withRSA\n")
            completed = package_android.subprocess.CompletedProcess([], 0, output, "")
            with patch.object(package_android.subprocess, "run", return_value=completed) as run:
                self.assertEqual(package_android.keystore_signer_sha256(keystore, Path("keytool")), pin)
            self.assertIn("-storepass", run.call_args.args[0])
            wrong = package_android.subprocess.CompletedProcess(
                [], 0, "\t SHA256: " + ":".join(["00"] * 32) + "\n", "")
            with patch.object(package_android.subprocess, "run", return_value=wrong):
                with self.assertRaisesRegex(RuntimeError, "does not carry the release certificate"):
                    package_android.keystore_signer_sha256(keystore, Path("keytool"))
            with self.assertRaisesRegex(RuntimeError, "keystore is missing"):
                package_android.keystore_signer_sha256(Path(work) / "missing.keystore", Path("keytool"))


if __name__ == "__main__":
    unittest.main()
