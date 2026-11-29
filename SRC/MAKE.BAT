@echo off
rem MKV22.BAT Version 1, 2026-11-28 - V22 bauen:
rem  - M_CONFIG.C: Spielstaende ins aktuelle Verzeichnis (statt ./.savegame/)
rem  - M_MISC.C:   M_TempFile im aktuellen Verzeichnis (statt /tmp)
rem  - G_GAME.C:   4-KByte-Puffer beim Laden/Speichern (setvbuf)
rem  - DG_TRANS.C: nur Versionskennung V22
rem Dazu DOOMHOST Version 5 (Taste +): im Ordner HOST MKHOST.BAT aufrufen.
rem Voraussetzung: SETICC.BAT aufgerufen, V21 schon gebaut.
echo === G_GAME
call icc g_game.c /ta /fs /o g_game.tco
echo === M_CONFIG
call icc m_config.c /ta /fs /o m_config.tco
echo === M_MISC
call icc m_misc.c /ta /fs /o m_misc.tco
echo === DG_TRANS
call icc dg_trans.c /ta /fs /o dg_trans.tco
call mkdoom link
echo Fertig. Start:  doomhost /sb doom.btl -iwad doom1.wad -lowres -nowipe
