/*
  Previous - dlgSystem.c

  This file is distributed under the GNU General Public License, version 2
  or at your option any later version. Read the file gpl.txt for details.
*/
const char DlgSystem_fileid[] = "Previous dlgSystem.c";

#include "main.h"
#include "configuration.h"
#include "dialog.h"
#include "sdlgui.h"
#include "rom.h"
#include "paths.h"
#include "filename.h"


#define DLGSYS_CUBE030    4
#define DLGSYS_CUBE       5
#define DLGSYS_CUBETURBO  6
#define DLGSYS_SLAB       7
#define DLGSYS_SLABTURBO  8
#define DLGSYS_SLABCOLOR  9

#define DLGSYS_CUSTOMISE  10
#define DLGSYS_RESET      11

#define DLGSYS_CPUCLOCK   14
#define DLGSYS_CPUTYPE    16
#define DLGSYS_FPUTYPE    18
#define DLGSYS_DSPTYPE    20
#define DLGSYS_DSPMEM     22
#define DLGSYS_MEMORY     24
#define DLGSYS_SCSICHIP   26
#define DLGSYS_RTCCHIP    28
#define DLGSYS_NBIC       30
#define DLGSYS_ADB        32
#define DLGSYS_ROM        34

#define DLGSYS_ROMSELECT  35
#define DLGSYS_ROMDEFAULT 36

#define DLGSYS_EXIT       38

/* Variable strings */
static char cpu_clock[16];
static char dsp_memory[16];
static char main_memory[16];
static char rom_version[16];

static SGOBJ systemdlg[] =
{
	{ SGBOX, 0, 0, 0,0, 58,27, NULL },
	{ SGTEXT, 0, 0, 22,1, 14,1, "System options" },
	
	{ SGBOX, 0, 0, 2,3, 25,17, NULL },
	{ SGTEXT, 0, 0, 3,4, 14,1, "Machine type" },
	{ SGRADIOBUT, SG_EXIT, 0, 5,6, 15,1, "NeXT Computer" },
	{ SGRADIOBUT, SG_EXIT, 0, 5,8, 10,1, "NeXTcube" },
	{ SGCHECKBOX, SG_EXIT, 0, 7,9, 7,1, "Turbo" },
	{ SGRADIOBUT, SG_EXIT, 0, 5,11, 13,1, "NeXTstation" },
	{ SGCHECKBOX, SG_EXIT, 0, 7,12, 7,1, "Turbo" },
	{ SGCHECKBOX, SG_EXIT, 0, 7,13, 7,1, "Color" },
	
	{ SGBUTTON, 0, 0, 5,16, 19,1, "Customise" },
	{ SGBUTTON, 0, 0, 5,18, 19,1, "System defaults" },
	
	{ SGTEXT, 0, 0, 30,4, 13,1, "System overview:" },
	{ SGTEXT, 0, 0, 30,6, 13,1, "CPU clock:" },
	{ SGTEXT, 0, 0, 44,6, 13,1, cpu_clock },
	{ SGTEXT, 0, 0, 30,7, 13,1, "CPU type:" },
	{ SGTEXT, 0, 0, 44,7, 13,1, NULL },
	{ SGTEXT, 0, 0, 30,8, 13,1, "FPU type:" },
	{ SGTEXT, 0, 0, 44,8, 13,1, NULL },
	{ SGTEXT, 0, 0, 30,9, 13,1, "DSP type:" },
	{ SGTEXT, 0, 0, 44,9, 13,1, NULL },
	{ SGTEXT, 0, 0, 30,10, 13,1, "DSP memory:" },
	{ SGTEXT, 0, 0, 44,10, 13,1, dsp_memory },
	{ SGTEXT, 0, 0, 30,11, 13,1, "Main memory:" },
	{ SGTEXT, 0, 0, 44,11, 13,1, main_memory },
	{ SGTEXT, 0, 0, 30,12, 13,1, "SCSI chip:" },
	{ SGTEXT, 0, 0, 44,12, 13,1, NULL },
	{ SGTEXT, 0, 0, 30,13, 13,1, "RTC chip:" },
	{ SGTEXT, 0, 0, 44,13, 13,1, NULL },
	{ SGTEXT, 0, 0, 30,14, 13,1, "NBIC:" },
	{ SGTEXT, 0, 0, 44,14, 13,1, NULL },
	{ SGTEXT, 0, 0, 30,15, 13,1, "ADB:" },
	{ SGTEXT, 0, 0, 44,15, 13,1, NULL },
	{ SGTEXT, 0, 0, 30,16, 13,1, "ROM:" },
	{ SGTEXT, 0, 0, 44,16, 13,1, rom_version },
	
	{ SGBUTTON, 0, 0, 30,18, 12,1, "Select" },
	{ SGBUTTON, 0, 0, 43,18, 12,1, "Default" },
	
	{ SGTEXT, 0, 0, 4,21, 13,1, "Changing machine type resets all advanced options." },
	
	{ SGBUTTON, SG_DEFAULT, 0, 18,24, 21,1, "Back to main menu" },
	
	{ SGSTOP, 0, 0, 0,0, 0,0, NULL }
};


