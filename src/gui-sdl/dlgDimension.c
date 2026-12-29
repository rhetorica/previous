/*
  Previous - dlgDimension.c

  This file is distributed under the GNU General Public License, version 2
  or at your option any later version. Read the file gpl.txt for details.
*/
const char DlgDimension_fileid[] = "Previous dlgDimension.c";

#include "main.h"
#include "configuration.h"
#include "dialog.h"
#include "sdlgui.h"
#include "filename.h"
#include "dimension.hpp"


#define DLGNDMEM_BANK0_4MB     4
#define DLGNDMEM_BANK0_16MB    5
#define DLGNDMEM_BANK0_NONE    6

#define DLGNDMEM_BANK1_4MB     9
#define DLGNDMEM_BANK1_16MB    10
#define DLGNDMEM_BANK1_NONE    11

#define DLGNDMEM_BANK2_4MB     14
#define DLGNDMEM_BANK2_16MB    15
#define DLGNDMEM_BANK2_NONE    16

#define DLGNDMEM_BANK3_4MB     19
#define DLGNDMEM_BANK3_16MB    20
#define DLGNDMEM_BANK3_NONE    21

#define DLGNDMEM_DEFAULT       23
#define DLGNDMEM_EXIT          24

/* The Dimension memory configuration dialog: */
static SGOBJ ndmemdlg[] =
{
	{ SGBOX, 0, 0, 0,0, 55,18, NULL },
	{ SGTEXT, 0, 0, 18,1, 19,1, "Custom memory setup" },
	
	{ SGBOX, 0, 0, 2,4, 12,7, NULL },
	{ SGTEXT, 0, 0, 3,5, 14,1, "Bank0" },
	{ SGRADIOBUT, 0, 0, 4,7, 6,1, "4 MB" },
	{ SGRADIOBUT, 0, 0, 4,8, 7,1, "16 MB" },
	{ SGRADIOBUT, 0, 0, 4,9, 6,1, "none" },
	
	{ SGBOX, 0, 0, 15,4, 12,7, NULL },
	{ SGTEXT, 0, 0, 16,5, 14,1, "Bank1" },
	{ SGRADIOBUT, 0, 0, 17,7, 6,1, "4 MB" },
	{ SGRADIOBUT, 0, 0, 17,8, 7,1, "16 MB" },
	{ SGRADIOBUT, 0, 0, 17,9, 6,1, "none" },
	
	{ SGBOX, 0, 0, 28,4, 12,7, NULL },
	{ SGTEXT, 0, 0, 29,5, 14,1, "Bank2" },
	{ SGRADIOBUT, 0, 0, 30,7, 6,1, "4 MB" },
	{ SGRADIOBUT, 0, 0, 30,8, 7,1, "16 MB" },
	{ SGRADIOBUT, 0, 0, 30,9, 6,1, "none" },
	
	{ SGBOX, 0, 0, 41,4, 12,7, NULL },
	{ SGTEXT, 0, 0, 42,5, 14,1, "Bank3" },
	{ SGRADIOBUT, 0, 0, 43,7, 6,1, "4 MB" },
	{ SGRADIOBUT, 0, 0, 43,8, 7,1, "16 MB" },
	{ SGRADIOBUT, 0, 0, 43,9, 6,1, "none" },
	
	{ SGTEXT, 0, 0, 5,12, 14,1, "Bank0 must contain at least 4 MB of memory." },
	
	{ SGBUTTON, 0, 0, 15,15, 10,1, "Defaults" },
	{ SGBUTTON, SG_DEFAULT, 0, 30,15, 10,1, "OK" },
	{ SGSTOP, 0, 0, 0,0, 0,0, NULL }
};

/* Function to set up the dialog from the actual values */
static void DlgDimension_DrawMemory(int *bank) {
	int i, j;
	for (i = 0; i < 4; i++) {
		for (j = (DLGNDMEM_BANK0_4MB+(5*i)); j <= (DLGNDMEM_BANK0_NONE+(5*i)); j++)
		{
			ndmemdlg[j].state &= ~SG_SELECTED;
		}
		switch (bank[i])
		{
			case 0:
				ndmemdlg[DLGNDMEM_BANK0_NONE+(i*5)].state |= SG_SELECTED;
				break;
			case 4:
				ndmemdlg[DLGNDMEM_BANK0_4MB+(i*5)].state |= SG_SELECTED;
				break;
			case 16:
				ndmemdlg[DLGNDMEM_BANK0_16MB+(i*5)].state |= SG_SELECTED;
				break;
				
			default:
				break;
		}
	}
}

/* Function to read the actual values from the dialog */
static void DlgDimension_ReadMemory(int *bank) {
	int i;
	for (i = 0; i<4; i++) {
		if (ndmemdlg[(DLGNDMEM_BANK0_4MB)+(i*5)].state & SG_SELECTED)
			bank[i] = 4;
		else if (ndmemdlg[(DLGNDMEM_BANK0_16MB)+(i*5)].state & SG_SELECTED)
			bank[i] = 16;
		else
			bank[i] = 0;
	}
}

/*-----------------------------------------------------------------------*/
/**
 * Show and process the "Custom memory setup" dialog.
 */
