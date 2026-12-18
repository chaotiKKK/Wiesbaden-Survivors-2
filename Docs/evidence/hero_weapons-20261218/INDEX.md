# Belege: Drei weitere heldengebundene Zweitwaffen (18. Dezember 2026)

Stand: finaler Editor-Build nach dem Laden-/HUD-Layoutfix.

- `build_editor.txt`: `RELEASE_BUILD_OK` (Editor-Build, Step `editor`, Exit 0).
- `automation_full.log`: kompletter Lauf `Automation RunTests WS2.` (141 Success, 0 Fail).
- `automation_tests.txt`: alle `Test Completed`-Zeilen (141 Success, 0 Fail).
- `automation_hero_weapons.txt`: Auszug `WS2.Gameplay.HeroWeapons` und Zaehler.
- `python_tests.txt`: `python -m unittest discover -s Tools -p "test_*.py"` (242 Tests, OK, skipped=1).
- `focused_tests.txt`: `test_muzzle_proof` + `test_melee_balance_data` (21 Tests OK).
- `release_flow.txt`: `test_release_flow` (75 Tests OK).
- `weapon_balance.txt`: `PASS 48 weapons, 240 tiers`.
- `check_cpp_balance.txt`: `balanced`.
- `check_wave_balance.txt`: Wellen-/Datenpruefung, Exit 0.
- `docs_check.txt`: `DOC_ARTIFACTS_OK`.
- `diff_check.txt`: `git diff --check`, Exit 0 (nur CRLF-Hinweise).
- `muzzle_check.txt`: `MUZZLE_PROOF_OK weapons=48/48 chains=3/3 fused=5/5 shots=65/65 stream_counts=3x2 live_samples=10 live_max_streams=2 live_max_start_delta=2.408 live_max_tip_delta=0.000`.
- `muzzle_proof.log`: frisches Proof-Log des finalen WARP-Laufs (48 WEAPON-, 65 SHOT-Zeilen).
- `muzzle_new_weapons.txt`: Zeilen `idx=45/46/47 fired=1` und die zugehoerigen SHOT-Zeilen.
- `muzzle_run_summary.txt`: Kommando, Exit 0, Ergebniszeile, Umfang.
- `muzzle_shots/`: `weapon-45-leonidas_schaumfaecher.png`, `weapon-46-david_goliathschleuder.png`, `weapon-47-petra_ruestungsbrecher.png`, `live-two-hoses.png`.
- `hud_shots/`: je Held (`david`, `petra`, `leonidas`) Vollbild-Laden (`*_shop.png`), Ladenpanel (`*_shop_panel.png`), Kartenausschnitt (`*_shop_card.png`), HUD-Vollbild (`*_hud.png`), HUD-Ausschnitt (`*_hud_left.png`) und Log-Auszug (`*_log_excerpt.txt`); dazu `hud_run_summary.txt` mit Kommando, Exit 0, Kauf- und HUD-Nachweis.

Alle Laeufe ohne Aenderung an Tag `v1.1.43`, `Dist/Release-1.1.43` oder veroeffentlichten Paketen.
