#ifndef APP_FILE_MANAGER_H
#define APP_FILE_MANAGER_H

#include <FS.h>
#include <SD.h>
#include <SPIFFS.h>

// ============================================================================
// FILE MANAGER MODULE (app_file_manager.h)
//   - Screen 1 (FM_VIEW_DRIVES): Drive selection (SPIFFS + FAT partitions on SD)
//   - Screen 2 (FM_VIEW_LIST):   Folder & file list
//       * Up / Down : move cursor
//       * OK (Enter): enter folder or open "Open with" dialog on file
//       * Del       : go up one folder level (or back to Drive selection from /)
//   - Modal (FM_VIEW_OPEN_DIALOG):
//       * .raw / .vrxp -> Text viewer | Paint | HEX viewer
//       * .wav         -> Text viewer | Voice recorder | HEX viewer
//       * Other files  -> Text viewer | HEX viewer
//   - Screen 3a (FM_VIEW_VIEWER): Plain-text file viewer
//   - Screen 3b (FM_VIEW_HEX):    HEX + ASCII dump viewer (8 B/row, sliding window)
//       * Up / Down   : scroll line/row by line/row
//       * Left / Right: scroll page by page (Shift: fast jump in HEX)
//       * Del         : return to folder & file list
//   - Esc from any screen returns directly to Main Menu.
//   - Supports SPIFFS virtual folders, primary SD FAT via SD.open(), and
//     secondary MBR FAT16/FAT32 SD partitions via raw sector reads (SD.readRAW).
// ============================================================================

#define FM_MAX_DRIVES          5U
#define FM_MAX_ENTRIES         64U
#define FM_NAME_MAX            40U
#define FM_PATH_MAX            128U
#define FM_VIEWER_MAX_BYTES    8192U
#define FM_VIEWER_MAX_LINES    320U
#define FM_VIEWER_COLS         36U
#define FM_VISIBLE_DRIVE_ROWS  4U
#define FM_VISIBLE_LIST_ROWS   6U
#define FM_VIEWER_VIS_LINES    10U
#define FM_HEX_BYTES_PER_ROW   8U
#define FM_HEX_VIS_ROWS        10U

enum FileManagerView : uint8_t {
  FM_VIEW_DRIVES      = 0,
  FM_VIEW_LIST        = 1,
  FM_VIEW_OPEN_DIALOG = 2,
  FM_VIEW_VIEWER      = 3,
  FM_VIEW_HEX         = 4
};

enum FileManagerTargetApp : uint8_t {
  FM_TARGET_NONE           = 0,
  FM_TARGET_PAINT          = 1, // .raw / .vrxp -> Paint
  FM_TARGET_VOICE_RECORDER = 2  // .wav         -> Voice recorder
};

enum FileManagerOpenOption : uint8_t {
  FM_OPEN_TEXT   = 0,
  FM_OPEN_TARGET = 1,
  FM_OPEN_HEX    = 2
};

enum FileManagerDriveKind : uint8_t {
  FM_DRIVE_SPIFFS = 0,
  FM_DRIVE_SD_VFS = 1, // Primary SD FAT partition mounted via Arduino SD (pdrv 0)
  FM_DRIVE_SD_RAW = 2  // Secondary MBR FAT16/FAT32 partition read via SD.readRAW()
};

struct FileManagerDrive {
  FileManagerDriveKind kind;
  uint8_t  partIndex;       // 0..3
  uint8_t  mbrType;         // 0x01/0x04/0x06/0x0B/0x0C/0x0E/0x07
  char     label[20];       // e.g. "SPIFFS (Flash)", "SD Part 1"
  char     fsType[8];       // "SPIFFS", "FAT32", "FAT16", "FAT12", "EXFAT"
  uint32_t startLba;        // Starting LBA for raw MBR FAT partition
  uint32_t sectorCount;
  uint64_t totalBytes;
  uint64_t usedBytes;
  bool     mounted;
};

struct FileManagerEntry {
  char     name[FM_NAME_MAX];
  bool     isDir;
  uint32_t sizeBytes;
  uint32_t startCluster;    // Used when browsing FM_DRIVE_SD_RAW
};

// Lightweight BPB metadata for read-only secondary FAT16/FAT32 SD partitions
struct FmRawFatVolume {
  bool     valid;
  bool     isFat32;
  uint32_t partStartLba;
  uint16_t bytesPerSector;
  uint8_t  sectorsPerCluster;
  uint16_t reservedSectors;
  uint8_t  numFats;
  uint16_t rootEntryCount;
  uint32_t fatSizeSectors;
  uint32_t rootCluster;     // FAT32 root cluster
  uint32_t fatStartLba;
  uint32_t rootDirStartLba; // FAT16 root dir start LBA
  uint32_t rootDirSectors;  // FAT16 root dir sector count
  uint32_t dataStartLba;
};

static FileManagerView  fmView             = FM_VIEW_DRIVES;
static FileManagerDrive fmDrives[FM_MAX_DRIVES];
static uint8_t          fmDriveCount       = 0;
static uint8_t          fmSelectedDriveIdx = 0;
static uint8_t          fmActiveDriveIdx   = 0;

static char             fmCurrentPath[FM_PATH_MAX] = "/";
static FileManagerEntry fmEntries[FM_MAX_ENTRIES];
static uint8_t          fmEntryCount       = 0;
static uint8_t          fmSelectedEntryIdx = 0;
static uint8_t          fmListScroll       = 0;

// Raw FAT16/FAT32 directory cluster stack for secondary SD partitions
#define FM_RAW_MAX_DEPTH 8U
static FmRawFatVolume   fmRawVol;
static uint32_t         fmRawDirClusterStack[FM_RAW_MAX_DEPTH];
static uint8_t          fmRawDirDepth      = 0;

// Plain-text & HEX viewer state (buffer allocated dynamically to save DRAM when closed)
static char*            fmViewerBuf        = NULL;
static uint32_t         fmViewerBufLen     = 0;
static uint16_t         fmViewerLineStarts[FM_VIEWER_MAX_LINES];
static uint8_t          fmViewerLineLens[FM_VIEWER_MAX_LINES];
static uint16_t         fmViewerLineCount  = 0;
static uint16_t         fmViewerScroll     = 0;
static char             fmViewerName[FM_NAME_MAX] = {0};
static char             fmViewerFullPath[FM_PATH_MAX] = {0};
static uint32_t         fmViewerFileSize   = 0;
static bool             fmViewerTruncated  = false;
static uint32_t         fmHexBaseOffset    = 0;
static uint32_t         fmHexTotalRows     = 0;
static uint32_t         fmHexScrollRow     = 0;

// Open-With dialog state
static FileManagerTargetApp  fmDialogTargetApp   = FM_TARGET_NONE;
static FileManagerOpenOption fmDialogOptions[3]  = { FM_OPEN_TEXT, FM_OPEN_HEX, FM_OPEN_HEX };
static uint8_t               fmDialogOptionCount = 2;
static uint8_t               fmDialogSelectedIdx = 0;

static char             fmStatusMsg[40]    = "Select storage drive";
static uint32_t         fmErrorBannerUntilMs = 0;

// ----------------------------------------------------------------------------
// Helpers: Size formatting, path manipulation, sorting
// ----------------------------------------------------------------------------

static void fmFormatSize(uint64_t bytes, char* out, size_t outSz) {
  if (bytes < 1024ULL) {
    snprintf(out, outSz, "%uB", (unsigned)bytes);
  } else if (bytes < 1024ULL * 1024ULL) {
    float kb = (float)bytes / 1024.0f;
    if (kb >= 100.0f) snprintf(out, outSz, "%uK", (unsigned)(kb + 0.5f));
    else snprintf(out, outSz, "%.1fK", kb);
  } else if (bytes < 1024ULL * 1024ULL * 1024ULL) {
    float mb = (float)bytes / (1024.0f * 1024.0f);
    if (mb >= 100.0f) snprintf(out, outSz, "%uM", (unsigned)(mb + 0.5f));
    else snprintf(out, outSz, "%.1fM", mb);
  } else {
    float gb = (float)bytes / (1024.0f * 1024.0f * 1024.0f);
    snprintf(out, outSz, "%.1fG", gb);
  }
}

