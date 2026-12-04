@echo off
rem MKDOOM.BAT Version 3 - Doom fuer den Transputer uebersetzen und binden
rem V3 2026-12-04: Stand DOOM V22 - baut ALLE Module neu (komplette
rem     Neuuebersetzung statt MKV22.BAT, das nur die V22-Dateien uebersetzt).
rem     Modulliste unveraendert und vollstaendig: enthaelt DRAWINT (V17,
rem     steht in DOOM.LNK als erstes Modul -> internes RAM), NOSOUND (V14);
rem     ilink /s = STOP-Modus (V11). Testprogramme ASMTEST, WS* gehoeren
rem     nicht dazu. Benoetigt DOOM.LNK aus diesem Paket.
rem V2: /fs = arithmetisches Rechtsschieben (Vorzeichen bleibt). Ohne /fs
rem     schiebt der INMOS-Compiler Nullen nach: aus negativen Werten werden
rem     positive (Fehler: Boden unsichtbar). Doom braucht das ueberall.
rem Voraussetzung: SETICC.BAT aufgerufen (ISEARCH, IBOARDSIZE, PATH)
rem Aufruf: MKDOOM        alle Dateien uebersetzen, dann binden
rem         MKDOOM LINK   nur binden (nach Aenderung einzelner Dateien:
rem                       vorher  icc DATEI.c /ta /fs /o DATEI.tco)
if "%1"=="LINK" goto link
if "%1"=="link" goto link
echo === AM_MAP.C
call icc am_map.c /ta /fs /o am_map.tco
echo === COMPAT.C
call icc compat.c /ta /fs /o compat.tco
echo === DG_TRANS.C
call icc dg_trans.c /ta /fs /o dg_trans.tco
echo === DOOMDEF.C
call icc doomdef.c /ta /fs /o doomdef.tco
echo === DOOMGEN.C
call icc doomgen.c /ta /fs /o doomgen.tco
echo === DOOMSTAT.C
call icc doomstat.c /ta /fs /o doomstat.tco
echo === DRAWINT.C
call icc drawint.c /ta /fs /o drawint.tco
echo === DSTRINGS.C
call icc dstrings.c /ta /fs /o dstrings.tco
echo === DUMMY.C
call icc dummy.c /ta /fs /o dummy.tco
echo === D_EVENT.C
call icc d_event.c /ta /fs /o d_event.tco
echo === D_ITEMS.C
call icc d_items.c /ta /fs /o d_items.tco
echo === D_IWAD.C
call icc d_iwad.c /ta /fs /o d_iwad.tco
echo === D_LOOP.C
call icc d_loop.c /ta /fs /o d_loop.tco
echo === D_MAIN.C
call icc d_main.c /ta /fs /o d_main.tco
echo === D_MODE.C
call icc d_mode.c /ta /fs /o d_mode.tco
echo === D_NET.C
call icc d_net.c /ta /fs /o d_net.tco
echo === F_FINALE.C
call icc f_finale.c /ta /fs /o f_finale.tco
echo === F_WIPE.C
call icc f_wipe.c /ta /fs /o f_wipe.tco
echo === G_GAME.C
call icc g_game.c /ta /fs /o g_game.tco
echo === HU_LIB.C
call icc hu_lib.c /ta /fs /o hu_lib.tco
echo === HU_STUFF.C
call icc hu_stuff.c /ta /fs /o hu_stuff.tco
echo === INFO.C
call icc info.c /ta /fs /o info.tco
echo === I_ENDOOM.C
call icc i_endoom.c /ta /fs /o i_endoom.tco
echo === I_INPUT.C
call icc i_input.c /ta /fs /o i_input.tco
echo === I_JOYSTK.C
call icc i_joystk.c /ta /fs /o i_joystk.tco
echo === I_SYSTEM.C
call icc i_system.c /ta /fs /o i_system.tco
echo === I_TIMER.C
call icc i_timer.c /ta /fs /o i_timer.tco
echo === I_VIDEO.C
call icc i_video.c /ta /fs /o i_video.tco
echo === MEMIO.C
call icc memio.c /ta /fs /o memio.tco
echo === M_ARGV.C
call icc m_argv.c /ta /fs /o m_argv.tco
echo === M_BBOX.C
call icc m_bbox.c /ta /fs /o m_bbox.tco
echo === M_CHEAT.C
call icc m_cheat.c /ta /fs /o m_cheat.tco
echo === M_CONFIG.C
call icc m_config.c /ta /fs /o m_config.tco
echo === M_CONTRL.C
call icc m_contrl.c /ta /fs /o m_contrl.tco
echo === M_FIXED.C
call icc m_fixed.c /ta /fs /o m_fixed.tco
echo === M_MENU.C
call icc m_menu.c /ta /fs /o m_menu.tco
echo === M_MISC.C
call icc m_misc.c /ta /fs /o m_misc.tco
echo === M_RANDOM.C
call icc m_random.c /ta /fs /o m_random.tco
echo === NOSOUND.C
call icc nosound.c /ta /fs /o nosound.tco
echo === P_CEILNG.C
call icc p_ceilng.c /ta /fs /o p_ceilng.tco
echo === P_DOORS.C
call icc p_doors.c /ta /fs /o p_doors.tco
echo === P_ENEMY.C
call icc p_enemy.c /ta /fs /o p_enemy.tco
echo === P_FLOOR.C
call icc p_floor.c /ta /fs /o p_floor.tco
echo === P_INTER.C
call icc p_inter.c /ta /fs /o p_inter.tco
echo === P_LIGHTS.C
call icc p_lights.c /ta /fs /o p_lights.tco
echo === P_MAP.C
call icc p_map.c /ta /fs /o p_map.tco
echo === P_MAPUTL.C
call icc p_maputl.c /ta /fs /o p_maputl.tco
echo === P_MOBJ.C
call icc p_mobj.c /ta /fs /o p_mobj.tco
echo === P_PLATS.C
call icc p_plats.c /ta /fs /o p_plats.tco
echo === P_PSPR.C
call icc p_pspr.c /ta /fs /o p_pspr.tco
echo === P_SAVEG.C
call icc p_saveg.c /ta /fs /o p_saveg.tco
echo === P_SETUP.C
call icc p_setup.c /ta /fs /o p_setup.tco
echo === P_SIGHT.C
call icc p_sight.c /ta /fs /o p_sight.tco
echo === P_SPEC.C
call icc p_spec.c /ta /fs /o p_spec.tco
echo === P_SWITCH.C
call icc p_switch.c /ta /fs /o p_switch.tco
echo === P_TELEPT.C
call icc p_telept.c /ta /fs /o p_telept.tco
echo === P_TICK.C
call icc p_tick.c /ta /fs /o p_tick.tco
echo === P_USER.C
call icc p_user.c /ta /fs /o p_user.tco
echo === R_BSP.C
call icc r_bsp.c /ta /fs /o r_bsp.tco
echo === R_DATA.C
call icc r_data.c /ta /fs /o r_data.tco
echo === R_DRAW.C
call icc r_draw.c /ta /fs /o r_draw.tco
echo === R_MAIN.C
call icc r_main.c /ta /fs /o r_main.tco
echo === R_PLANE.C
call icc r_plane.c /ta /fs /o r_plane.tco
echo === R_SEGS.C
call icc r_segs.c /ta /fs /o r_segs.tco
echo === R_SKY.C
call icc r_sky.c /ta /fs /o r_sky.tco
echo === R_THINGS.C
call icc r_things.c /ta /fs /o r_things.tco
echo === SHA1.C
call icc sha1.c /ta /fs /o sha1.tco
echo === STATDUMP.C
call icc statdump.c /ta /fs /o statdump.tco
echo === ST_LIB.C
call icc st_lib.c /ta /fs /o st_lib.tco
echo === ST_STUFF.C
call icc st_stuff.c /ta /fs /o st_stuff.tco
echo === TABLES.C
call icc tables.c /ta /fs /o tables.tco
echo === V_VIDEO.C
call icc v_video.c /ta /fs /o v_video.tco
echo === WI_STUFF.C
call icc wi_stuff.c /ta /fs /o wi_stuff.tco
echo === W_CHKSUM.C
call icc w_chksum.c /ta /fs /o w_chksum.tco
echo === W_FILE.C
call icc w_file.c /ta /fs /o w_file.tco
echo === W_FSTDC.C
call icc w_fstdc.c /ta /fs /o w_fstdc.tco
echo === W_MAIN.C
call icc w_main.c /ta /fs /o w_main.tco
echo === W_WAD.C
call icc w_wad.c /ta /fs /o w_wad.tco
echo === Z_ZONE.C
call icc z_zone.c /ta /fs /o z_zone.tco
:link
echo === Binden
call ilink /f doom.lnk /ta /s /o doom.lku
echo === Bootfaehig machen
call icollect doom.lku /t /o doom.btl
echo Fertig. Start mit:  doomhost /sb doom.btl -iwad doom1.wad
