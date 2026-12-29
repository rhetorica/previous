/*
  Previous - dlgSerial.c

  This file is distributed under the GNU General Public License, version 2
  or at your option any later version. Read the file gpl.txt for details.
*/
const char DlgSerial_fileid[] = "Previous dlgSerial.c";

#include "main.h"
#include "configuration.h"
#include "dialog.h"
#include "sdlgui.h"
#include "filename.h"


#define DLGSRL_CHANA_CONNECTED    4
#define DLGSRL_CHANARECV_BROWSE   6
#define DLGSRL_CHANARECV_DEFAULT  7
#define DLGSRL_CHANARECV_CLEAR    8
#define DLGSRL_CHANARECV_NAME     9

#define DLGSRL_CHANASEND_BROWSE   11
#define DLGSRL_CHANASEND_DEFAULT  12
#define DLGSRL_CHANASEND_CLEAR    13
#define DLGSRL_CHANASEND_NAME     14

#define DLGSRL_CHANB_CONNECTED    17
#define DLGSRL_CHANBRECV_BROWSE   19
#define DLGSRL_CHANBRECV_DEFAULT  20
#define DLGSRL_CHANBRECV_CLEAR    21
#define DLGSRL_CHANBRECV_NAME     22

#define DLGSRL_CHANBSEND_BROWSE   24
#define DLGSRL_CHANBSEND_DEFAULT  25
#define DLGSRL_CHANBSEND_CLEAR    26
#define DLGSRL_CHANBSEND_NAME     27

#define DLGSRL_EXIT               29


/* The Serial dialog: */
static char chan_a_recv[64];
static char chan_a_send[64];
static char chan_b_recv[64];
static char chan_b_send[64];

static SGOBJ serialdlg[] =
{
	{ SGBOX, 0, 0, 0,0, 50,29, NULL },
	{ SGTEXT,     0, 0, 16, 1,  9,1, "Serial ports setup" },
	
	{ SGBOX,      0, 0,  2, 3, 46,9, NULL },
	{ SGTEXT,     0, 0,  3, 4,  7,1, "Port A:" },
	{ SGCHECKBOX, 0, 0, 13, 4, 11,1, "Connected" },
	{ SGTEXT,     0, 0,  5, 6, 10,1, "Read from:" },
	{ SGBUTTON,   0, 0, 18, 6,  9,1, "Browse" },
	{ SGBUTTON,   0, 0, 28, 6,  9,1, "Default" },
	{ SGBUTTON,   0, 0, 38, 6,  9,1, "Clear" },
	{ SGTEXT,     0, 0,  6, 7, 40,1, chan_a_recv },
	{ SGTEXT,     0, 0,  5, 9,  9,1, "Write to:" },
	{ SGBUTTON,   0, 0, 18, 9,  9,1, "Browse" },
	{ SGBUTTON,   0, 0, 28, 9,  9,1, "Default" },
	{ SGBUTTON,   0, 0, 38, 9,  9,1, "Clear" },
	{ SGTEXT,     0, 0,  6,10, 40,1, chan_a_send },
	
	{ SGBOX,      0, 0,  2,13, 46,9, NULL },
	{ SGTEXT,     0, 0,  3,14,  7,1, "Port B:" },
	{ SGCHECKBOX, 0, 0, 13,14, 11,1, "Connected" },
	{ SGTEXT,     0, 0,  5,16, 10,1, "Read from:" },
	{ SGBUTTON,   0, 0, 18,16,  9,1, "Browse" },
	{ SGBUTTON,   0, 0, 28,16,  9,1, "Default" },
	{ SGBUTTON,   0, 0, 38,16,  9,1, "Clear" },
	{ SGTEXT,     0, 0,  6,17, 40,1, chan_b_recv },
	{ SGTEXT,     0, 0,  5,19,  9,1, "Write to:" },
	{ SGBUTTON,   0, 0, 18,19,  9,1, "Browse" },
	{ SGBUTTON,   0, 0, 28,19,  9,1, "Default" },
	{ SGBUTTON,   0, 0, 38,19,  9,1, "Clear" },
	{ SGTEXT,     0, 0,  6,20, 40,1, chan_b_send },
	
	{ SGTEXT,     0, 0,  2,23, 40,1, "Note: Tablet can be disabled in mouse options." },
	
	{ SGBUTTON, SG_DEFAULT, 0, 14,26, 22,1, "Back to main menu" },
	{ SGSTOP, 0, 0, 0,0, 0,0, NULL }
};


static void DlgSerial_EnableTablet(void) {
	if (ConfigureParams.Tablet.nTabletType == TABLET_NONE) {
		ConfigureParams.Tablet.nTabletType = TABLET_MM1201;
	}
	serialdlg[DLGSRL_CHANB_CONNECTED].state |= SG_SELECTED;
	FileName_Shrink(chan_b_recv, "tablet", sizeof(chan_b_recv));
	FileName_Shrink(chan_b_send, "tablet", sizeof(chan_b_send));
}

/*-----------------------------------------------------------------------*/
/**
 * Show and process the Serial ports dialog.
 */
