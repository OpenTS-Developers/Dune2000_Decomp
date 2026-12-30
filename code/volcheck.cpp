/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "volcheck.h"

#include <string.h>

struct TDriveInfo {
	UINT driveType;
	ch volumeName[64];
	DWORD volumeSerialNumber;
	ch fileSystemName[64];
};
LAYOUT_CHECK(DriveInfoLayoutCheck, sizeof(TDriveInfo) == 0x88 && offsetof(TDriveInfo, driveType) == 0 &&
	sizeof(((TDriveInfo *)0)->driveType) == 4 && offsetof(TDriveInfo, volumeName) == 0x04 && sizeof(((TDriveInfo *)0)->volumeName) == 0x40 &&
	offsetof(TDriveInfo, volumeSerialNumber) == 0x44 && sizeof(((TDriveInfo *)0)->volumeSerialNumber) == 4 &&
	offsetof(TDriveInfo, fileSystemName) == 0x48 && sizeof(((TDriveInfo *)0)->fileSystemName) == 0x40);

bf GetVolInfo(const ch *rootPath, TDriveInfo *info);
void AccumulateDirectoryTreeStats(ch *searchPattern, s4 *directoryCount, s4 *fileCount, DWORD *fileSizeSum);

#if DUNE_PATCH <= 103
struct TVolumeStats {
	s4 fileCount;
	s4 directoryCount;
	DWORD fileSizeSum;
};

struct TVolumeCheck {
	ch marker[8];
#if DUNE_PATCH <= 102
	TVolumeStats entry;
#else
	TVolumeStats entries[3];
#endif
};

// 1.03: 0x004E92D0
TVolumeCheck gVolumeCheck =
{
	{ '$', 'D', '!', 'f', '8', 'q', '#', '$' },
#if DUNE_PATCH <= 102
	{ -1, -1, 0xFFFFFFFF }
#else
	{ { -1, -1, 0xFFFFFFFF }, { -1, -1, 0xFFFFFFFF }, { -1, -1, 0xFFFFFFFF } }
#endif
};
#else
#define kVolumeTotalBytesThreshold 665600UL

// 0x004EB3B0 The text "$D!f8q#$" and 48 bytes of 0xFF; never referenced.
u1 gVolCheckUnknown004EB3B0[] =
{
	'$', 'D', '!', 'f', '8', 'q', '#', '$',
	0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
	0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
	0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
	0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
	0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
	0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
#endif

// 0x004A61D0
bf VolumeCheck(void)
{
	ch drives[MAX_PATH];
	TDriveInfo info;

	if (GetLogicalDriveStrings(sizeof(drives), drives) == 0) {
		return false;
	} else {
		const ch *driveRoot = drives;
		while (strlen(driveRoot)) {
			UINT driveType = GetDriveType(driveRoot);
			if (driveType == DRIVE_CDROM) {
				GetVolInfo(driveRoot, &info);
				if (strcmp(info.volumeName,"DUNE2000") == 0) {
#if DUNE_PATCH == 103
					s4 i;
#endif
					s4 fileCount = 0;
					s4 directoryCount = 0;
					DWORD fileSizeSum = 0;
#if DUNE_PATCH > 102
					bf checkResult = false;
#endif
					if (strcmpi(info.fileSystemName, "CDFS") != 0) {
						return false;
					}
					if (SetVolumeLabel(driveRoot, "BUBBA")) {
						SetVolumeLabel(driveRoot, info.volumeName);
						return false;
					} else {
						strcpy(drives, driveRoot);
						strcat(drives, "*");
						AccumulateDirectoryTreeStats(drives, &directoryCount, &fileCount, &fileSizeSum);
#if DUNE_PATCH <= 102
						if (directoryCount != gVolumeCheck.entry.directoryCount || fileCount != gVolumeCheck.entry.fileCount || fileSizeSum != gVolumeCheck.entry.fileSizeSum) return false;
						return true;
#else
#if DUNE_PATCH == 103
						for (i = 0; i < 3; i++) {
							if (directoryCount == gVolumeCheck.entries[i].directoryCount && fileCount == gVolumeCheck.entries[i].fileCount && fileSizeSum == gVolumeCheck.entries[i].fileSizeSum) {
								checkResult = true;
							}
						}
#else
						if (fileSizeSum > kVolumeTotalBytesThreshold) {
							checkResult = true;
						} else {
							checkResult = false;
						}
#endif
						return checkResult;
#endif
					}
				}
			}
			driveRoot += strlen(driveRoot) + 1;
		}
	}
	return false;
}

// 0x004A637C
bf GetVolInfo(const ch *rootPath, TDriveInfo *info)
{
	DWORD fileSystemFlags;
	DWORD maximumComponentLength;

	memset(info, 0, sizeof(*info));
	info->driveType = GetDriveType(rootPath);
	GetVolumeInformation(rootPath, info->volumeName, sizeof(info->volumeName),
		&info->volumeSerialNumber, &maximumComponentLength, &fileSystemFlags,
		info->fileSystemName, sizeof(info->fileSystemName));
	/// #BUG Reports success even when GetVolumeInformationA fails.
	return true;
}

// 0x004A63D5
void AccumulateDirectoryTreeStats(ch *searchPattern, s4 *directoryCount, s4 *fileCount, DWORD *fileSizeSum)
{
	WIN32_FIND_DATA findData;
	HANDLE findHandle = FindFirstFile(searchPattern, &findData);
	while (findHandle != INVALID_HANDLE_VALUE) {
		if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
			if (strcmpi(findData.cFileName, ".") && strcmpi(findData.cFileName, "..")) {
				ch childPattern[MAX_PATH];
				(*directoryCount)++;
				/// #BUG A long subdirectory path can overflow childPattern before the recursive search.
				strcpy(childPattern, searchPattern);
				childPattern[strlen(childPattern) - 1] = '\0';
				strcat(childPattern, findData.cFileName);
				strcat(childPattern, "\\*");
				AccumulateDirectoryTreeStats(childPattern, directoryCount, fileCount, fileSizeSum);
			}
		} else {
			(*fileCount)++;
			*fileSizeSum += findData.nFileSizeLow;
		}
		if (!FindNextFile(findHandle, &findData)) {
			break;
		}
	}
	/// #BUG Every successful directory search leaks a handle, including each recursive call.
}