/* Helper function to keep GUI updated */
static void DlgSystem_Update(void) {
	/* Update system overview */
	if (ConfigureParams.System.bRealtime) {
		snprintf(cpu_clock, sizeof(cpu_clock), "variable");
	} else {
		snprintf(cpu_clock, sizeof(cpu_clock), "%d MHz", ConfigureParams.System.nCpuFreq);
	}
	switch (ConfigureParams.System.nCpuLevel) {
		case 0:
			systemdlg[DLGSYS_CPUTYPE].txt = "68000"; break;
		case 1:
			systemdlg[DLGSYS_CPUTYPE].txt = "68010"; break;
		case 2:
			systemdlg[DLGSYS_CPUTYPE].txt = "68020"; break;
		case 3:
			systemdlg[DLGSYS_CPUTYPE].txt = "68030"; break;
		case 4:
			systemdlg[DLGSYS_CPUTYPE].txt = "68040"; break;
		default:
			systemdlg[DLGSYS_CPUTYPE].txt = "invalid"; break;
	}
	switch (ConfigureParams.System.n_FPUType) {
		case FPU_NONE:
			systemdlg[DLGSYS_FPUTYPE].txt = "none"; break;
		case FPU_68881:
			systemdlg[DLGSYS_FPUTYPE].txt = "68881"; break;
		case FPU_68882:
			systemdlg[DLGSYS_FPUTYPE].txt = "68882"; break;
		case FPU_CPU:
			systemdlg[DLGSYS_FPUTYPE].txt = "68040"; break;
		default: 
			systemdlg[DLGSYS_FPUTYPE].txt = "invalid"; break;
	}
	switch (ConfigureParams.System.nDSPType) {
		case DSP_TYPE_NONE:
			systemdlg[DLGSYS_DSPTYPE].txt = "none"; break;
		case DSP_TYPE_ACCURATE:
		case DSP_TYPE_EMU:
			systemdlg[DLGSYS_DSPTYPE].txt = "56001"; break;
		default:
			systemdlg[DLGSYS_DSPTYPE].txt = "invalid"; break;
	}
	snprintf(dsp_memory, sizeof(dsp_memory), "%d kB", ConfigureParams.System.bDSPMemoryExpansion?96:24);
	snprintf(main_memory, sizeof(main_memory), "%d MB", Configuration_CheckMemory(ConfigureParams.Memory.nMemoryBankSize));
	switch (ConfigureParams.System.nSCSI) {
		case NCR53C90:
			systemdlg[DLGSYS_SCSICHIP].txt = "NCR53C90"; break;
		case NCR53C90A:
			systemdlg[DLGSYS_SCSICHIP].txt = "NCR53C90A"; break;
		default:
			systemdlg[DLGSYS_SCSICHIP].txt = "invalid"; break;
	}
	switch (ConfigureParams.System.nRTC) {
		case MC68HC68T1:
			systemdlg[DLGSYS_RTCCHIP].txt = "MC68HC68T1"; break;
		case MCCS1850:
			systemdlg[DLGSYS_RTCCHIP].txt = "MCCS1850"; break;
		default:
			systemdlg[DLGSYS_RTCCHIP].txt = "invalid"; break;
	}
	if (ConfigureParams.System.bNBIC) {
		systemdlg[DLGSYS_NBIC].txt = "present";
	} else {
		systemdlg[DLGSYS_NBIC].txt = "none";
	}
	if (ConfigureParams.System.bADB) {
		systemdlg[DLGSYS_ADB].txt = "used";
	} else if (ConfigureParams.System.bTurbo) {
		systemdlg[DLGSYS_ADB].txt = "unused";
	} else {
		systemdlg[DLGSYS_ADB].txt = "none";
	}
	snprintf(rom_version, sizeof(rom_version), "%s", rom_identify());
	
	/* Update controls */
	switch (ConfigureParams.System.nMachineType) {
		case NEXT_CUBE030:
			systemdlg[DLGSYS_CUBE030].state |= SG_SELECTED;
			systemdlg[DLGSYS_CUBE].state &= ~SG_SELECTED;
			systemdlg[DLGSYS_CUBETURBO].state &= ~SG_SELECTED;
			systemdlg[DLGSYS_SLAB].state &= ~SG_SELECTED;
			systemdlg[DLGSYS_SLABCOLOR].state &= ~SG_SELECTED;
			systemdlg[DLGSYS_SLABTURBO].state &= ~SG_SELECTED;
			break;
		case NEXT_CUBE040:
			systemdlg[DLGSYS_CUBE030].state &= ~SG_SELECTED;
			systemdlg[DLGSYS_CUBE].state |= SG_SELECTED;
			if (ConfigureParams.System.bTurbo) {
				systemdlg[DLGSYS_CUBETURBO].state |= SG_SELECTED;
			} else {
				systemdlg[DLGSYS_CUBETURBO].state &= ~SG_SELECTED;
			}
			systemdlg[DLGSYS_SLAB].state &= ~SG_SELECTED;
			systemdlg[DLGSYS_SLABCOLOR].state &= ~SG_SELECTED;
			systemdlg[DLGSYS_SLABTURBO].state &= ~SG_SELECTED;
			break;
		case NEXT_STATION:
			systemdlg[DLGSYS_CUBE030].state &= ~SG_SELECTED;
			systemdlg[DLGSYS_CUBE].state &= ~SG_SELECTED;
			systemdlg[DLGSYS_CUBETURBO].state &= ~SG_SELECTED;
			systemdlg[DLGSYS_SLAB].state |= SG_SELECTED;
			if (ConfigureParams.System.bTurbo) {
				systemdlg[DLGSYS_SLABTURBO].state |= SG_SELECTED;
			} else {
				systemdlg[DLGSYS_SLABTURBO].state &= ~SG_SELECTED;
			}
			if (ConfigureParams.System.bColor) {
				systemdlg[DLGSYS_SLABCOLOR].state |= SG_SELECTED;
			} else {
				systemdlg[DLGSYS_SLABCOLOR].state &= ~SG_SELECTED;
			}
			break;
			
		default:
			break;
	}
}

