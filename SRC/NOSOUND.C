/* NOSOUND.C Version 1, 2026-11-26 (DOOM V14) - Ersatz fuer S_SOUND.C,
   I_SOUND.C, I_CDMUS.C und SOUNDS.C.
   Warum: Der Transputer hat kein Soundgeraet. Der Profiler (V12) zeigte
   zwar nur 0,05 % Rechenzeit im Sound-Code, aber die vier Module belegten
   Programmspeicher (der vom Zonenspeicher abgeht) und Startzeit. Gewuenscht
   vom Nutzer: Sound-Bibliothek und -Funktionen entfernen.
   Was bleibt: leere Funktionen mit denselben Namen und Parametern, damit die
   aufrufenden Module (P_*, G_GAME, M_MENU, D_MAIN, F_FINALE, WI_STUFF,
   ST_STUFF, HU_STUFF, P_SETUP) unveraendert bleiben, und die Variablen,
   die D_MAIN/M_MENU an die Konfiguration binden bzw. anzeigen.
   Die Lautstaerke im Menue laesst sich weiter einstellen (ohne Wirkung).
*/
#include "DOOMTYPE.H"
#include "S_SOUND.H"
#include "I_SOUND.H"

int sfxVolume = 8;          /* M_MENU (Regler), D_MAIN (Konfiguration) */
int musicVolume = 8;
int snd_channels = 8;       /* D_MAIN (Konfiguration) */

void S_Init(int sfxvol, int musicvol) { (void) sfxvol; (void) musicvol; }
void S_Shutdown(void) { }
void S_Start(void) { }
void S_StartSound(void *origin, int sound_id) { (void) origin; (void) sound_id; }
void S_StopSound(mobj_t *origin) { (void) origin; }
void S_StartMusic(int music_id) { (void) music_id; }
void S_ChangeMusic(int music_id, int looping) { (void) music_id; (void) looping; }
boolean S_MusicPlaying(void) { return false; }
void S_StopMusic(void) { }
void S_PauseSound(void) { }
void S_ResumeSound(void) { }
void S_UpdateSounds(mobj_t *listener) { (void) listener; }
void S_SetMusicVolume(int volume) { (void) volume; }
void S_SetSfxVolume(int volume) { (void) volume; }

void I_InitSound(boolean use_sfx_prefix) { (void) use_sfx_prefix; }
void I_InitMusic(void) { }
void I_BindSoundVariables(void) { }
