@echo off
rem MKHOST.BAT Version 2 - DOOMHOST.EXE mit Open Watcom (16 Bit, Modell small)
rem small: iserver uebertraegt Dateizeiger als 2 Byte (wie Microsoft C 5.1)
rem V2: -k16384 = 16 KB Stack wie im INMOS-Makefile (/F 4000). Boot() legt
rem     8 KB auf den Stack; mit dem Watcom-Standardstack lief er ueber.
wcl -ms -ox -k16384 -dMSDOS -dMSC -dBOARD_ID=1 -fe=doomhost.exe iserver.c filec.c hostc.c serverc.c msdosc.c wlink.c doomvga.c