/* Helper function for selecting ROM image depending on machine type */
static void DlgSystem_SelectROM(void) {
	const char* type;
	char* filename;
	char title[64];
	char dummy[8]; /* required for select dialog */
	if (ConfigureParams.System.nMachineType == NEXT_CUBE030) {
		type = "68030 NeXT Computer";
		filename = ConfigureParams.Rom.szRom030FileName;
	} else if (ConfigureParams.System.bTurbo) {
		type = "Turbo systems";
		filename = ConfigureParams.Rom.szRomTurboFileName;
	} else {
		type = "non-Turbo systems";
		filename = ConfigureParams.Rom.szRom040FileName;
	}
	snprintf(title, sizeof(title), "Choose ROM image for %s", type);
	SDLGui_FileConfSelect(title, dummy, filename, sizeof(dummy), NULL, false);
}

/* Helper function for setting default ROM depending on machine type */
static void DlgSystem_DefaultROM(void) {
	const char* defaultrom;
	char* filename;
	if (ConfigureParams.System.nMachineType == NEXT_CUBE030) {
		defaultrom = "Rev_1.0_v41";
		filename = ConfigureParams.Rom.szRom030FileName;
	} else if (ConfigureParams.System.bTurbo) {
		defaultrom = "Rev_3.3_v74";
		filename = ConfigureParams.Rom.szRomTurboFileName;
	} else {
		defaultrom = "Rev_2.5_v66";
		filename = ConfigureParams.Rom.szRom040FileName;
	}
	FileName_MakePathBuf(filename, sizeof(ConfigureParams.Rom.szRom030FileName),
	                     Paths_GetDataDir(), defaultrom, "BIN");
}


