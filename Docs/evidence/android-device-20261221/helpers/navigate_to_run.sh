#!/bin/bash
# Waits for the acceptance script to install the branch APK and launch it,
# then navigates Title -> Einzelspieler -> Figur bestaetigen -> Einzelspieler starten.
ADB=/c/Users/HP/AppData/Local/Android/Sdk/platform-tools/adb.exe
S=f030379a
E=D:/WS2-FamilyFriendsBeta-1.1.23/Docs/evidence/android-device-20261221
SAV=files/UnrealGame/WiesbadenSurvivors2/WiesbadenSurvivors2/Saved/SaveGames
PKG=de.wiesbadensurvivors.ws2
OLD_PID=$($ADB -s $S shell pidof $PKG | tr -d '\r')
echo "old_pid=$OLD_PID at $(date +%T)"
PID=""
for i in $(seq 1 600); do
  CUR=$($ADB -s $S shell pidof $PKG | tr -d '\r')
  if [ -n "$CUR" ] && [ "$CUR" != "$OLD_PID" ]; then
    VER=$($ADB -s $S shell "dumpsys package $PKG | grep versionName" | tr -d '\r')
    case "$VER" in
      *1.1.54*) PID="$CUR"; break ;;
    esac
  fi
  sleep 2
done
echo "new_pid=$PID at $(date +%T)"
if [ -z "$PID" ]; then echo "NO_PID"; exit 1; fi
$ADB -s $S shell "run-as $PKG sha256sum $SAV/WS2SoloRun.sav $SAV/WS2SoloRunBackup.sav $SAV/WS2Profile.sav" | tr -d '\r' > "$E/saves_after_update.sha256"
echo "saves captured at $(date +%T)"
sleep 30
$ADB -s $S exec-out screencap -p > "$E/phone/02_title_after_update.png"
echo "title shot at $(date +%T)"
$ADB -s $S shell "input touchscreen tap 970 1050"
sleep 4
$ADB -s $S exec-out screencap -p > "$E/phone/03_solo_lobby.png"
echo "lobby shot at $(date +%T)"
$ADB -s $S shell "input touchscreen tap 1590 1405"
sleep 4
$ADB -s $S exec-out screencap -p > "$E/phone/04_solo_confirm.png"
echo "confirm shot at $(date +%T)"
$ADB -s $S shell "input touchscreen tap 1910 1365"
sleep 10
$ADB -s $S exec-out screencap -p > "$E/phone/05_run_start.png"
echo "run shot at $(date +%T)"
echo "NAV_DONE at $(date +%T)"
