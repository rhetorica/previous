/*
  Previous - rom.c

  This file is distributed under the GNU General Public License, version 2
  or at your option any later version. Read the file gpl.txt for details.

  Load ROM from a file. TMS27C512 or AM27C010 were used as ROM chip.
*/
const char Rom_fileid[] = "Previous rom.c";

#include "main.h"
#include "log.h"
#include "configuration.h"
#include "file.h"
#include "rom.h"


/* Calculate CRC */
static uint32_t rom_crc(uint8_t* buf, int start, int count) {
    uint32_t k, r;
    int i = start;
    int n = count;
    
    for (k=r=~0; (++k)&7 || ((n--) && (r^=buf[i++])); r=(r&1)*0xEDB88320^(r>>1));
    
    return ~r;
}

/* Change the MAC address stored in ROM if requested */
static void rom_config(uint8_t* buf) {
    if (ConfigureParams.Rom.bUseCustomMac) {
        int i;
        uint32_t crc;
        
        for (i = 3; i < 6; i++) {
            buf[8 + i] = ConfigureParams.Rom.nRomCustomMac[i];
        }
        
        crc = rom_crc(buf, 0, 22);
        
        buf[22] = (crc >> 24) & 0xFF;
        buf[23] = (crc >> 16) & 0xFF;
        buf[24] = (crc >> 8) & 0xFF;
        buf[25] = crc & 0xFF;
    }
}

/* Load a file to the ROM buffer */
int rom_load(uint8_t* buf, int len) {
    FILE* romfile;
    char* name;
    int   size;
    
    /* Loading ROM depending on emulated system */
    if (ConfigureParams.System.nMachineType == NEXT_CUBE030) {
        name = ConfigureParams.Rom.szRom030FileName;
    } else if (ConfigureParams.System.bTurbo) {
        name = ConfigureParams.Rom.szRomTurboFileName;
    } else {
        name = ConfigureParams.Rom.szRom040FileName;
    }
    Log_Printf(LOG_INFO, "Loading ROM from %s", name);
    
    romfile = File_Open(name, "rb");
    if (romfile == NULL) {
        Log_Printf(LOG_ERROR, "Cannot open ROM file");
        return -1;
    }
    
    size = (int)fread(buf, 1, len, romfile);
    
    File_Close(romfile);
    
    if (size != len) {
        Log_Printf(LOG_INFO, "ROM file size is %d byte", size);
    }
    
    rom_config(buf);
    
    return size;
}

/* Identify ROM version */
static const struct {
    uint32_t crc;
    const char* vers;
} romid[] = {
    { 0xB52BF252, "0.8 (v31)" },
    { 0x83A7185D, "1.0 (v40)" },
    { 0xE557F688, "1.0 (v41)" },
    { 0xE1D001A7, "1.0 (v42)" },
    { 0x1476EA37, "1.0 (v43)" },
    { 0x4B0C38E6, "2.0 (v58)" },
    { 0x653FFCF2, "2.1 (v59)" },
    { 0x75C95E30, "2.2 (v63)" },
    { 0x0A8D0A3D, "2.4 (v65)" },
    { 0xF7E91820, "2.5 (v66)" },
    { 0x0770D764, "3.0 (v68)" },
    { 0x02DC33DA, "3.1 (v71)" },
    { 0xB4FCF874, "3.2 (v72)" },
    { 0x25DD9617, "3.3 (v74)" },
    { 0x00000000, NULL        }
};

const char* rom_identify(void) {
    uint32_t crc = 0;
    uint32_t romcrc = 0;
    int i, len = 128 * 1024;
    uint8_t* buf = malloc(len);
    
    if (buf) {
        int size = rom_load(buf, len);
        if (size > 30) {
            crc = rom_crc(buf, 30, size - 30);
            romcrc = ((uint32_t)buf[26] << 24) | (buf[27] << 16) | (buf[28] << 8) | buf[29];
            if (crc != romcrc) {
                Log_Printf(LOG_WARN, "ROM CRC mismatch (stored: %08x, calculated: %08x)", romcrc, crc);
            }
        }
        free(buf);
    }
    
    for (i = 0; romid[i].crc; i++) {
        if (romid[i].crc == crc) {
            return romid[i].vers;
        }
    }
    
    return "unknown";
}