static uint16_t fmReadLe16(const uint8_t* p) {
  return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t fmReadLe32(const uint8_t* p) {
  return (uint32_t)p[0] |
         ((uint32_t)p[1] << 8) |
         ((uint32_t)p[2] << 16) |
         ((uint32_t)p[3] << 24);
}

static const char* fmMbrTypeToFsName(uint8_t t) {
  switch (t) {
    case 0x01: return "FAT12";
    case 0x04:
    case 0x06:
    case 0x0E: return "FAT16";
    case 0x0B:
    case 0x0C: return "FAT32";
    case 0x07: return "EXFAT";
    default:   return NULL;
  }
}

static int fmStrCaseCmp(const char* a, const char* b) {
  while (*a && *b) {
    char ca = *a++;
    char cb = *b++;
    if (ca >= 'A' && ca <= 'Z') ca = (char)(ca + 32);
    if (cb >= 'A' && cb <= 'Z') cb = (char)(cb + 32);
    if (ca != cb) return (int)(unsigned char)ca - (int)(unsigned char)cb;
  }
  return (int)(unsigned char)*a - (int)(unsigned char)*b;
}

static void fmSortEntries() {
  for (uint8_t i = 1; i < fmEntryCount; i++) {
    FileManagerEntry key = fmEntries[i];
    int16_t j = (int16_t)i - 1;
    while (j >= 0) {
      bool swapNeeded = false;
      if (key.isDir != fmEntries[j].isDir) {
        swapNeeded = key.isDir; // Directories always before files
      } else {
        swapNeeded = (fmStrCaseCmp(key.name, fmEntries[j].name) < 0);
      }
      if (!swapNeeded) break;
      fmEntries[j + 1] = fmEntries[j];
      j--;
    }
    fmEntries[j + 1] = key;
  }
}

static void fmJoinPath(const char* dir, const char* name, char* out, size_t outSz) {
  if (strcmp(dir, "/") == 0) {
    snprintf(out, outSz, "/%s", name);
  } else {
    snprintf(out, outSz, "%s/%s", dir, name);
  }
}

static bool fmPopParentPath(char* pathBuf, char* poppedName, size_t poppedSz) {
  if (poppedName && poppedSz > 0) poppedName[0] = '\0';
  if (strcmp(pathBuf, "/") == 0 || pathBuf[0] == '\0') {
    return false; // Already at drive root
  }
  char* lastSlash = strrchr(pathBuf, '/');
  if (!lastSlash) {
    strcpy(pathBuf, "/");
    return true;
  }
  if (poppedName && poppedSz > 0) {
    strncpy(poppedName, lastSlash + 1, poppedSz - 1);
    poppedName[poppedSz - 1] = '\0';
  }
  if (lastSlash == pathBuf) {
    pathBuf[1] = '\0';
  } else {
    *lastSlash = '\0';
  }
  return true;
}

static FileManagerTargetApp fmDetectTargetApp(const char* name) {
  if (name == NULL || name[0] == '\0') return FM_TARGET_NONE;
  const char* dot = strrchr(name, '.');
  if (dot == NULL) return FM_TARGET_NONE;
  if (fmStrCaseCmp(dot, ".raw") == 0 || fmStrCaseCmp(dot, ".vrxp") == 0) {
    return FM_TARGET_PAINT;
  }
  if (fmStrCaseCmp(dot, ".wav") == 0) {
    return FM_TARGET_VOICE_RECORDER;
  }
  return FM_TARGET_NONE;
}

static void fmSetErrorMsg(const char* msg) {
  if (msg != NULL) {
    strncpy(fmStatusMsg, msg, sizeof(fmStatusMsg) - 1);
    fmStatusMsg[sizeof(fmStatusMsg) - 1] = '\0';
  }
  fmErrorBannerUntilMs = millis() + 2600UL;
}

static void fmFreeViewerBuf() {
  if (fmViewerBuf != NULL) {
    free(fmViewerBuf);
    fmViewerBuf = NULL;
  }
  fmViewerBufLen      = 0;
  fmViewerLineCount   = 0;
  fmViewerScroll      = 0;
  fmViewerTruncated   = false;
  fmHexBaseOffset     = 0;
  fmHexTotalRows      = 0;
  fmHexScrollRow      = 0;
  fmViewerFullPath[0] = '\0';
}

// ----------------------------------------------------------------------------
// Read-only raw FAT16/FAT32 reader for secondary MBR partitions on MicroSD
// ----------------------------------------------------------------------------

static bool fmRawFatMount(uint32_t partStartLba) {
  memset(&fmRawVol, 0, sizeof(fmRawVol));
  uint8_t bpb[512];
  if (!SD.readRAW(bpb, partStartLba)) return false;
  if (bpb[510] != 0x55 || bpb[511] != 0xAA) return false;

  uint16_t bps = fmReadLe16(bpb + 11);
  uint8_t  spc = bpb[13];
  uint16_t rsv = fmReadLe16(bpb + 14);
  uint8_t  nfat = bpb[16];
  uint16_t rootCnt = fmReadLe16(bpb + 17);
  uint16_t fatSz16 = fmReadLe16(bpb + 22);
  uint32_t fatSz32 = fmReadLe32(bpb + 36);

  if (bps != 512 || spc == 0 || nfat == 0) return false;
  uint32_t fatSz = (fatSz16 != 0) ? (uint32_t)fatSz16 : fatSz32;
  if (fatSz == 0) return false;

  uint32_t rootDirSecs = ((uint32_t)rootCnt * 32UL + (bps - 1U)) / bps;
  fmRawVol.partStartLba      = partStartLba;
  fmRawVol.bytesPerSector    = bps;
  fmRawVol.sectorsPerCluster = spc;
  fmRawVol.reservedSectors   = rsv;
  fmRawVol.numFats           = nfat;
  fmRawVol.rootEntryCount    = rootCnt;
  fmRawVol.fatSizeSectors    = fatSz;
  fmRawVol.isFat32           = (fatSz16 == 0 && rootCnt == 0);
  fmRawVol.rootCluster       = fmRawVol.isFat32 ? fmReadLe32(bpb + 44) : 0UL;
  fmRawVol.fatStartLba       = partStartLba + rsv;
  fmRawVol.rootDirStartLba   = fmRawVol.fatStartLba + (uint32_t)nfat * fatSz;
  fmRawVol.rootDirSectors    = rootDirSecs;
  fmRawVol.dataStartLba      = fmRawVol.rootDirStartLba + rootDirSecs;
  fmRawVol.valid             = true;
  return true;
}

static uint32_t fmRawFatClusterToLba(uint32_t cluster) {
  if (cluster < 2UL) return fmRawVol.dataStartLba;
  return fmRawVol.dataStartLba + (cluster - 2UL) * (uint32_t)fmRawVol.sectorsPerCluster;
}

static uint32_t fmRawFatNextCluster(uint32_t cluster) {
  if (!fmRawVol.valid || cluster < 2UL) return 0xFFFFFFFFUL;
  uint8_t secBuf[512];
  if (fmRawVol.isFat32) {
    uint32_t fatOffset = cluster * 4UL;
    uint32_t fatSec    = fmRawVol.fatStartLba + (fatOffset / 512UL);
    uint16_t entOff    = (uint16_t)(fatOffset % 512UL);
    if (!SD.readRAW(secBuf, fatSec)) return 0xFFFFFFFFUL;
    uint32_t val = fmReadLe32(secBuf + entOff) & 0x0FFFFFFFUL;
    if (val >= 0x0FFFFFF8UL || val < 2UL) return 0xFFFFFFFFUL;
    return val;
  } else {
    uint32_t fatOffset = cluster * 2UL;
    uint32_t fatSec    = fmRawVol.fatStartLba + (fatOffset / 512UL);
    uint16_t entOff    = (uint16_t)(fatOffset % 512UL);
    if (!SD.readRAW(secBuf, fatSec)) return 0xFFFFFFFFUL;
    uint16_t val = fmReadLe16(secBuf + entOff);
    if (val >= 0xFFF8U || val < 2U) return 0xFFFFFFFFUL;
    return (uint32_t)val;
  }
}

static void fmRawFatFormatShortName(const uint8_t* ent, char* out, size_t outSz) {
  size_t pos = 0;
  int8_t nameEnd = 7;
  while (nameEnd >= 0 && ent[nameEnd] == ' ') nameEnd--;
  for (int8_t i = 0; i <= nameEnd && pos + 1 < outSz; i++) {
    out[pos++] = (char)ent[i];
  }
  int8_t extEnd = 10;
  while (extEnd >= 8 && ent[extEnd] == ' ') extEnd--;
  if (extEnd >= 8 && pos + 2 < outSz) {
    out[pos++] = '.';
    for (int8_t i = 8; i <= extEnd && pos + 1 < outSz; i++) {
      out[pos++] = (char)ent[i];
    }
  }
  out[pos] = '\0';
}

static bool fmRawFatParseDirSector(const uint8_t* sec) {
  for (uint16_t off = 0; off < 512; off += 32) {
    const uint8_t* ent = sec + off;
    if (ent[0] == 0x00) return false; // End of directory
    if (ent[0] == 0xE5) continue;     // Deleted entry
    uint8_t attr = ent[11];
    if (attr == 0x0F) continue;       // VFAT LFN entry
    if (attr & 0x08) continue;        // Volume label
    if (ent[0] == '.') continue;      // Skip "." and ".."

    if (fmEntryCount >= FM_MAX_ENTRIES) return false;
    FileManagerEntry& dst = fmEntries[fmEntryCount];
    fmRawFatFormatShortName(ent, dst.name, sizeof(dst.name));
    if (dst.name[0] == '\0') continue;
    dst.isDir = ((attr & 0x10) != 0);
    dst.sizeBytes = dst.isDir ? 0UL : fmReadLe32(ent + 28);
    uint32_t hi = fmRawVol.isFat32 ? (uint32_t)fmReadLe16(ent + 20) : 0UL;
    uint32_t lo = (uint32_t)fmReadLe16(ent + 26);
    dst.startCluster = (hi << 16) | lo;
    fmEntryCount++;
  }
  return true;
}

static void fmRawFatListDir(uint32_t dirCluster) {
  fmEntryCount = 0;
  if (!fmRawVol.valid) return;
  uint8_t sec[512];

  if (!fmRawVol.isFat32 && dirCluster == 0UL) {
    // Fixed FAT16 root directory area
    for (uint32_t s = 0; s < fmRawVol.rootDirSectors; s++) {
      if (!SD.readRAW(sec, fmRawVol.rootDirStartLba + s)) break;
      if (!fmRawFatParseDirSector(sec)) break;
    }
  } else {
    uint32_t cl = (dirCluster >= 2UL) ? dirCluster : fmRawVol.rootCluster;
    uint16_t guard = 0;
    while (cl != 0xFFFFFFFFUL && cl >= 2UL && guard < 128U) {
      uint32_t lba = fmRawFatClusterToLba(cl);
      bool keepGoing = true;
      for (uint8_t s = 0; s < fmRawVol.sectorsPerCluster; s++) {
        if (!SD.readRAW(sec, lba + s)) {
          keepGoing = false;
          break;
        }
        if (!fmRawFatParseDirSector(sec)) {
          keepGoing = false;
          break;
        }
      }
      if (!keepGoing) break;
      cl = fmRawFatNextCluster(cl);
      guard++;
    }
  }
  fmSortEntries();
}

static uint32_t fmRawFatReadFile(uint32_t startCluster, uint32_t fileSize, char* outBuf, uint32_t maxBytes) {
  if (!fmRawVol.valid || startCluster < 2UL || fileSize == 0UL || maxBytes == 0UL) return 0UL;
  uint32_t toRead = (fileSize < maxBytes) ? fileSize : maxBytes;
  uint32_t copied = 0;
  uint32_t cl = startCluster;
  uint8_t sec[512];
  uint16_t guard = 0;

  while (copied < toRead && cl != 0xFFFFFFFFUL && cl >= 2UL && guard < 256U) {
    uint32_t lba = fmRawFatClusterToLba(cl);
    for (uint8_t s = 0; s < fmRawVol.sectorsPerCluster && copied < toRead; s++) {
      if (!SD.readRAW(sec, lba + s)) return copied;
      uint32_t chunk = toRead - copied;
      if (chunk > 512UL) chunk = 512UL;
      memcpy(outBuf + copied, sec, chunk);
      copied += chunk;
    }
    cl = fmRawFatNextCluster(cl);
    guard++;
  }
  return copied;
}

// ----------------------------------------------------------------------------
// Screen 1: Scan storage drives (SPIFFS + MBR FAT partitions on MicroSD)
// ----------------------------------------------------------------------------

static void fmScanDrives() {
  fmDriveCount = 0;

  // 1. Internal Flash SPIFFS partition
  if (flashFsEnsureMounted()) {
    FileManagerDrive& d = fmDrives[fmDriveCount++];
    memset(&d, 0, sizeof(d));
    d.kind       = FM_DRIVE_SPIFFS;
    d.partIndex  = 0;
    strncpy(d.label, "SPIFFS (Flash)", sizeof(d.label) - 1);
    strncpy(d.fsType, flashFsIsSpiffs() ? "SPIFFS" : "FLASH", sizeof(d.fsType) - 1);
    d.totalBytes = (uint64_t)flashFsTotalBytes();
    d.usedBytes  = (uint64_t)flashFsUsedBytes();
    d.mounted    = true;
  }

  // 2. MicroSD FAT partitions (primary VFS + any additional MBR FAT partitions)
  if (cardputerCheckSdReady(true)) {
    uint8_t mbr[512];
    bool hasMbrFat = false;
    uint8_t fatFound = 0;

    if (SD.readRAW(mbr, 0) && mbr[510] == 0x55 && mbr[511] == 0xAA) {
      for (uint8_t slot = 0; slot < 4 && fmDriveCount < FM_MAX_DRIVES; slot++) {
        uint16_t off = (uint16_t)(446U + slot * 16U);
        uint8_t pType = mbr[off + 4];
        const char* fsName = fmMbrTypeToFsName(pType);
        if (!fsName) continue;

        uint32_t startLba = fmReadLe32(mbr + off + 8);
        uint32_t secCount = fmReadLe32(mbr + off + 12);
        if (startLba == 0UL || secCount == 0UL) continue;

        // If MBR type is 0x07, verify it is exFAT rather than NTFS
        if (pType == 0x07) {
          uint8_t vbr[512];
          if (!SD.readRAW(vbr, startLba) || memcmp(vbr + 3, "EXFAT   ", 8) != 0) {
            continue;
          }
        }

        hasMbrFat = true;
        FileManagerDrive& d = fmDrives[fmDriveCount++];
        memset(&d, 0, sizeof(d));
        d.partIndex   = fatFound;
        d.mbrType     = pType;
        d.startLba    = startLba;
        d.sectorCount = secCount;
        snprintf(d.label, sizeof(d.label), "SD Part %u", (unsigned)(fatFound + 1U));
        strncpy(d.fsType, fsName, sizeof(d.fsType) - 1);

        if (fatFound == 0) {
          d.kind       = FM_DRIVE_SD_VFS;
          d.totalBytes = SD.totalBytes();
          d.usedBytes  = SD.usedBytes();
          d.mounted    = (d.totalBytes > 0ULL);
        } else {
          d.kind       = FM_DRIVE_SD_RAW;
          d.totalBytes = (uint64_t)secCount * 512ULL;
          d.usedBytes  = 0ULL;
          d.mounted    = (pType != 0x07 && pType != 0x01); // FAT16/FAT32 raw reader
        }
        fatFound++;
      }
    }

    // Superfloppy / VBR-at-LBA0 fallback if SD mounted cleanly without an MBR table
    if (!hasMbrFat && fmDriveCount < FM_MAX_DRIVES) {
      FileManagerDrive& d = fmDrives[fmDriveCount++];
      memset(&d, 0, sizeof(d));
      d.kind       = FM_DRIVE_SD_VFS;
      d.partIndex  = 0;
      strncpy(d.label, "SD Card", sizeof(d.label) - 1);
      strncpy(d.fsType, "FAT", sizeof(d.fsType) - 1);
      d.totalBytes = SD.totalBytes();
      d.usedBytes  = SD.usedBytes();
      d.mounted    = true;
    }
  }

  if (fmSelectedDriveIdx >= fmDriveCount) {
    fmSelectedDriveIdx = 0;
  }
  if (fmDriveCount <= 1) {
    snprintf(fmStatusMsg, sizeof(fmStatusMsg), "SPIFFS ready | Insert SD for FAT");
  } else {
    snprintf(fmStatusMsg, sizeof(fmStatusMsg), "Found %u drives (SPIFFS + SD)", (unsigned)fmDriveCount);
  }
}

// ----------------------------------------------------------------------------
// Screen 2: Directory loading (SPIFFS virtual dirs, SD VFS, SD Raw FAT)
// ----------------------------------------------------------------------------

static bool fmEntryExists(const char* name, bool isDir) {
  for (uint8_t i = 0; i < fmEntryCount; i++) {
    if (fmEntries[i].isDir == isDir && strcmp(fmEntries[i].name, name) == 0) {
      return true;
    }
  }
  return false;
}

static void fmLoadSpiffsDir(const char* dirPath) {
  fmEntryCount = 0;
  if (!flashFsEnsureMounted()) return;

  fs::FS& fsRef = flashFs();
  File root = fsRef.open("/");
  if (!root) return;

  size_t dirLen = strlen(dirPath);
  bool isRoot = (strcmp(dirPath, "/") == 0);

  File f = root.openNextFile();
  while (f && fmEntryCount < FM_MAX_ENTRIES) {
    const char* rawName = f.name();
    if (rawName && rawName[0] != '\0') {
      char norm[FM_PATH_MAX];
      if (rawName[0] == '/') {
        strncpy(norm, rawName, sizeof(norm) - 1);
        norm[sizeof(norm) - 1] = '\0';
      } else {
        snprintf(norm, sizeof(norm), "/%s", rawName);
      }

      const char* rel = NULL;
      if (isRoot) {
        rel = norm + 1;
      } else if (strncmp(norm, dirPath, dirLen) == 0 && norm[dirLen] == '/') {
        rel = norm + dirLen + 1;
      }

      if (rel && rel[0] != '\0') {
        const char* slash = strchr(rel, '/');
        if (slash != NULL) {
          // Virtual subfolder inside SPIFFS
          size_t segLen = (size_t)(slash - rel);
          if (segLen > 0 && segLen < FM_NAME_MAX) {
            char subDir[FM_NAME_MAX];
            memcpy(subDir, rel, segLen);
            subDir[segLen] = '\0';
            if (!fmEntryExists(subDir, true)) {
              FileManagerEntry& e = fmEntries[fmEntryCount++];
              strncpy(e.name, subDir, sizeof(e.name) - 1);
              e.name[sizeof(e.name) - 1] = '\0';
              e.isDir        = true;
              e.sizeBytes    = 0;
              e.startCluster = 0;
            }
          }
        } else {
          // File directly inside current directory
          if (!fmEntryExists(rel, false)) {
            FileManagerEntry& e = fmEntries[fmEntryCount++];
            strncpy(e.name, rel, sizeof(e.name) - 1);
            e.name[sizeof(e.name) - 1] = '\0';
            e.isDir        = f.isDirectory();
            e.sizeBytes    = e.isDir ? 0UL : (uint32_t)f.size();
            e.startCluster = 0;
          }
        }
      }
    }
    f.close();
    f = root.openNextFile();
  }
  root.close();
  fmSortEntries();
}

static void fmLoadSdVfsDir(const char* dirPath) {
  fmEntryCount = 0;
  if (!cardputerCheckSdReady(false)) return;

  File dir = SD.open(dirPath);
  if (!dir || !dir.isDirectory()) {
    if (dir) dir.close();
    return;
  }

  File f = dir.openNextFile();
  while (f && fmEntryCount < FM_MAX_ENTRIES) {
    const char* rawName = f.name();
    if (rawName && rawName[0] != '\0') {
      const char* base = strrchr(rawName, '/');
      base = base ? (base + 1) : rawName;
      if (base[0] != '\0' && strcmp(base, ".") != 0 && strcmp(base, "..") != 0) {
        FileManagerEntry& e = fmEntries[fmEntryCount++];
        strncpy(e.name, base, sizeof(e.name) - 1);
        e.name[sizeof(e.name) - 1] = '\0';
        e.isDir        = f.isDirectory();
        e.sizeBytes    = e.isDir ? 0UL : (uint32_t)f.size();
        e.startCluster = 0;
      }
    }
    f.close();
    f = dir.openNextFile();
  }
  dir.close();
  fmSortEntries();
}

static void fmLoadCurrentDirectory() {
  fmEntryCount = 0;
  if (fmActiveDriveIdx >= fmDriveCount) return;
  const FileManagerDrive& d = fmDrives[fmActiveDriveIdx];
  if (d.kind == FM_DRIVE_SPIFFS) {
    fmLoadSpiffsDir(fmCurrentPath);
  } else if (d.kind == FM_DRIVE_SD_VFS) {
    fmLoadSdVfsDir(fmCurrentPath);
  } else if (d.kind == FM_DRIVE_SD_RAW) {
    uint32_t cl = (fmRawDirDepth < FM_RAW_MAX_DEPTH) ? fmRawDirClusterStack[fmRawDirDepth] : 0UL;
    fmRawFatListDir(cl);
  }
  fmSelectedEntryIdx = 0;
  fmListScroll       = 0;
  snprintf(fmStatusMsg, sizeof(fmStatusMsg), "%s | %u items", fmCurrentPath, (unsigned)fmEntryCount);
}

// ----------------------------------------------------------------------------
// Screen 3: Plain-text file viewer loader & line wrapper
// ----------------------------------------------------------------------------

static void fmBuildViewerLines() {
  fmViewerLineCount = 0;
  if (fmViewerBuf == NULL || fmViewerBufLen == 0) {
    return;
  }

  uint32_t i = 0;
  while (i < fmViewerBufLen && fmViewerLineCount < FM_VIEWER_MAX_LINES) {
    uint32_t lineStart = i;
    uint8_t  col       = 0;
    while (i < fmViewerBufLen && col < FM_VIEWER_COLS) {
      char c = fmViewerBuf[i];
      if (c == '\r') {
        i++;
        if (i < fmViewerBufLen && fmViewerBuf[i] == '\n') i++;
        break;
      }
      if (c == '\n') {
        i++;
        break;
      }
      i++;
      col++;
    }
    fmViewerLineStarts[fmViewerLineCount] = (uint16_t)lineStart;
    fmViewerLineLens[fmViewerLineCount]   = col;
    fmViewerLineCount++;
  }
}

static bool fmOpenFileViewer(const FileManagerEntry& entry) {
  fmFreeViewerBuf();
  if (fmActiveDriveIdx >= fmDriveCount) return false;
  const FileManagerDrive& d = fmDrives[fmActiveDriveIdx];

  strncpy(fmViewerName, entry.name, sizeof(fmViewerName) - 1);
  fmViewerName[sizeof(fmViewerName) - 1] = '\0';
  fmViewerFileSize = entry.sizeBytes;

  uint32_t allocSz = (entry.sizeBytes < FM_VIEWER_MAX_BYTES) ? entry.sizeBytes : FM_VIEWER_MAX_BYTES;
  if (allocSz < 64UL) allocSz = 64UL;
  fmViewerBuf = (char*)malloc(allocSz + 1U);
  if (!fmViewerBuf) {
    snprintf(fmStatusMsg, sizeof(fmStatusMsg), "Out of RAM for viewer");
    return false;
  }

  uint32_t bytesRead = 0;
  char fullPath[FM_PATH_MAX];
  fmJoinPath(fmCurrentPath, entry.name, fullPath, sizeof(fullPath));

  if (d.kind == FM_DRIVE_SPIFFS) {
    if (flashFsEnsureMounted()) {
      File f = flashFs().open(fullPath, FILE_READ);
      if (f) {
        fmViewerFileSize = (uint32_t)f.size();
        uint32_t toRead = (fmViewerFileSize < FM_VIEWER_MAX_BYTES) ? fmViewerFileSize : FM_VIEWER_MAX_BYTES;
        bytesRead = (uint32_t)f.readBytes(fmViewerBuf, toRead);
        f.close();
      }
    }
  } else if (d.kind == FM_DRIVE_SD_VFS) {
    File f = SD.open(fullPath, FILE_READ);
    if (f) {
      fmViewerFileSize = (uint32_t)f.size();
      uint32_t toRead = (fmViewerFileSize < FM_VIEWER_MAX_BYTES) ? fmViewerFileSize : FM_VIEWER_MAX_BYTES;
      bytesRead = (uint32_t)f.readBytes(fmViewerBuf, toRead);
      f.close();
    }
  } else if (d.kind == FM_DRIVE_SD_RAW) {
    bytesRead = fmRawFatReadFile(entry.startCluster, entry.sizeBytes, fmViewerBuf, FM_VIEWER_MAX_BYTES);
  }

  fmViewerBuf[bytesRead] = '\0';
  fmViewerBufLen    = bytesRead;
  fmViewerTruncated = (fmViewerFileSize > FM_VIEWER_MAX_BYTES);
  fmViewerScroll    = 0;
  fmBuildViewerLines();

  fmView = FM_VIEW_VIEWER;
  char szStr[12];
  fmFormatSize(fmViewerFileSize, szStr, sizeof(szStr));
  snprintf(fmStatusMsg, sizeof(fmStatusMsg), "%s (%s)", fmViewerName, szStr);
  return true;
}

// ----------------------------------------------------------------------------
// Screen 3b: HEX + ASCII file viewer (8 bytes/row, sliding 8 KB window)
// ----------------------------------------------------------------------------

static void fmHexEnsureWindow(uint32_t byteOffset) {
  if (fmViewerBuf == NULL || fmActiveDriveIdx >= fmDriveCount) return;
  const FileManagerDrive& d = fmDrives[fmActiveDriveIdx];
  if (d.kind == FM_DRIVE_SD_RAW) return; // Initial 8 KB window loaded at offset 0

  uint32_t needEnd = byteOffset + (uint32_t)(FM_HEX_VIS_ROWS * FM_HEX_BYTES_PER_ROW);
  if (needEnd > fmViewerFileSize) needEnd = fmViewerFileSize;

  if (byteOffset >= fmHexBaseOffset && needEnd <= fmHexBaseOffset + fmViewerBufLen) {
    return;
  }

  uint32_t newBase = byteOffset & ~0xFFFUL; // 4 KB aligned sliding window
  if (newBase > fmViewerFileSize) newBase = 0UL;

  uint32_t bytesRead = 0UL;
  if (d.kind == FM_DRIVE_SPIFFS) {
    if (flashFsEnsureMounted()) {
      File f = flashFs().open(fmViewerFullPath, FILE_READ);
      if (f) {
        if (f.seek(newBase)) {
          uint32_t avail = (fmViewerFileSize > newBase) ? (fmViewerFileSize - newBase) : 0UL;
          uint32_t toRead = (avail < FM_VIEWER_MAX_BYTES) ? avail : FM_VIEWER_MAX_BYTES;
          bytesRead = (uint32_t)f.readBytes(fmViewerBuf, toRead);
        }
        f.close();
      }
    }
  } else if (d.kind == FM_DRIVE_SD_VFS) {
    File f = SD.open(fmViewerFullPath, FILE_READ);
    if (f) {
      if (f.seek(newBase)) {
        uint32_t avail = (fmViewerFileSize > newBase) ? (fmViewerFileSize - newBase) : 0UL;
        uint32_t toRead = (avail < FM_VIEWER_MAX_BYTES) ? avail : FM_VIEWER_MAX_BYTES;
        bytesRead = (uint32_t)f.readBytes(fmViewerBuf, toRead);
      }
      f.close();
    }
  }

  fmHexBaseOffset = newBase;
  fmViewerBufLen  = bytesRead;
}

static bool fmOpenHexViewer(const FileManagerEntry& entry) {
  fmFreeViewerBuf();
  if (fmActiveDriveIdx >= fmDriveCount) return false;
  const FileManagerDrive& d = fmDrives[fmActiveDriveIdx];

  strncpy(fmViewerName, entry.name, sizeof(fmViewerName) - 1);
  fmViewerName[sizeof(fmViewerName) - 1] = '\0';
  fmJoinPath(fmCurrentPath, entry.name, fmViewerFullPath, sizeof(fmViewerFullPath));
  fmViewerFileSize = entry.sizeBytes;

  uint32_t allocSz = (entry.sizeBytes < FM_VIEWER_MAX_BYTES) ? entry.sizeBytes : FM_VIEWER_MAX_BYTES;
  if (allocSz < 64UL) allocSz = 64UL;
  fmViewerBuf = (char*)malloc(allocSz + 1U);
  if (!fmViewerBuf) {
    fmSetErrorMsg("Out of RAM for HEX viewer");
    return false;
  }

  uint32_t bytesRead = 0UL;
  if (d.kind == FM_DRIVE_SPIFFS) {
    if (flashFsEnsureMounted()) {
      File f = flashFs().open(fmViewerFullPath, FILE_READ);
      if (f) {
        fmViewerFileSize = (uint32_t)f.size();
        uint32_t toRead = (fmViewerFileSize < FM_VIEWER_MAX_BYTES) ? fmViewerFileSize : FM_VIEWER_MAX_BYTES;
        bytesRead = (uint32_t)f.readBytes(fmViewerBuf, toRead);
        f.close();
      }
    }
  } else if (d.kind == FM_DRIVE_SD_VFS) {
    File f = SD.open(fmViewerFullPath, FILE_READ);
    if (f) {
      fmViewerFileSize = (uint32_t)f.size();
      uint32_t toRead = (fmViewerFileSize < FM_VIEWER_MAX_BYTES) ? fmViewerFileSize : FM_VIEWER_MAX_BYTES;
      bytesRead = (uint32_t)f.readBytes(fmViewerBuf, toRead);
      f.close();
    }
  } else if (d.kind == FM_DRIVE_SD_RAW) {
    bytesRead = fmRawFatReadFile(entry.startCluster, entry.sizeBytes, fmViewerBuf, FM_VIEWER_MAX_BYTES);
  }

  fmViewerBufLen  = bytesRead;
  fmHexBaseOffset = 0UL;
  fmHexScrollRow  = 0UL;

  if (d.kind == FM_DRIVE_SD_RAW) {
    fmViewerTruncated = (fmViewerFileSize > FM_VIEWER_MAX_BYTES);
    fmHexTotalRows    = (fmViewerBufLen > 0UL)
                          ? ((fmViewerBufLen + FM_HEX_BYTES_PER_ROW - 1UL) / FM_HEX_BYTES_PER_ROW)
                          : 0UL;
  } else {
    fmViewerTruncated = false;
    fmHexTotalRows    = (fmViewerFileSize > 0UL)
                          ? ((fmViewerFileSize + FM_HEX_BYTES_PER_ROW - 1UL) / FM_HEX_BYTES_PER_ROW)
                          : 0UL;
  }

  fmView = FM_VIEW_HEX;
  char szStr[12];
  fmFormatSize(fmViewerFileSize, szStr, sizeof(szStr));
  snprintf(fmStatusMsg, sizeof(fmStatusMsg), "HEX %s (%s)", fmViewerName, szStr);
  return true;
}

// ----------------------------------------------------------------------------
// Open-With Dialog & Target Application Launching (Paint / Voice Recorder)
// ----------------------------------------------------------------------------

static void fmOpenDialogForSelectedFile() {
  if (fmEntryCount == 0 || fmSelectedEntryIdx >= fmEntryCount) return;
  const FileManagerEntry& e = fmEntries[fmSelectedEntryIdx];
  if (e.isDir) return;

  fmDialogTargetApp = fmDetectTargetApp(e.name);
  if (fmDialogTargetApp != FM_TARGET_NONE) {
    fmDialogOptions[0]  = FM_OPEN_TEXT;
    fmDialogOptions[1]  = FM_OPEN_TARGET;
    fmDialogOptions[2]  = FM_OPEN_HEX;
    fmDialogOptionCount = 3;
  } else {
    fmDialogOptions[0]  = FM_OPEN_TEXT;
    fmDialogOptions[1]  = FM_OPEN_HEX;
    fmDialogOptionCount = 2;
  }
  fmDialogSelectedIdx = 0;
  fmView = FM_VIEW_OPEN_DIALOG;
}

static bool fmLaunchTargetApp(const FileManagerEntry& entry) {
  if (fmActiveDriveIdx >= fmDriveCount) return false;
  const FileManagerDrive& d = fmDrives[fmActiveDriveIdx];
  char fullPath[FM_PATH_MAX];
  fmJoinPath(fmCurrentPath, entry.name, fullPath, sizeof(fullPath));

  // Release File Manager viewer memory before allocating target app buffers
  fmFreeViewerBuf();

  if (fmDialogTargetApp == FM_TARGET_PAINT) {
    bool ok = false;
    if (d.kind == FM_DRIVE_SPIFFS) {
      ok = paintOpenExternalFile(false, fullPath);
    } else if (d.kind == FM_DRIVE_SD_VFS) {
      ok = paintOpenExternalFile(true, fullPath);
    } else if (d.kind == FM_DRIVE_SD_RAW) {
      if (entry.sizeBytes > 0UL && entry.sizeBytes <= PAINT_CODEC_BUF_BYTES) {
        uint8_t* tmp = (uint8_t*)malloc(entry.sizeBytes);
        if (tmp != NULL) {
          uint32_t rd = fmRawFatReadFile(entry.startCluster, entry.sizeBytes, (char*)tmp, entry.sizeBytes);
          if (rd == entry.sizeBytes) {
            ok = paintOpenExternalFile(true, fullPath, tmp, rd);
          }
          free(tmp);
        }
      }
    }
    if (!ok) {
      fmView = FM_VIEW_LIST;
      fmSetErrorMsg("Invalid Paint .raw/.vrxp file");
      return false;
    }
    fmView = FM_VIEW_LIST;
    return true;
  }

  if (fmDialogTargetApp == FM_TARGET_VOICE_RECORDER) {
    if (d.kind == FM_DRIVE_SD_RAW) {
      fmView = FM_VIEW_LIST;
      fmSetErrorMsg("WAV play: SPIFFS or SD Part 1");
      return false;
    }
    bool ok = voiceRecorderOpenExternalFile(d.kind == FM_DRIVE_SD_VFS, fullPath);
    if (!ok) {
      fmView = FM_VIEW_LIST;
      fmSetErrorMsg("Not 16kHz IMA ADPCM WAV");
      return false;
    }
    fmView = FM_VIEW_LIST;
    return true;
  }

  fmView = FM_VIEW_LIST;
  return false;
}

static void fmExecuteDialogSelection() {
  if (fmView != FM_VIEW_OPEN_DIALOG) return;
  if (fmEntryCount == 0 || fmSelectedEntryIdx >= fmEntryCount) {
    fmView = FM_VIEW_LIST;
    return;
  }
  if (fmDialogSelectedIdx >= fmDialogOptionCount) {
    fmDialogSelectedIdx = 0;
  }
  const FileManagerEntry& e = fmEntries[fmSelectedEntryIdx];
  FileManagerOpenOption opt = fmDialogOptions[fmDialogSelectedIdx];

  if (opt == FM_OPEN_TEXT) {
    if (!fmOpenFileViewer(e)) {
      fmView = FM_VIEW_LIST;
    }
  } else if (opt == FM_OPEN_HEX) {
    if (!fmOpenHexViewer(e)) {
      fmView = FM_VIEW_LIST;
    }
  } else if (opt == FM_OPEN_TARGET) {
    fmLaunchTargetApp(e);
  }
}

// ----------------------------------------------------------------------------
// Lifecycle: Enter & Exit
// ----------------------------------------------------------------------------

void enterFileManagerScreen() {
  fmFreeViewerBuf();
  fmView               = FM_VIEW_DRIVES;
  strcpy(fmCurrentPath, "/");
  fmEntryCount         = 0;
  fmSelectedEntryIdx   = 0;
  fmListScroll         = 0;
  fmRawDirDepth        = 0;
  fmErrorBannerUntilMs = 0;
  fmScanDrives();
  currentScreen = SCREEN_FILE_MANAGER;
}

void exitFileManagerScreen() {
  fmFreeViewerBuf();
  fmErrorBannerUntilMs = 0;
}

// ----------------------------------------------------------------------------
// Navigation Actions (OK / Del / Up / Down)
// ----------------------------------------------------------------------------

static void fmActionOpenSelected() {
  if (fmView == FM_VIEW_DRIVES) {
    if (fmSelectedDriveIdx >= fmDriveCount) return;
    const FileManagerDrive& d = fmDrives[fmSelectedDriveIdx];
    if (!d.mounted) {
      snprintf(fmStatusMsg, sizeof(fmStatusMsg), "Unsupported FAT type");
      return;
    }
    fmActiveDriveIdx = fmSelectedDriveIdx;
    strcpy(fmCurrentPath, "/");
    fmRawDirDepth = 0;
    if (d.kind == FM_DRIVE_SD_RAW) {
      if (!fmRawFatMount(d.startLba)) {
        snprintf(fmStatusMsg, sizeof(fmStatusMsg), "FAT mount failed");
        return;
      }
      fmRawDirClusterStack[0] = fmRawVol.isFat32 ? fmRawVol.rootCluster : 0UL;
    }
    fmView = FM_VIEW_LIST;
    fmLoadCurrentDirectory();
    return;
  }

  if (fmView == FM_VIEW_LIST) {
    if (fmEntryCount == 0 || fmSelectedEntryIdx >= fmEntryCount) return;
    const FileManagerEntry& e = fmEntries[fmSelectedEntryIdx];
    if (e.isDir) {
      char nextPath[FM_PATH_MAX];
      fmJoinPath(fmCurrentPath, e.name, nextPath, sizeof(nextPath));
      if (fmDrives[fmActiveDriveIdx].kind == FM_DRIVE_SD_RAW) {
        if (fmRawDirDepth + 1U < FM_RAW_MAX_DEPTH) {
          fmRawDirDepth++;
          fmRawDirClusterStack[fmRawDirDepth] = e.startCluster;
        } else {
          return;
        }
      }
      strncpy(fmCurrentPath, nextPath, sizeof(fmCurrentPath) - 1);
      fmCurrentPath[sizeof(fmCurrentPath) - 1] = '\0';
      fmLoadCurrentDirectory();
    } else {
      fmOpenDialogForSelectedFile();
    }
    return;
  }

  if (fmView == FM_VIEW_OPEN_DIALOG) {
    fmExecuteDialogSelection();
  }
}

static void fmActionGoBack() {
  if (fmView == FM_VIEW_OPEN_DIALOG) {
    fmView = FM_VIEW_LIST;
    return;
  }

  if (fmView == FM_VIEW_VIEWER || fmView == FM_VIEW_HEX) {
    fmFreeViewerBuf();
    fmView = FM_VIEW_LIST;
    snprintf(fmStatusMsg, sizeof(fmStatusMsg), "%s | %u items", fmCurrentPath, (unsigned)fmEntryCount);
    return;
  }

  if (fmView == FM_VIEW_LIST) {
    char prevName[FM_NAME_MAX];
    if (!fmPopParentPath(fmCurrentPath, prevName, sizeof(prevName))) {
      fmView = FM_VIEW_DRIVES;
      fmScanDrives();
      return;
    }
    if (fmDrives[fmActiveDriveIdx].kind == FM_DRIVE_SD_RAW && fmRawDirDepth > 0) {
      fmRawDirDepth--;
    }
    fmLoadCurrentDirectory();
    // Restore focus onto the folder we just exited
    if (prevName[0] != '\0') {
      for (uint8_t i = 0; i < fmEntryCount; i++) {
        if (fmEntries[i].isDir && strcmp(fmEntries[i].name, prevName) == 0) {
          fmSelectedEntryIdx = i;
          if (fmSelectedEntryIdx >= FM_VISIBLE_LIST_ROWS) {
            fmListScroll = (uint8_t)(fmSelectedEntryIdx - FM_VISIBLE_LIST_ROWS + 1U);
          }
          break;
        }
      }
    }
  }
}

static void fmActionMove(int16_t delta) {
  if (fmView == FM_VIEW_DRIVES) {
    if (fmDriveCount == 0) return;
    int16_t next = (int16_t)fmSelectedDriveIdx + delta;
    if (next < 0) next = 0;
    if (next >= (int16_t)fmDriveCount) next = (int16_t)(fmDriveCount - 1U);
    fmSelectedDriveIdx = (uint8_t)next;
    return;
  }

  if (fmView == FM_VIEW_LIST) {
    if (fmEntryCount == 0) return;
    int16_t next = (int16_t)fmSelectedEntryIdx + delta;
    if (next < 0) next = 0;
    if (next >= (int16_t)fmEntryCount) next = (int16_t)(fmEntryCount - 1U);
    fmSelectedEntryIdx = (uint8_t)next;
    if (fmSelectedEntryIdx < fmListScroll) {
      fmListScroll = fmSelectedEntryIdx;
    }
    if (fmSelectedEntryIdx >= (uint8_t)(fmListScroll + FM_VISIBLE_LIST_ROWS)) {
      fmListScroll = (uint8_t)(fmSelectedEntryIdx - FM_VISIBLE_LIST_ROWS + 1U);
    }
    return;
  }

  if (fmView == FM_VIEW_OPEN_DIALOG) {
    if (fmDialogOptionCount == 0) return;
    int16_t next = (int16_t)fmDialogSelectedIdx + delta;
    if (next < 0) next = (int16_t)(fmDialogOptionCount - 1U);
    if (next >= (int16_t)fmDialogOptionCount) next = 0;
    fmDialogSelectedIdx = (uint8_t)next;
    return;
  }

  if (fmView == FM_VIEW_HEX) {
    uint32_t maxSc = (fmHexTotalRows > FM_HEX_VIS_ROWS)
                       ? (fmHexTotalRows - FM_HEX_VIS_ROWS)
                       : 0UL;
    int32_t nextSc = (int32_t)fmHexScrollRow + (int32_t)delta;
    if (nextSc < 0) nextSc = 0;
    if (nextSc > (int32_t)maxSc) nextSc = (int32_t)maxSc;
    fmHexScrollRow = (uint32_t)nextSc;
    return;
  }

  // Plain-text viewer scroll
  uint16_t maxSc = (fmViewerLineCount > FM_VIEWER_VIS_LINES)
                     ? (uint16_t)(fmViewerLineCount - FM_VIEWER_VIS_LINES)
                     : 0U;
  int32_t nextSc = (int32_t)fmViewerScroll + (int32_t)delta;
  if (nextSc < 0) nextSc = 0;
  if (nextSc > (int32_t)maxSc) nextSc = (int32_t)maxSc;
  fmViewerScroll = (uint16_t)nextSc;
}

// ----------------------------------------------------------------------------
// UI Rendering (Screen 1: Drives, Screen 2: Files, Screen 3: Text Viewer)
// ----------------------------------------------------------------------------

static void drawTopRightFmActionIcon() {
  uint16_t col = (fmView == FM_VIEW_DRIVES) ? COLOR_ACCENT : COLOR_WARN;
  const char* lbl = (fmView == FM_VIEW_DRIVES) ? "REF"
                  : ((fmView == FM_VIEW_OPEN_DIALOG || fmView == FM_VIEW_VIEWER || fmView == FM_VIEW_HEX) ? "BCK" : "UP");
  canvas.fillRoundRect(204, 2, 32, 24, 6, COLOR_HEX_FILL);
  canvas.drawRoundRect(204, 2, 32, 24, 6, col);
  canvas.setFont(&fonts::Font0);
  canvas.setTextDatum(middle_center);
  canvas.setTextColor(col, COLOR_HEX_FILL);
  canvas.drawString(lbl, 220, 14);
}

void drawFileManagerScreen() {
  canvas.fillScreen(COLOR_BG);
  drawTopStatusBar();
  drawTopLeftCloseIcon();
  drawTopRightFmActionIcon();

  char buf[52];

  if (fmView == FM_VIEW_DRIVES) {
    // Header
    canvas.setFont(&fonts::Font0);
    canvas.setTextDatum(middle_left);
    canvas.setTextColor(COLOR_ACCENT, COLOR_BG);
    canvas.drawString("FILE MANAGER: DRIVES", 8, 38);

    canvas.setTextDatum(middle_right);
    canvas.setTextColor(COLOR_SUBTEXT, COLOR_BG);
    snprintf(buf, sizeof(buf), "%u/%u", (unsigned)(fmDriveCount > 0 ? fmSelectedDriveIdx + 1U : 0U), (unsigned)fmDriveCount);
    canvas.drawString(buf, 232, 38);

    for (uint8_t i = 0; i < FM_VISIBLE_DRIVE_ROWS && i < fmDriveCount; i++) {
      const FileManagerDrive& d = fmDrives[i];
      bool sel = (i == fmSelectedDriveIdx);
      int16_t ry = (int16_t)(52 + i * 38);
      uint16_t bg  = sel ? COLOR_HEX_ACTIVE : COLOR_HEX_FILL;
      uint16_t brd = sel ? COLOR_GREEN : COLOR_HEX_BORDER;

      canvas.fillRoundRect(6, ry, 228, 34, 6, bg);
      canvas.drawRoundRect(6, ry, 228, 34, 6, brd);

      // Drive badge icon (chip for SPIFFS, SD card for FAT)
      uint16_t badgeCol = (d.kind == FM_DRIVE_SPIFFS) ? COLOR_ACCENT : COLOR_WARN;
      canvas.fillRoundRect(12, ry + 7, 26, 20, 3, COLOR_BG);
      canvas.drawRoundRect(12, ry + 7, 26, 20, 3, badgeCol);
      canvas.setFont(&fonts::Font0);
      canvas.setTextDatum(middle_center);
      canvas.setTextColor(badgeCol, COLOR_BG);
      canvas.drawString((d.kind == FM_DRIVE_SPIFFS) ? "FLS" : "SD", 25, ry + 17);

      // Drive title & FS type
      canvas.setTextDatum(top_left);
      canvas.setFont(&fonts::Font2);
      canvas.setTextColor(sel ? COLOR_GREEN : COLOR_TEXT, bg);
      canvas.drawString(d.label, 44, ry + 3);

      char totStr[12], usedStr[12];
      fmFormatSize(d.totalBytes, totStr, sizeof(totStr));
      fmFormatSize(d.usedBytes, usedStr, sizeof(usedStr));
      canvas.setFont(&fonts::Font0);
      canvas.setTextColor(COLOR_SUBTEXT, bg);
      if (d.usedBytes > 0ULL) {
        snprintf(buf, sizeof(buf), "%s  %s / %s", d.fsType, usedStr, totStr);
      } else {
        snprintf(buf, sizeof(buf), "%s  %s", d.fsType, totStr);
      }
      canvas.drawString(buf, 44, ry + 21);

      // Right arrow indicator
      canvas.setTextDatum(middle_right);
      canvas.setTextColor(sel ? COLOR_GREEN : COLOR_SUBTEXT, bg);
      canvas.drawString(">", 228, ry + 17);
    }

    if (fmDriveCount == 1) {
      canvas.fillRoundRect(6, 134, 228, 28, 5, COLOR_HEX_FILL);
      canvas.drawRoundRect(6, 134, 228, 28, 5, COLOR_HEX_BORDER);
      canvas.setFont(&fonts::Font0);
      canvas.setTextDatum(middle_center);
      canvas.setTextColor(COLOR_SUBTEXT, COLOR_HEX_FILL);
      canvas.drawString("MicroSD not detected (insert FAT card)", 120, 148);
    }

    // Bottom status & hint bar
    canvas.fillRoundRect(6, 208, 228, 26, 5, COLOR_TOPBAR);
    canvas.drawRoundRect(6, 208, 228, 26, 5, COLOR_HEX_BORDER);
    canvas.setFont(&fonts::Font0);
    canvas.setTextDatum(middle_center);
    canvas.setTextColor(COLOR_ACCENT, COLOR_TOPBAR);
    canvas.drawString("Up/Dn:Select  OK:Open  R:Scan  Esc:Exit", 120, 221);
    return;
  }

  if (fmView == FM_VIEW_LIST || fmView == FM_VIEW_OPEN_DIALOG) {
    const FileManagerDrive& d = fmDrives[fmActiveDriveIdx];
    const char* drvPrefix = (d.kind == FM_DRIVE_SPIFFS) ? "SPIFFS" : ((d.partIndex == 0) ? "SD1" : "SD2");

    // Path header
    canvas.setFont(&fonts::Font0);
    canvas.setTextDatum(middle_left);
    canvas.setTextColor(COLOR_WARN, COLOR_BG);
    snprintf(buf, sizeof(buf), "%s:%s", drvPrefix, fmCurrentPath);
    if (strlen(buf) > 28) {
      snprintf(buf, sizeof(buf), "%s:..%s", drvPrefix, fmCurrentPath + strlen(fmCurrentPath) - 18);
    }
    canvas.drawString(buf, 8, 38);

    canvas.setTextDatum(middle_right);
    canvas.setTextColor(COLOR_SUBTEXT, COLOR_BG);
    snprintf(buf, sizeof(buf), "%u", (unsigned)fmEntryCount);
    canvas.drawString(buf, 232, 38);

    if (fmEntryCount == 0) {
      canvas.fillRoundRect(8, 72, 224, 56, 6, COLOR_HEX_FILL);
      canvas.drawRoundRect(8, 72, 224, 56, 6, COLOR_HEX_BORDER);
      canvas.setFont(&fonts::Font2);
      canvas.setTextDatum(middle_center);
      canvas.setTextColor(COLOR_SUBTEXT, COLOR_HEX_FILL);
      canvas.drawString("(Empty folder)", 120, 94);
      canvas.setFont(&fonts::Font0);
      canvas.drawString("Press Del to go back", 120, 114);
    } else {
      for (uint8_t row = 0; row < FM_VISIBLE_LIST_ROWS; row++) {
        uint8_t idx = (uint8_t)(fmListScroll + row);
        if (idx >= fmEntryCount) break;
        const FileManagerEntry& e = fmEntries[idx];
        bool sel = (idx == fmSelectedEntryIdx);
        int16_t ry = (int16_t)(52 + row * 26);
        uint16_t bg  = sel ? COLOR_HEX_ACTIVE : COLOR_HEX_FILL;
        uint16_t brd = sel ? COLOR_GREEN : COLOR_HEX_BORDER;

        canvas.fillRoundRect(6, ry, 228, 24, 5, bg);
        canvas.drawRoundRect(6, ry, 228, 24, 5, brd);

        // Mini folder or file icon
        if (e.isDir) {
          canvas.fillRect(12, ry + 6, 6, 3, COLOR_WARN);
          canvas.fillRoundRect(12, ry + 8, 12, 9, 2, COLOR_WARN);
        } else {
          FileManagerTargetApp tgt = fmDetectTargetApp(e.name);
          uint16_t icoCol = (tgt == FM_TARGET_PAINT) ? COLOR_GREEN
                          : ((tgt == FM_TARGET_VOICE_RECORDER) ? COLOR_WARN : COLOR_ACCENT);
          canvas.drawRect(13, ry + 6, 10, 12, icoCol);
          canvas.drawFastHLine(15, ry + 10, 6, icoCol);
          canvas.drawFastHLine(15, ry + 13, 5, icoCol);
        }

        // Truncated name
        char nameDisp[24];
        strncpy(nameDisp, e.name, 22);
        nameDisp[22] = '\0';
        if (strlen(e.name) > 22) {
          nameDisp[20] = '.';
          nameDisp[21] = '.';
        }
        canvas.setFont(&fonts::Font0);
        canvas.setTextDatum(middle_left);
        canvas.setTextColor(e.isDir ? COLOR_WARN : (sel ? COLOR_GREEN : COLOR_TEXT), bg);
        canvas.drawString(nameDisp, 29, ry + 12);

        // Right metadata: <DIR> or size
        canvas.setTextDatum(middle_right);
        if (e.isDir) {
          canvas.setTextColor(COLOR_WARN, bg);
          canvas.drawString("<DIR>", 228, ry + 12);
        } else {
          char sz[12];
          fmFormatSize(e.sizeBytes, sz, sizeof(sz));
          canvas.setTextColor(COLOR_SUBTEXT, bg);
          canvas.drawString(sz, 228, ry + 12);
        }
      }
    }

    // Bottom hint / error status bar
    bool showErr = (fmErrorBannerUntilMs != 0UL && (int32_t)(fmErrorBannerUntilMs - millis()) > 0);
    canvas.fillRoundRect(6, 210, 228, 24, 5, showErr ? 0x3800 : COLOR_TOPBAR);
    canvas.drawRoundRect(6, 210, 228, 24, 5, showErr ? COLOR_RED : COLOR_HEX_BORDER);
    canvas.setFont(&fonts::Font0);
    canvas.setTextDatum(middle_center);
    canvas.setTextColor(showErr ? COLOR_RED : COLOR_ACCENT, showErr ? 0x3800 : COLOR_TOPBAR);
    canvas.drawString(showErr ? fmStatusMsg : "OK:Open  Del:Up  Up/Dn:Move  Esc:Exit", 120, 222);

    if (fmView == FM_VIEW_OPEN_DIALOG) {
      // Centered Open-With modal dialog (x=16..224, y=44..198)
      canvas.fillRoundRect(16, 44, 208, 154, 8, 0x0841);
      canvas.drawRoundRect(16, 44, 208, 154, 8, COLOR_ACCENT);
      canvas.drawRoundRect(17, 45, 206, 152, 7, COLOR_ACCENT);

      canvas.setFont(&fonts::Font2);
      canvas.setTextDatum(middle_center);
      canvas.setTextColor(COLOR_ACCENT, 0x0841);
      canvas.drawString("Open file with:", 120, 58);

      if (fmSelectedEntryIdx < fmEntryCount) {
        const FileManagerEntry& selFile = fmEntries[fmSelectedEntryIdx];
        char szStr[12];
        fmFormatSize(selFile.sizeBytes, szStr, sizeof(szStr));
        char subDisp[34];
        snprintf(subDisp, sizeof(subDisp), "%s (%s)", selFile.name, szStr);
        if (strlen(subDisp) > 30) {
          subDisp[28] = '.';
          subDisp[29] = '.';
          subDisp[30] = '\0';
        }
        canvas.setFont(&fonts::Font0);
        canvas.setTextColor(COLOR_SUBTEXT, 0x0841);
        canvas.drawString(subDisp, 120, 75);
      }

      canvas.drawFastHLine(24, 85, 192, COLOR_HEX_BORDER);

      for (uint8_t i = 0; i < fmDialogOptionCount; i++) {
        int16_t oy = (int16_t)(91 + i * 30);
        bool sel = (i == fmDialogSelectedIdx);
        FileManagerOpenOption opt = fmDialogOptions[i];

        uint16_t bg  = sel ? COLOR_HEX_ACTIVE : COLOR_HEX_FILL;
        uint16_t brd = sel ? COLOR_GREEN : COLOR_HEX_BORDER;
        canvas.fillRoundRect(24, oy, 192, 26, 5, bg);
        canvas.drawRoundRect(24, oy, 192, 26, 5, brd);

        const char* optName  = "Text viewer";
        const char* optBadge = "TXT";
        uint16_t badgeCol    = COLOR_ACCENT;
        if (opt == FM_OPEN_TARGET) {
          if (fmDialogTargetApp == FM_TARGET_PAINT) {
            optName = "Paint";
          } else {
            optName = "Voice recorder";
          }
          optBadge = "APP";
          badgeCol = COLOR_GREEN;
        } else if (opt == FM_OPEN_HEX) {
          optName  = "HEX viewer";
          optBadge = "HEX";
          badgeCol = COLOR_WARN;
        }

        // Badge pill on right side of option row
        canvas.fillRoundRect(182, oy + 5, 28, 16, 3, COLOR_BG);
        canvas.drawRoundRect(182, oy + 5, 28, 16, 3, badgeCol);
        canvas.setFont(&fonts::Font0);
        canvas.setTextDatum(middle_center);
        canvas.setTextColor(badgeCol, COLOR_BG);
        canvas.drawString(optBadge, 196, oy + 13);

        // Numbered option label on left
        char optBuf[28];
        snprintf(optBuf, sizeof(optBuf), "%s%u. %s", sel ? "> " : "  ", (unsigned)(i + 1U), optName);
        canvas.setTextDatum(middle_left);
        canvas.setTextColor(sel ? COLOR_GREEN : COLOR_TEXT, bg);
        canvas.drawString(optBuf, 30, oy + 13);
      }

      canvas.setFont(&fonts::Font0);
      canvas.setTextDatum(middle_center);
      canvas.setTextColor(COLOR_SUBTEXT, 0x0841);
      canvas.drawString("Up/Dn:Pick  OK:Open  Del:Back", 120, 189);
    }
    return;
  }

  if (fmView == FM_VIEW_HEX) {
    // Screen 3b: HEX + ASCII viewer
    canvas.setFont(&fonts::Font0);
    canvas.setTextDatum(middle_left);
    canvas.setTextColor(COLOR_WARN, COLOR_BG);
    char titleDisp[20];
    strncpy(titleDisp, fmViewerName, 18);
    titleDisp[18] = '\0';
    canvas.drawString(titleDisp, 8, 37);

    canvas.setTextDatum(middle_right);
    canvas.setTextColor(COLOR_SUBTEXT, COLOR_BG);
    char szStr[12];
    fmFormatSize(fmViewerFileSize, szStr, sizeof(szStr));
    uint32_t topOff = fmHexScrollRow * FM_HEX_BYTES_PER_ROW;
    snprintf(buf, sizeof(buf), "HEX %05lX/%s%s", (unsigned long)(topOff & 0xFFFFFUL), szStr, fmViewerTruncated ? "+" : "");
    canvas.drawString(buf, 232, 37);

    // Hex canvas panel
    canvas.fillRoundRect(4, 46, 232, 162, 5, 0x0841);
    canvas.drawRoundRect(4, 46, 232, 162, 5, COLOR_HEX_BORDER);

    canvas.setFont(&fonts::Font0);
    canvas.setTextDatum(top_left);
    if (fmHexTotalRows == 0UL || fmViewerBuf == NULL) {
      canvas.setTextColor(COLOR_SUBTEXT, 0x0841);
      canvas.drawString("(Empty or unreadable file)", 12, 60);
    } else {
      fmHexEnsureWindow(fmHexScrollRow * FM_HEX_BYTES_PER_ROW);
      canvas.drawFastVLine(166, 49, 156, COLOR_HEX_BORDER);

      static const int16_t HEX_COL_X[FM_HEX_BYTES_PER_ROW] = { 42, 57, 72, 87, 105, 120, 135, 150 };
      char offStr[8];
      char hexStr[4];
      char ascChar[2] = { ' ', '\0' };

      for (uint8_t row = 0; row < FM_HEX_VIS_ROWS; row++) {
        uint32_t rowIdx = fmHexScrollRow + (uint32_t)row;
        if (rowIdx >= fmHexTotalRows) break;
        uint32_t rowOff = rowIdx * FM_HEX_BYTES_PER_ROW;
        int16_t ry = (int16_t)(52 + row * 15);

        snprintf(offStr, sizeof(offStr), "%05lX", (unsigned long)(rowOff & 0xFFFFFUL));
        canvas.setTextColor(COLOR_WARN, 0x0841);
        canvas.drawString(offStr, 8, ry);

        for (uint8_t b = 0; b < FM_HEX_BYTES_PER_ROW; b++) {
          uint32_t bytePos = rowOff + (uint32_t)b;
          if (bytePos >= fmViewerFileSize) break;
          if (bytePos < fmHexBaseOffset || (bytePos - fmHexBaseOffset) >= fmViewerBufLen) break;

          uint8_t val = (uint8_t)fmViewerBuf[bytePos - fmHexBaseOffset];
          snprintf(hexStr, sizeof(hexStr), "%02X", (unsigned)val);
          canvas.setTextColor((val == 0x00U) ? COLOR_SUBTEXT : COLOR_TEXT, 0x0841);
          canvas.drawString(hexStr, HEX_COL_X[b], ry);

          bool printable = (val >= 0x20U && val <= 0x7EU);
          ascChar[0] = printable ? (char)val : '.';
          canvas.setTextColor(printable ? COLOR_GREEN : COLOR_SUBTEXT, 0x0841);
          canvas.drawString(ascChar, (int16_t)(170 + b * 6), ry);
        }
      }

      // Vertical scrollbar track when file exceeds one page
      if (fmHexTotalRows > FM_HEX_VIS_ROWS) {
        int16_t trackY = 50;
        int16_t trackH = 152;
        canvas.fillRect(231, trackY, 3, trackH, COLOR_HEX_FILL);
        int16_t thumbH = (int16_t)(((uint32_t)trackH * FM_HEX_VIS_ROWS) / fmHexTotalRows);
        if (thumbH < 14) thumbH = 14;
        uint32_t maxSc = fmHexTotalRows - FM_HEX_VIS_ROWS;
        int16_t thumbY = trackY + (int16_t)(((uint64_t)(trackH - thumbH) * fmHexScrollRow) / maxSc);
        canvas.fillRect(231, thumbY, 3, thumbH, COLOR_WARN);
      }
    }

    // Bottom hint bar
    canvas.fillRoundRect(6, 212, 228, 22, 5, COLOR_TOPBAR);
    canvas.drawRoundRect(6, 212, 228, 22, 5, COLOR_HEX_BORDER);
    canvas.setFont(&fonts::Font0);
    canvas.setTextDatum(middle_center);
    canvas.setTextColor(COLOR_ACCENT, COLOR_TOPBAR);
    canvas.drawString("Up/Dn:Row  Lt/Rt:Pg  Del:Back", 120, 223);
    return;
  }

  // Screen 3a: Plain-text file viewer
  canvas.setFont(&fonts::Font0);
  canvas.setTextDatum(middle_left);
  canvas.setTextColor(COLOR_GREEN, COLOR_BG);
  char titleDisp[24];
  strncpy(titleDisp, fmViewerName, 22);
  titleDisp[22] = '\0';
  canvas.drawString(titleDisp, 8, 37);

  canvas.setTextDatum(middle_right);
  canvas.setTextColor(COLOR_SUBTEXT, COLOR_BG);
  uint16_t curLine = (fmViewerLineCount > 0) ? (uint16_t)(fmViewerScroll + 1U) : 0U;
  snprintf(buf, sizeof(buf), "L%u/%u%s", (unsigned)curLine, (unsigned)fmViewerLineCount, fmViewerTruncated ? "+" : "");
  canvas.drawString(buf, 232, 37);

  // Text canvas panel
  canvas.fillRoundRect(4, 46, 232, 162, 5, 0x0841);
  canvas.drawRoundRect(4, 46, 232, 162, 5, COLOR_HEX_BORDER);

  canvas.setFont(&fonts::Font0);
  canvas.setTextDatum(top_left);
  if (fmViewerLineCount == 0) {
    canvas.setTextColor(COLOR_SUBTEXT, 0x0841);
    canvas.drawString("(Empty or unreadable file)", 12, 60);
  } else {
    char lineOut[FM_VIEWER_COLS + 2];
    for (uint8_t row = 0; row < FM_VIEWER_VIS_LINES; row++) {
      uint16_t li = (uint16_t)(fmViewerScroll + row);
      if (li >= fmViewerLineCount) break;
      uint16_t st  = fmViewerLineStarts[li];
      uint8_t  len = fmViewerLineLens[li];
      if (len > FM_VIEWER_COLS) len = FM_VIEWER_COLS;
      for (uint8_t c = 0; c < len; c++) {
        uint8_t ch = (uint8_t)fmViewerBuf[st + c];
        if (ch == '\t') lineOut[c] = ' ';
        else if (ch < 0x20U || ch > 0x7EU) lineOut[c] = '.';
        else lineOut[c] = (char)ch;
      }
      lineOut[len] = '\0';
      canvas.setTextColor(COLOR_TEXT, 0x0841);
      canvas.drawString(lineOut, 10, 52 + row * 15);
    }

    // Vertical scrollbar track when file exceeds one page
    if (fmViewerLineCount > FM_VIEWER_VIS_LINES) {
      int16_t trackY = 50;
      int16_t trackH = 152;
      canvas.fillRect(231, trackY, 3, trackH, COLOR_HEX_FILL);
      int16_t thumbH = (int16_t)((trackH * FM_VIEWER_VIS_LINES) / fmViewerLineCount);
      if (thumbH < 14) thumbH = 14;
      uint16_t maxSc = (uint16_t)(fmViewerLineCount - FM_VIEWER_VIS_LINES);
      int16_t thumbY = trackY + (int16_t)(((uint32_t)(trackH - thumbH) * fmViewerScroll) / maxSc);
      canvas.fillRect(231, thumbY, 3, thumbH, COLOR_GREEN);
    }
  }

  // Bottom hint bar
  canvas.fillRoundRect(6, 212, 228, 22, 5, COLOR_TOPBAR);
  canvas.drawRoundRect(6, 212, 228, 22, 5, COLOR_HEX_BORDER);
  canvas.setFont(&fonts::Font0);
  canvas.setTextDatum(middle_center);
  canvas.setTextColor(COLOR_ACCENT, COLOR_TOPBAR);
  canvas.drawString("Up/Dn:Line  Lt/Rt:Page  Del:Back", 120, 223);
}

// ----------------------------------------------------------------------------
// Input Handlers: Tap & 56-Key Cardputer Keyboard
// ----------------------------------------------------------------------------

void handleFileManagerScreenTap(int16_t x, int16_t y) {
  if (x <= 42 && y <= 32) {
    exitFileManagerScreen();
    currentScreen = SCREEN_MAIN_MENU;
    renderCurrentScreen();
    return;
  }
  if (x >= 196 && y <= 32) {
    if (fmView == FM_VIEW_DRIVES) {
      fmScanDrives();
    } else {
      fmActionGoBack();
    }
    renderCurrentScreen();
    return;
  }

  if (fmView == FM_VIEW_DRIVES) {
    for (uint8_t i = 0; i < FM_VISIBLE_DRIVE_ROWS && i < fmDriveCount; i++) {
      int16_t ry = (int16_t)(52 + i * 38);
      if (y >= ry && y < ry + 34 && x >= 6 && x <= 234) {
        fmSelectedDriveIdx = i;
        fmActionOpenSelected();
        renderCurrentScreen();
        return;
      }
    }
    return;
  }

  if (fmView == FM_VIEW_OPEN_DIALOG) {
    for (uint8_t i = 0; i < fmDialogOptionCount; i++) {
      int16_t oy = (int16_t)(91 + i * 30);
      if (y >= oy && y < oy + 26 && x >= 24 && x <= 216) {
        fmDialogSelectedIdx = i;
        fmExecuteDialogSelection();
        renderCurrentScreen();
        return;
      }
    }
    // Tap outside modal dismisses dialog back to file list
    if (x < 16 || x > 224 || y < 44 || y > 198) {
      fmView = FM_VIEW_LIST;
      renderCurrentScreen();
    }
    return;
  }

  if (fmView == FM_VIEW_LIST) {
    for (uint8_t row = 0; row < FM_VISIBLE_LIST_ROWS; row++) {
      uint8_t idx = (uint8_t)(fmListScroll + row);
      if (idx >= fmEntryCount) break;
      int16_t ry = (int16_t)(52 + row * 26);
      if (y >= ry && y < ry + 24 && x >= 6 && x <= 234) {
        fmSelectedEntryIdx = idx;
        fmActionOpenSelected();
        renderCurrentScreen();
        return;
      }
    }
    return;
  }

  if (fmView == FM_VIEW_VIEWER || fmView == FM_VIEW_HEX) {
    if (y >= 46 && y < 130) {
      fmActionMove(-5);
      renderCurrentScreen();
    } else if (y >= 130 && y <= 210) {
      fmActionMove(5);
      renderCurrentScreen();
    }
  }
}

void handleFileManagerKey(const CardputerKeyEvent& ev) {
  char ch = (ev.code >= 32 && ev.code <= 126) ? (char)ev.code : '\0';
  if (ev.code == CP_KEY_UP) {
    fmActionMove(-1);
    renderCurrentScreen();
    return;
  }
  if (ev.code == CP_KEY_DOWN) {
    fmActionMove(1);
    renderCurrentScreen();
    return;
  }
  if (ev.code == CP_KEY_LEFT) {
    if (fmView == FM_VIEW_VIEWER) {
      fmActionMove(-(int16_t)FM_VIEWER_VIS_LINES);
      renderCurrentScreen();
    } else if (fmView == FM_VIEW_HEX) {
      fmActionMove(ev.shift ? -64 : -(int16_t)FM_HEX_VIS_ROWS);
      renderCurrentScreen();
    }
    return;
  }
  if (ev.code == CP_KEY_RIGHT) {
    if (fmView == FM_VIEW_VIEWER) {
      fmActionMove((int16_t)FM_VIEWER_VIS_LINES);
      renderCurrentScreen();
    } else if (fmView == FM_VIEW_HEX) {
      fmActionMove(ev.shift ? 64 : (int16_t)FM_HEX_VIS_ROWS);
      renderCurrentScreen();
    }
    return;
  }
  if (fmView == FM_VIEW_OPEN_DIALOG && ch >= '1' && ch <= '3') {
    uint8_t idx = (uint8_t)(ch - '1');
    if (idx < fmDialogOptionCount) {
      fmDialogSelectedIdx = idx;
      fmExecuteDialogSelection();
      renderCurrentScreen();
    }
    return;
  }
  if (ev.code == CP_KEY_ENTER || ch == ' ') {
    fmActionOpenSelected();
    renderCurrentScreen();
    return;
  }
  if (ev.code == CP_KEY_BACKSPACE || ev.code == CP_KEY_DEL) {
    fmActionGoBack();
    renderCurrentScreen();
    return;
  }
  if ((ch == 'r' || ch == 'R') && fmView == FM_VIEW_DRIVES) {
    fmScanDrives();
    renderCurrentScreen();
    return;
  }
}

#endif // APP_FILE_MANAGER_H