void SDLGui_SerialDlg(void)
{
	int but;
	
	SDLGui_CenterDlg(serialdlg);
	
	serialdlg[DLGSRL_CHANA_CONNECTED].state &= ~SG_SELECTED;
	if (ConfigureParams.Serial.channel[0].bEnabled) {
		serialdlg[DLGSRL_CHANA_CONNECTED].state |= SG_SELECTED;
	}
	FileName_Shrink(chan_a_recv, ConfigureParams.Serial.channel[0].szInputName,  serialdlg[DLGSRL_CHANARECV_NAME].w);
	FileName_Shrink(chan_a_send, ConfigureParams.Serial.channel[0].szOutputName, serialdlg[DLGSRL_CHANASEND_NAME].w);
	
	serialdlg[DLGSRL_CHANB_CONNECTED].state &= ~SG_SELECTED;
	if (ConfigureParams.Tablet.nTabletType) {
		DlgSerial_EnableTablet();
	} else {
		if (ConfigureParams.Serial.channel[1].bEnabled) {
			serialdlg[DLGSRL_CHANB_CONNECTED].state |= SG_SELECTED;
		}
		FileName_Shrink(chan_b_recv, ConfigureParams.Serial.channel[1].szInputName,  serialdlg[DLGSRL_CHANBRECV_NAME].w);
		FileName_Shrink(chan_b_send, ConfigureParams.Serial.channel[1].szOutputName, serialdlg[DLGSRL_CHANBSEND_NAME].w);
	}
	
	do
	{
		but = SDLGui_DoDialog(serialdlg);
		
		switch (but)
		{
			case DLGSRL_CHANARECV_BROWSE:
				SDLGui_FileConfSelect("Choose serial data input", chan_a_recv,
				                      ConfigureParams.Serial.channel[0].szInputName,
				                      serialdlg[DLGSRL_CHANARECV_NAME].w,
				                      NULL, false);
				break;
				
			case DLGSRL_CHANARECV_DEFAULT:
				snprintf(ConfigureParams.Serial.channel[0].szInputName,
				         sizeof(ConfigureParams.Serial.channel[0].szInputName),
				         "%s", SCC_DEFAULT_RECV);
				FileName_Shrink(chan_a_recv,
				                ConfigureParams.Serial.channel[0].szInputName,
				                serialdlg[DLGSRL_CHANARECV_NAME].w);
				break;
				
			case DLGSRL_CHANARECV_CLEAR:
				chan_a_recv[0] = ConfigureParams.Serial.channel[0].szInputName[0] = '\0';
				break;
				
			case DLGSRL_CHANASEND_BROWSE:
				SDLGui_FileConfSelect("Choose serial data output", chan_a_send,
				                      ConfigureParams.Serial.channel[0].szOutputName,
				                      serialdlg[DLGSRL_CHANASEND_NAME].w,
				                      NULL, true);
				break;
				
			case DLGSRL_CHANASEND_DEFAULT:
				snprintf(ConfigureParams.Serial.channel[0].szOutputName,
				         sizeof(ConfigureParams.Serial.channel[0].szOutputName),
				         "%s", SCC_DEFAULT_SEND);
				FileName_Shrink(chan_a_send,
				                ConfigureParams.Serial.channel[0].szOutputName,
				                serialdlg[DLGSRL_CHANASEND_NAME].w);
				break;
				
			case DLGSRL_CHANASEND_CLEAR:
				chan_a_send[0] = ConfigureParams.Serial.channel[0].szOutputName[0] = '\0';
				break;
				
			case DLGSRL_CHANBRECV_BROWSE:
				if (ConfigureParams.Tablet.nTabletType == TABLET_NONE) {
					SDLGui_FileConfSelect("Choose serial data input", chan_b_recv,
					                      ConfigureParams.Serial.channel[1].szInputName,
					                      serialdlg[DLGSRL_CHANBRECV_NAME].w,
					                      NULL, false);
				}
				break;
				
			case DLGSRL_CHANBRECV_DEFAULT:
				DlgSerial_EnableTablet();
				break;
				
			case DLGSRL_CHANBRECV_CLEAR:
				if (ConfigureParams.Tablet.nTabletType == TABLET_NONE) {
					chan_b_recv[0] = ConfigureParams.Serial.channel[1].szInputName[0] = '\0';
				}
				break;
				
			case DLGSRL_CHANBSEND_BROWSE:
				if (ConfigureParams.Tablet.nTabletType == TABLET_NONE) {
					SDLGui_FileConfSelect("Choose serial data output", chan_b_send,
					                      ConfigureParams.Serial.channel[1].szOutputName,
					                      serialdlg[DLGSRL_CHANBSEND_NAME].w,
					                      NULL, true);
				}
				break;
				
			case DLGSRL_CHANBSEND_DEFAULT:
				DlgSerial_EnableTablet();
				break;
				
			case DLGSRL_CHANBSEND_CLEAR:
				if (ConfigureParams.Tablet.nTabletType == TABLET_NONE) {
					chan_b_send[0] = ConfigureParams.Serial.channel[1].szOutputName[0] = '\0';
				}
				break;
		}
	}
	while (but != DLGSRL_EXIT && but != SDLGUI_QUIT
	       && but != SDLGUI_ERROR && !bQuitProgram);
	
	ConfigureParams.Serial.channel[0].bEnabled = serialdlg[DLGSRL_CHANA_CONNECTED].state & SG_SELECTED;
	if (ConfigureParams.Tablet.nTabletType == TABLET_NONE) {
		ConfigureParams.Serial.channel[1].bEnabled = serialdlg[DLGSRL_CHANB_CONNECTED].state & SG_SELECTED;
	}
}