/*-----------------------------------------------------------------------*/
/**
  * Show and process the "System" dialog (specific to winUAE cpu).
  */
void SDLGui_SystemDlg(void)
{
	int but;
	
	SDLGui_CenterDlg(systemdlg);
	
	/* Set up dialog from actual values: */
	DlgSystem_Update();
	
	/* Draw and process the dialog: */
	do
	{
		but = SDLGui_DoDialog(systemdlg);
		switch (but) {
			case DLGSYS_CUBE030:
				ConfigureParams.System.nMachineType = NEXT_CUBE030;
				Configuration_SetSystemDefaults();
				break;
				
			case DLGSYS_CUBE:
				if (ConfigureParams.System.nMachineType!=NEXT_CUBE040) {
					ConfigureParams.System.bTurbo = false;
				}
				ConfigureParams.System.nMachineType = NEXT_CUBE040;
				Configuration_SetSystemDefaults();
				break;
				
			case DLGSYS_CUBETURBO:
				if (ConfigureParams.System.bTurbo &&
					ConfigureParams.System.nMachineType==NEXT_CUBE040) {
					ConfigureParams.System.bTurbo = false;
				} else {
					ConfigureParams.System.bTurbo = true;
				}
				ConfigureParams.System.nMachineType = NEXT_CUBE040;
				Configuration_SetSystemDefaults();
				break;
				
			case DLGSYS_SLAB:
				if (ConfigureParams.System.nMachineType!=NEXT_STATION) {
					ConfigureParams.System.bTurbo = false;
				}
				ConfigureParams.System.nMachineType = NEXT_STATION;
				Configuration_SetSystemDefaults();
				break;
				
			case DLGSYS_SLABCOLOR:
				if (ConfigureParams.System.nMachineType!=NEXT_STATION) {
					ConfigureParams.System.bTurbo = false;
				}
				if (ConfigureParams.System.bColor) {
					ConfigureParams.System.bColor = false;
				} else {
					ConfigureParams.System.bColor = true;
				}
				ConfigureParams.System.nMachineType = NEXT_STATION;
				Configuration_SetSystemDefaults();
				break;
				
			case DLGSYS_SLABTURBO:
				if (ConfigureParams.System.bTurbo &&
					ConfigureParams.System.nMachineType==NEXT_STATION) {
					ConfigureParams.System.bTurbo = false;
				} else {
					ConfigureParams.System.bTurbo = true;
				}
				ConfigureParams.System.nMachineType = NEXT_STATION;
				Configuration_SetSystemDefaults();
				break;
				
			case DLGSYS_CUSTOMISE:
				SDLGui_AdvancedDlg();
				break;
				
			case DLGSYS_ROMSELECT:
				DlgSystem_SelectROM();
				break;
				
			case DLGSYS_ROMDEFAULT:
				DlgSystem_DefaultROM();
				break;
				
			case DLGSYS_RESET:
				ConfigureParams.System.bRealtime = false;
				Configuration_SetSystemDefaults();
				break;
				
			default:
				break;
		}
		
		DlgSystem_Update();
	}
	while (but != DLGSYS_EXIT && but != SDLGUI_QUIT
	       && but != SDLGUI_ERROR && !bQuitProgram);
	
	/* Obsolete */
	ConfigureParams.System.bCompatibleCpu = 1;
	ConfigureParams.System.bCompatibleFPU = 1;
	ConfigureParams.System.bMMU = 1;
}
