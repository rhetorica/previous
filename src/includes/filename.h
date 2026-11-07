/*
  Hatari - filename.h

  This file is distributed under the GNU General Public License, version 2
  or at your option any later version. Read the file gpl.txt for details.
*/

#ifndef HATARI_FILENAME_H
#define HATARI_FILENAME_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#include "config.h"

extern void FileName_RemoveSlashes(char *pszFileName);
extern void FileName_AddSlashToEnd(char *pszFileName);
extern bool FileName_DoesExtensionMatch(const char *pszFileName, const char *pszExtension);
extern bool FileName_ChangeExtension(const char *Filename_old, const char *Extension_old , char *Filename_new , const char *Extension_new);
extern const char *FileName_RemoveDrive(const char *pszFileName);
extern bool FileName_DoesEndWithSlash(char *pszFileName);
extern char* FileName_FindPossibleExt(const char *pszFileName,const char * const ppszExts[]);
extern void FileName_SplitPath(const char *pSrcFileName, char *pDir, char *pName, char *Ext);
extern char* FileName_MakePath(const char *pDir, const char *pName, const char *pExt);
extern int FileName_MakePathBuf(char *buf, size_t buflen, const char *pDir,
                            const char *pName, const char *pExt);
extern void FileName_Shrink(char *pDestFileName, const char *pSrcFileName, int maxlen);
extern const char *FileName_Basename(const char *path);
extern void FileName_MakeAbsoluteSpecial(char *pszFileName);
extern void FileName_MakeAbsolute(char *pszFileName);
extern void FileName_ShortenPath(char *path, int dirs);
extern void FileName_HandleDotDirs(char *path);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* HATARI_FILENAME_H */