static void DlgDimension_CustomiseMemory(int *membank) {
	int but;
	
	SDLGui_CenterDlg(ndmemdlg);
	
	/* Set up dialog from actual values: */
	DlgDimension_DrawMemory(membank);
	
	/* Draw and process the dialog: */
	do
	{
		but = SDLGui_DoDialog(ndmemdlg);
		
		switch (but) {
			case DLGNDMEM_DEFAULT:
				membank[0] = membank[1] = membank[2] = membank[3] = 4;
				Configuration_CheckDimensionMemory(membank);
				DlgDimension_DrawMemory(membank);
				break;
			default:
				break;
		}
	}
	while (but != DLGNDMEM_EXIT && but != SDLGUI_QUIT
	       && but != SDLGUI_ERROR && !bQuitProgram);
	
	/* Read values from dialog: */
	DlgDimension_ReadMemory(membank);
}


#define DLGND_CUSTOMISE     5
#define DLGND_MEMSIZE       12
#define DLGND_BROWSE        18
#define DLGND_NAME          19
#define DLGND_EXIT          20

/* Variable strings */
static char dimension_memory[16];
static char dimension_slot[16];
static char dimension_vers[16];
static char dimension_rom[64];

/* The Dimension options dialog: */
static SGOBJ dimensiondlg[] =
{
	{ SGBOX,      0, 0, 0,  0, 58, 23, NULL },
	{ SGTEXT,     0, 0, 18, 1, 21, 1, "NeXTdimension options" },
	
	{ SGBOX,      0, 0, 2,  3, 54, 9, NULL },
	{ SGTEXT,     0, 0, 3,  4, 28, 1, "NeXTdimension board at slot " },
	{ SGTEXT,     0, 0, 31, 4, 2,  1, dimension_slot },
	{ SGBUTTON,   0, 0, 35, 4, 11, 1, "Customise" },
	
	{ SGTEXT, 0, 0, 4 , 6, 13,1, "CPU type:" },
	{ SGTEXT, 0, 0, 18, 6, 13,1, "i860XR" },
	{ SGTEXT, 0, 0, 4 , 7, 13,1, "CPU clock:" },
	{ SGTEXT, 0, 0, 18, 7, 13,1, "33 MHz" },
	{ SGTEXT, 0, 0, 4 , 8, 13,1, "Memory size:" },
	{ SGTEXT, 0, 0, 18, 8, 13,1, dimension_memory },
	{ SGTEXT, 0, 0, 4 , 9, 13,1, "NBIC:" },
	{ SGTEXT, 0, 0, 18, 9, 13,1, "present" },
	{ SGTEXT, 0, 0, 4 ,10, 13,1, "ROM:" },
	{ SGTEXT, 0, 0, 18,10, 13,1, dimension_vers },
	
	{ SGBOX, 0, 0, 2,13, 54,5, NULL },
	{ SGTEXT, 0, 0, 3,14, 22,1, "ROM for NeXTdimension:" },
	{ SGBUTTON, 0, 0, 27,14, 8,1, "Browse" },
	{ SGTEXT, 0, 0, 4,16, 50,1, dimension_rom },
	
	{ SGBUTTON, SG_DEFAULT, 0, 24,20, 10,1, "Done" },
	
	{ SGSTOP, 0, 0, 0,0, 0,0, NULL }
};


/* Helper function to print system overview */
static void DimensionDlg_PrintOverview(int n) {
	int size = Configuration_CheckDimensionMemory(ConfigureParams.Dimension.board[n].nMemoryBankSize);
	snprintf(dimension_memory, sizeof(dimension_memory), "%d MB", size);
	snprintf(dimension_vers, sizeof(dimension_vers), "%s", nd_rom_vers(ND_SLOT(n)));
}


/*-----------------------------------------------------------------------*/
/**
  * Show and process the "Dimension options" dialog.
  */
void SDLGui_DimensionDlg(int n)
{
	int but;
	
	if (ConfigureParams.Dimension.board[n].bEnabled) {
		ConfigureParams.Dimension.board[n].bEnabled = false;
		return;
	}
	
	SDLGui_CenterDlg(dimensiondlg);
	
	/* Set up dialog from actual values: */
	
	snprintf(dimension_slot, sizeof(dimension_slot), "%d:", ND_SLOT(n));
	
	FileName_Shrink(dimension_rom, ConfigureParams.Dimension.board[n].szRomFileName,
	                dimensiondlg[DLGND_NAME].w);
	
	/* System overview */
	DimensionDlg_PrintOverview(n);
	
	/* Draw and process the dialog: */
	do {
		but = SDLGui_DoDialog(dimensiondlg);
		
		switch (but) {
			case DLGND_BROWSE:
				SDLGui_FileConfSelect("Choose a ROM image", dimension_rom,
				                      ConfigureParams.Dimension.board[n].szRomFileName,
				                      dimensiondlg[DLGND_NAME].w, NULL, false);
				DimensionDlg_PrintOverview(n);
				break;
				
			case DLGND_CUSTOMISE:
				DlgDimension_CustomiseMemory(ConfigureParams.Dimension.board[n].nMemoryBankSize);
				DimensionDlg_PrintOverview(n);
				break;
				
			default:
				break;
		}
	}
	while (but != DLGND_EXIT && but != SDLGUI_QUIT
	       && but != SDLGUI_ERROR && !bQuitProgram);
	
	ConfigureParams.Dimension.board[n].bEnabled = true;
	ConfigureParams.System.bNBIC = true;
	Configuration_SetDefaultScreen(ND_SLOT(n));
}
