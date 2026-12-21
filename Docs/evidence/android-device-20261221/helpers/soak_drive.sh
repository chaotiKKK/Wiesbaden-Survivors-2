#!/bin/bash
# Keeps the solo run moving during the 30-minute soak and records Perf.json samples.
ADB=/c/Users/HP/AppData/Local/Android/Sdk/platform-tools/adb.exe
S=f030379a
PKG=de.wiesbadensurvivors.ws2
PERF=files/UnrealGame/WiesbadenSurvivors2/WiesbadenSurvivors2/Saved/WS2/Perf.json
T=/c/Users/HP/AppData/Local/Temp/ws2phone
SERIES=D:/WS2-FamilyFriendsBeta-1.1.23/Build/rank9-device-20261221/perf_series.jsonl
END=$(( $(date +%s) + ${1:-1900} ))
i=0
while [ "$(date +%s)" -lt "$END" ]; do
  ts=$(date +%H:%M:%S)
  js=$($ADB -s $S shell "run-as $PKG cat $PERF" 2>/dev/null | tr -d '\r' | tr '\n' ' ')
  printf '%s\t%s\n' "$ts" "$js" >> "$SERIES"
  if [ $((i % 6)) -eq 0 ]; then
    $ADB -s $S exec-out screencap -p > "$T/probe_full.png" 2>/dev/null
    ffmpeg -y -loglevel error -i "$T/probe_full.png" -vf "scale=900:-1" -q:v 5 "$T/probe_$i.jpg" 2>/dev/null
  fi
  case $((i % 4)) in
    0) $ADB -s $S shell "input swipe 480 1150 560 1050 2800" ;;
    1) $ADB -s $S shell "input swipe 520 1090 440 1190 2800" ;;
    2) $ADB -s $S shell "input swipe 480 1090 560 1190 2800" ;;
    3) $ADB -s $S shell "input swipe 520 1150 440 1050 2800" ;;
  esac
  i=$((i+1))
  sleep 6
done
echo "SOAK_DRIVE_DONE i=$i at $(date +%T)" > "$T/soak_drive_done.txt"
