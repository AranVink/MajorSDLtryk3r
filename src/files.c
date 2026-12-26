/**
 * Strykore
 * Copyright (c) 2026 Aran Vink, Claude Code Opus and contributors
 *
 * Based on STRYKER.EXE distributed with "Major Stryker"
 * Copyright (c) 1993 Apogee Software, Ltd.
 *
 * This source code is licensed under the MIT license found in the LICENSE file
 * in the root directory of this source tree.
 */

/*
GROUP FILES

Opening entries of the VOLUMExy.MSx group files.

Included by unit2.c (module 1D47); see there.
*/

/* 0D471: FILE positioned at a group entry: VOLUMExA, VOLUMExB, then the
   episode-1 volumes, then a plain file. Sets groupEntryLength. */
FILE *GroupEntryFp(char *entry_name)
{
    FILE *fp;
    dword offset;
    register int16 i;
    register int16 found;

#ifdef PLATFORM_DOS
    for (i = 0; i < 19; i++) {
        groupEntryName[i] = *(entry_name + i);
    }
#else
    strncpy(groupEntryName, entry_name, 19);    /* stop at the end of the name */
#endif
    groupEntryName[19] = '\0';
    strupr(groupEntryName);

    if (episode == 1) fp = fopen("volume1a.ms1", "rb");
    if (episode == 2) fp = fopen("volume2a.ms2", "rb");
    if (episode == 3) fp = fopen("volume3a.ms3", "rb");
    found = false;
    fread(groupHeader, 1, 1400, fp);
    for (i = 0; i < 1420; i += 20) {
        if (groupHeader[i] == '\0') break;
        if (strncmp(groupHeader + i, groupEntryName, 11) == 0) {
            offset = i + 12;
            found = true;
        }
    }

    if (!found) {
        fclose(fp);
        if (episode == 1) fp = fopen("volume1b.ms1", "rb");
        if (episode == 2) fp = fopen("volume2b.ms2", "rb");
        if (episode == 3) fp = fopen("volume3b.ms3", "rb");
        fread(groupHeader, 1, 1400, fp);
        for (i = 0; i < 1420; i += 20) {
            if (groupHeader[i] == '\0') break;
            if (strncmp(groupHeader + i, groupEntryName, 11) == 0) {
                offset = i + 12;
                found = true;
            }
        }

        if (!found) {
            fclose(fp);
            fp = fopen("volume1a.ms1", "rb");
            fread(groupHeader, 1, 1400, fp);
            for (i = 0; i < 1420; i += 20) {
                if (groupHeader[i] == '\0') break;
                if (strncmp(groupHeader + i, groupEntryName, 11) == 0) {
                    offset = i + 12;
                    found = true;
                }
            }

            if (!found) {
                fclose(fp);
                fp = fopen("volume1b.ms1", "rb");
                fread(groupHeader, 1, 1400, fp);
                for (i = 0; i < 1420; i += 20) {
                    if (groupHeader[i] == '\0') break;
                    if (strncmp(groupHeader + i, groupEntryName, 11) == 0) {
                        offset = i + 12;
                        found = true;
                    }
                }

                if (!found) {
                    fclose(fp);
                    fp = fopen(entry_name, "rb");
                    i = fileno(fp);
                    groupEntryLength = filelength(i);
                    return fp;
                }
            }
        }
    }

    fseek(fp, offset, SEEK_SET);
    fread(&offset, 4, 1, fp);
    fread(&groupEntryLength, 4, 1, fp);
    fseek(fp, offset, SEEK_SET);

    return fp;
}

/* 0D7E2 */
FILE *OpenGroupEntry(char *name, char *mode)
{
    FILE *fp = GroupEntryFp(name);

#ifdef PLATFORM_DOS
    mode = NULL;    /* sic: no return; fp is still in DX:AX */
#else
    (void)mode;
    return fp;
#endif
}

/* 0D809 */
bbool FileExists(char *filename)
{
    FILE *fp = fopen(filename, "rb");

    if (fp == NULL) {
        fclose(fp);
        return false;
    }

    fclose(fp);
    return true;
}

/* 0D850 [sub_0d850, high]: is the group entry in any episode's volumes?
   (leaves episode set) */
bbool FindGroupEntryEpisode(char *name)
{
    byte ep = 0;
    byte found = 0;
    FILE *fp;

    for (ep = 1; ep < 4; ep++) {
        episode = ep;
        fp = OpenGroupEntry(name, "rb");
        if (fp == NULL) {
            fclose(fp);
        } else {
            fclose(fp);
            ep = 10;
            found = 1;
        }
    }
    if (found == 1) return true;
    return false;
}
