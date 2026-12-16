/*
 * UAE - The Un*x Amiga Emulator
 *
 * Support for IPF/CAPS disk images
 *
 * Copyright 2004-2007 Richard Drummond
 *
 * Based on Win32 CAPS code by Toni Wilen
 */

#include "sysconfig.h"
#include "sysdeps.h"

#ifdef CAPS

//#include "caps.h"
#include "zfile.h"
#include "caps/capsimage.h"

static CapsLong caps_cont[4]= {-1, -1, -1, -1};
static int caps_locked[4];
static int caps_flags = DI_LOCK_DENVAR|DI_LOCK_DENNOISE|DI_LOCK_NOISE|DI_LOCK_UPDATEFD|DI_LOCK_TYPE;
#define LIB_TYPE 1

#ifndef HAVE_CAPS_CAPSIMAGE_H
#if !defined HAVE_FRAMEWORK_CAPSIMAGE
#include "uae_dlopen.h"

#ifdef __LIBRETRO__
#include "libretro-core.h"
extern char retro_system_directory[];
extern bool retro_message;
extern char retro_message_msg[1024];
char CAPSLIB_PATH[RETRO_PATH_MAX];
#ifdef __ANDROID__
#include <dlfcn.h>
#include <file/file_path.h>
#endif
#endif

#ifdef _WIN32
#define CAPSLIB_NAME    "capsimg.dll"
#else
#define CAPSLIB_NAME    "capsimg.so"
#endif

/*
 * Repository for function pointers to the CAPSLib routines
 * which gets filled when we link at run-time
 *
 * We don't symbolically link on the Amiga, so don't need
 * this there
 */
struct {
  void *handle;
  CapsLong (*CAPSInit)(void);
  CapsLong (*CAPSExit)(void);
  CapsLong (*CAPSAddImage)(void);
  CapsLong (*CAPSRemImage)(CapsLong id);
  CapsLong (*CAPSLockImage)(CapsLong id, char *name);
  CapsLong (*CAPSLockImageMemory)(CapsLong id, CapsUByte *buffer, CapsULong length, CapsULong flag);
  CapsLong (*CAPSUnlockImage)(CapsLong id);
  CapsLong (*CAPSLoadImage)(CapsLong id, CapsULong flag);
  CapsLong (*CAPSGetImageInfo)(struct CapsImageInfo *pi, CapsLong id);
  CapsLong (*CAPSLockTrack)(struct CapsTrackInfo *pi, CapsLong id, CapsULong cylinder, CapsULong head, CapsULong flag);
  CapsLong (*CAPSUnlockTrack)(CapsLong id, CapsULong cylinder, CapsULong head);
  CapsLong (*CAPSUnlockAllTracks)(CapsLong id);
  char *(*CAPSGetPlatformName)(CapsULong pid);
  CapsLong (*CAPSGetVersionInfo)(struct CapsVersionInfo *pi, CapsULong flag);
} capslib;

/*
 * The Unix/dlopen method for loading and linking the CAPSLib plug-in
 */
static int load_capslib (void)
{
    /* This could be done more elegantly ;-) */

#ifdef __LIBRETRO__
#ifdef __ANDROID__
    /* Core directory, wherever the frontend loaded the core from */
    Dl_info core_info;
    CAPSLIB_PATH[0] = '\0';
    if (dladdr((void*)load_capslib, &core_info) && core_info.dli_fname)
    {
        strlcpy(CAPSLIB_PATH, core_info.dli_fname, RETRO_PATH_MAX);
        path_basedir(CAPSLIB_PATH);
        strlcat(CAPSLIB_PATH, CAPSLIB_NAME, RETRO_PATH_MAX);
    }
    if (!path_is_valid(CAPSLIB_PATH))
        snprintf(CAPSLIB_PATH, RETRO_PATH_MAX, "%s%c%s", "/data/user/0/com.retroarch/cores", DIR_SEP_CHR, CAPSLIB_NAME);
    if (!path_is_valid(CAPSLIB_PATH))
        snprintf(CAPSLIB_PATH, RETRO_PATH_MAX, "%s%c%s", "/data/user/0/com.retroarch.aarch64/cores", DIR_SEP_CHR, CAPSLIB_NAME);
    if (!path_is_valid(CAPSLIB_PATH))
        snprintf(CAPSLIB_PATH, RETRO_PATH_MAX, "%s%c%s", "/data/user/0/com.retroarch.ra32/cores", DIR_SEP_CHR, CAPSLIB_NAME);
#else
    snprintf(CAPSLIB_PATH, RETRO_PATH_MAX, "%s%c%s", retro_system_directory, DIR_SEP_CHR, CAPSLIB_NAME);
#endif
    if (!path_is_valid(CAPSLIB_PATH))
        snprintf(CAPSLIB_PATH, RETRO_PATH_MAX, "%s", CAPSLIB_NAME);
    if (!path_is_valid(CAPSLIB_PATH))
    {
        snprintf(retro_message_msg, sizeof(retro_message_msg), "CAPS library '%s' not found!", CAPSLIB_NAME);
        retro_message = true;
    }
    if ((capslib.handle = uae_dlopen(CAPSLIB_PATH))) {
#else
    if ((capslib.handle = uae_dlopen(CAPSLIB_NAME))) {
#endif
    write_log (CAPSLIB_NAME " opened\n");
	capslib.CAPSInit            = uae_dlsym (capslib.handle, "CAPSInit");            if (capslib.CAPSInit == NULL) return 0;
	capslib.CAPSExit            = uae_dlsym (capslib.handle, "CAPSExit");            if (capslib.CAPSExit == NULL) return 0;
	capslib.CAPSAddImage        = uae_dlsym (capslib.handle, "CAPSAddImage");        if (capslib.CAPSAddImage == NULL) return 0;
	capslib.CAPSRemImage        = uae_dlsym (capslib.handle, "CAPSRemImage");        if (capslib.CAPSRemImage == NULL) return 0;
	capslib.CAPSLockImage       = uae_dlsym (capslib.handle, "CAPSLockImage");       if (capslib.CAPSLockImage == NULL) return 0;
	capslib.CAPSLockImageMemory = uae_dlsym (capslib.handle, "CAPSLockImageMemory"); if (capslib.CAPSLockImageMemory == NULL) return 0;
	capslib.CAPSUnlockImage     = uae_dlsym (capslib.handle, "CAPSUnlockImage");     if (capslib.CAPSUnlockImage == NULL) return 0;
	capslib.CAPSLoadImage       = uae_dlsym (capslib.handle, "CAPSLoadImage");       if (capslib.CAPSLoadImage == NULL) return 0;
	capslib.CAPSGetImageInfo    = uae_dlsym (capslib.handle, "CAPSGetImageInfo");    if (capslib.CAPSGetImageInfo == NULL) return 0;
	capslib.CAPSLockTrack       = uae_dlsym (capslib.handle, "CAPSLockTrack");       if (capslib.CAPSLockTrack == NULL) return 0;
	capslib.CAPSUnlockTrack     = uae_dlsym (capslib.handle, "CAPSUnlockTrack");     if (capslib.CAPSUnlockTrack == NULL) return 0;
	capslib.CAPSUnlockAllTracks = uae_dlsym (capslib.handle, "CAPSUnlockAllTracks"); if (capslib.CAPSUnlockAllTracks == NULL) return 0;
	capslib.CAPSGetPlatformName = uae_dlsym (capslib.handle, "CAPSGetPlatformName"); if (capslib.CAPSGetPlatformName == NULL) return 0;
	capslib.CAPSGetVersionInfo  = uae_dlsym (capslib.handle, "CAPSGetVersionInfo");  if (capslib.CAPSGetVersionInfo == NULL) return 0;
	if (capslib.CAPSInit() != imgeOk)
		write_log ("Error while opening " CAPSLIB_NAME "\n");
	    return 1;
    }
    write_log ("Unable to open " CAPSLIB_NAME "\n");
    return 0;
}

/*
 * Some defines so that we don't care that CAPSLib
 * isn't statically linked
 */
#define CAPSInit            capslib.CAPSInit
#define CAPSExit            capslib.CAPSExit
#define CAPSAddImage        capslib.CAPSAddImage
#define CAPSRemImage        capslib.CAPSRemImage
#define CAPSLockImage       capslib.CAPSLockImage
#define CAPSLockImageMemory capslib.CAPSLockImageMemory
#define CAPSUnlockImage     capslib.CAPSUnlockImage
#define CAPSLoadImage       capslib.CAPSLoadImage
#define CAPSGetImageInfo    capslib.CAPSGetImageInfo
#define CAPSLockTrack       capslib.CAPSLockTrack
#define CAPSUnlockTrack     capslib.CAPSUnlockTrack
#define CAPSUnlockAllTracks capslib.CAPSUnlockAllTracks
#define CAPSGetPlatformName capslib.CAPSGetPlatformName
#define CAPSGetVersionInfo  capslib.CAPSGetVersionInfo

#else
#ifdef HAVE_FRAMEWORK_CAPSIMAGE

/*
 * On OS X we link weakly to the CAPSImage framework. Thus we can
 * let the dynamic linker take care of everything.
 */

/* We check for the existence of this symbol to tell whether the
 * the framework could be linked or not.
 */
extern CapsLong CAPSInit(void) __attribute__((weak));

static int load_capslib (void)
{
    if (CAPSInit != NULL)
	return 1;
    else
	return 0;
}

#else

#ifdef TARGET_AMIGAOS
#ifdef __amigaos4__
#define __USE_BASETYPE__
#include <exec/emulation.h>
#include <proto/exec.h>

static struct Device *CapsImageBase;

/* Emulation stubs for AmigaOS4. Ideally this should be in a separate
 * link library (until a native CAPS plug-in becomes available), but I
 * haven't been able to get that to work.
 *
 * This stuff is adapated from the machine-generated output from fdtrans.
 */
LONG CAPSInit (void)
{
    struct Library *LibBase = (struct Library *)CapsImageBase;
    LONG retval;
    ULONG *regs   = (ULONG *)(SysBase->EmuWS);
    ULONG save_A6 = regs[14];

    retval = (LONG)EmulateTags ((APTR)LibBase,
				ET_Offset,      -42, /* Hex: -0x2A */
				ET_RegisterA6,  LibBase,
				TAG_DONE);
    regs[14] = save_A6;
    return retval;
}

LONG CAPSExit (void)
{
    struct Library *LibBase = (struct Library *)CapsImageBase;
    LONG retval;
    ULONG *regs   = (ULONG *)(SysBase->EmuWS);
    ULONG save_A6 = regs[14];

    retval = (LONG)EmulateTags ((APTR)LibBase,
				ET_Offset,      -48, /* Hex: -0x30 */
				ET_RegisterA6,  LibBase,
				TAG_DONE);
    regs[14] = save_A6;
    return retval;
}

LONG CAPSAddImage (void)
{
    struct Library *LibBase = (struct Library *)CapsImageBase;
    LONG retval;
    ULONG *regs   = (ULONG *)(SysBase->EmuWS);
    ULONG save_A6 = regs[14];

    retval = (LONG)EmulateTags ((APTR)LibBase,
				ET_Offset,      -54, /* Hex: -0x36 */
				ET_RegisterA6,  LibBase,
				TAG_DONE);
    regs[14] = save_A6;
    return retval;
}

LONG CAPSRemImage (LONG id)
{
    struct Library *LibBase = (struct Library*) CapsImageBase;
    LONG retval;
    ULONG *regs   = (ULONG *)(SysBase->EmuWS);
    ULONG save_A6 = regs[14];

    retval = (LONG)EmulateTags ((APTR)LibBase,
				ET_Offset,      -60, /* Hex: -0x3C */
				ET_RegisterD0,  id,
				ET_RegisterA6,  LibBase,
				TAG_DONE);
    regs[14] = save_A6;
    return retval;
}

CapsLong CAPSLockImage (CapsLong id, char *name)
{
    struct Library *LibBase = (struct Library*)CapsImageBase;
    LONG retval;
    ULONG *regs   = (ULONG *)(SysBase->EmuWS);
    ULONG save_a0 = regs[8];
    ULONG save_A6 = regs[14];

    retval = (LONG)EmulateTags ((APTR)LibBase,
				ET_Offset,      -66, /* Hex: -0x42 */
				ET_RegisterD0,  id,
				ET_RegisterA0,  name,
				ET_RegisterA6,  LibBase,
				TAG_DONE);
    regs[8]  = save_a0;
    regs[14] = save_A6;
    return retval;
}

LONG CAPSLockImageMemory (LONG id,
			  UBYTE * buffer,
			  ULONG length,
			  ULONG flag)
{
    struct Library *LibBase = (struct Library*)CapsImageBase;
    LONG retval;
    ULONG *regs   = (ULONG *)(SysBase->EmuWS);
    ULONG save_a0 = regs[8];
    ULONG save_d2 = regs[2];
    ULONG save_A6 = regs[14];

    retval = (LONG)EmulateTags ((APTR)LibBase,
				ET_Offset,      -72, /* Hex: -0x48 */
				ET_RegisterD0,  id,
				ET_RegisterA0,  buffer,
				ET_RegisterD1,  length,
				ET_RegisterD2,  flag,
				ET_RegisterA6,  LibBase,
				TAG_DONE);
    regs[8]  = save_a0;
    regs[2]  = save_d2;
    regs[14] = save_A6;
    return retval;
}

LONG CAPSUnlockImage (LONG id)
{
    struct Library *LibBase = (struct Library*)CapsImageBase;
    LONG retval;
    ULONG *regs   = (ULONG *)(SysBase->EmuWS);
    ULONG save_A6 = regs[14];

    retval = (LONG)EmulateTags ((APTR)LibBase,
				ET_Offset,      -78, /* Hex: -0x4E */
				ET_RegisterD0,  id,
				ET_RegisterA6,  LibBase,
				TAG_DONE);
    regs[14] = save_A6;
    return retval;
}

LONG CAPSLoadImage (LONG id, ULONG flag)
{
    struct Library *LibBase = (struct Library *)CapsImageBase;
    LONG retval;
    ULONG *regs   = (ULONG *)(SysBase->EmuWS);
    ULONG save_A6 = regs[14];

    retval = (LONG)EmulateTags ((APTR)LibBase,
				ET_Offset,      -84, /* Hex: -0x54 */
				ET_RegisterD0,  id,
				ET_RegisterD1,  flag,
				ET_RegisterA6,  LibBase,
				TAG_DONE);
    regs[14] = save_A6;
    return retval;
}

LONG CAPSGetImageInfo (struct CapsImageInfo * pi, LONG id)
{
    struct Library *LibBase = (struct Library*)CapsImageBase;
    LONG retval;
    ULONG *regs   = (ULONG *)(SysBase->EmuWS);
    ULONG save_a0 = regs[8];
    ULONG save_A6 = regs[14];

    retval = (LONG)EmulateTags ((APTR)LibBase,
				ET_Offset,      -90, /* Hex: -0x5A */
				ET_RegisterA0,  pi,
				ET_RegisterD0,  id,
				ET_RegisterA6,  LibBase,
				TAG_DONE);
    regs[8]  = save_a0;
    regs[14] = save_A6;
    return retval;
}

LONG CAPSLockTrack (struct CapsTrackInfo * pi,
		    LONG id,
		    ULONG cylinder,
		    ULONG head,
		    ULONG flag)
{
    struct Library *LibBase = (struct Library*)CapsImageBase;
    LONG retval;
    ULONG *regs   = (ULONG *)(SysBase->EmuWS);
    ULONG save_a0 = regs[8];
    ULONG save_d2 = regs[2];
    ULONG save_d3 = regs[3];
    ULONG save_A6 = regs[14];

    retval = (LONG) EmulateTags((APTR)LibBase,
				ET_Offset,      -96, /* Hex: -0x60 */
				ET_RegisterA0,  pi,
				ET_RegisterD0,  id,
				ET_RegisterD1,  cylinder,
				ET_RegisterD2,  head,
				ET_RegisterD3,  flag,
				ET_RegisterA6,  LibBase,
				TAG_DONE);
    regs[8]  = save_a0;
    regs[2]  = save_d2;
    regs[3]  = save_d3;
    regs[14] = save_A6;
    return retval;
}

LONG CAPSUnlockAllTracks (LONG id)
{
    struct Library *LibBase = (struct Library*)CapsImageBase;
    LONG retval;
    ULONG *regs   = (ULONG *)(SysBase->EmuWS);
    ULONG save_A6 = regs[14];

    retval = (LONG) EmulateTags ((APTR)LibBase,
				 ET_Offset,      -108, /* Hex: -0x6C */
				 ET_RegisterD0,  id,
				 ET_RegisterA6,  LibBase,
				 TAG_DONE);
    regs[14] = save_A6;
    return retval;
}

LONG CAPSGetVersionInfo (struct CapsVersionInfo *pi, CapsULong flag)
{
    struct Library *LibBase = (struct Library*)CapsImageBase;
    LONG retval;
    ULONG *regs   = (ULONG *)(SysBase->EmuWS);
    ULONG save_a0 = regs[8];
    ULONG save_A6 = regs[14];

    retval = (LONG) EmulateTags ((APTR)LibBase,
				 ET_Offset,      -120, /* Hex: -0x78 */
				 ET_RegisterA0,  pi,
				 ET_RegisterD0,  flag,
				 ET_RegisterA6,  LibBase,
				 TAG_DONE);
    regs[8]  = save_a0;
    regs[14] = save_A6;
    return retval;
}

#else

#if 0
/* proto file is broken in current CAPS API */
#include <proto/capsimage.h>
#else
#if defined __GNUC__ && !defined __amigaos4__
#include <inline/capsimage.h>
static struct Device *CapsImageBase;
#endif
#endif
#endif

#include <proto/exec.h>

static struct MsgPort   *CAPS_MsgPort;
static struct IORequest *CAPS_IOReq;

static void unload_capslib (void)
{
    CloseDevice (CAPS_IOReq);
    DeleteIORequest (CAPS_IOReq);
    DeleteMsgPort (CAPS_MsgPort);
}

static int load_capslib (void)
{
    if ((CAPS_MsgPort = CreateMsgPort ())) {
	if ((CAPS_IOReq = CreateIORequest (CAPS_MsgPort, sizeof(struct IORequest)))) {
	    if (!OpenDevice(CAPS_NAME, 0, CAPS_IOReq, 0)) {
		CapsImageBase = CAPS_IOReq->io_Device;
		if (CapsImageBase->dd_Library.lib_Version >= 2) {
		    if (CAPSInit () == imgeOk) {
			atexit (unload_capslib);
			return 1;
		    }
		} else
		    write_log ("CAPS: Please install capsimage.device version 2 or newer.\n");

		CloseDevice (CAPS_IOReq);
	    }
	    DeleteIORequest (CAPS_IOReq);
	}
	DeleteMsgPort (CAPS_MsgPort);
    }
    return 0;
}

#else

/*
 * Sorry, we don't know how to load the CAPSLib plug-in
 * on other systems yet . ..
 */
static int load_capslib (void)
{
    return 0;
}

#endif
#endif
#endif
#endif //HAVE_CAPS_CAPSIMAGE_H

/*
 * CAPS support proper starts here
 *
 * This is more or less a straight copy of Toni's Win32 code
 */
int caps_init (void)
{
    static int init, noticed;
    unsigned int i;
    struct CapsVersionInfo cvi;

#ifndef HAVE_CAPS_CAPSIMAGE_H
    if (init)
		return 1;

	if (!load_capslib ()) {
		write_log ("Failed to load CAPS plug-in.\n");
		if (noticed)
		    return 0;
		gui_message ("This disk image needs the C.A.P.S. plugin "
			     "which is available from "
			     "http://www.softpres.org/download");
		noticed = 1;
		return 0;
    }
#endif //HAVE_CAPS_CAPSIMAGE_H
    init = 1;
    cvi.type = LIB_TYPE;
	CAPSGetVersionInfo (&cvi, 0);
    write_log ("CAPS: library version %d.%d\n", cvi.release, cvi.revision);
    for (i = 0; i < 4; i++)
		caps_cont[i] = CAPSAddImage ();

    return 1;
}

void caps_unloadimage (unsigned int drv)
{
    if (!caps_locked[drv])
	return;
    CAPSUnlockAllTracks (caps_cont[drv]);
    CAPSUnlockImage (caps_cont[drv]);
    caps_locked[drv] = 0;
}

int caps_loadimage (struct zfile *zf, unsigned int drv, unsigned int *num_tracks)
{
    struct CapsImageInfo ci;
    int len, ret;
    uae_u8 *buf;
    char s1[100];
    struct CapsDateTimeExt *cdt;

    if (!caps_init ())
	return 0;
    caps_unloadimage (drv);
    zfile_fseek (zf, 0, SEEK_END);
    len = zfile_ftell (zf);
    zfile_fseek (zf, 0, SEEK_SET);
    buf = xmalloc (uae_u8, len);
    if (!buf)
	return 0;
    if (zfile_fread (buf, len, 1, zf) == 0)
	return 0;
    ret = CAPSLockImageMemory (caps_cont[drv], buf, len, 0);
    xfree (buf);
    if (ret != imgeOk)
	return 0;
    caps_locked[drv] = 1;
    CAPSGetImageInfo (&ci, caps_cont[drv]);
    *num_tracks = (ci.maxcylinder - ci.mincylinder + 1) * (ci.maxhead - ci.minhead + 1);
    CAPSLoadImage (caps_cont[drv], caps_flags);
    cdt = &ci.crdt;
    sprintf (s1, "%d.%d.%d %d:%d:%d", cdt->day, cdt->month, cdt->year, cdt->hour, cdt->min, cdt->sec);
    write_log ("CAPS: type:%d date:%s rel:%d rev:%d\n",
	       ci.type, s1, ci.release, ci.revision);
    return 1;
}

int caps_loadrevolution (uae_u16 *mfmbuf, uae_u16 *tracktiming, int drv, int track, int *tracklength, int *nextrev, bool track_access_done)
{
    unsigned int len, i;
    uae_u16 *mfm;
    struct CapsTrackInfoT1 ci;

    ci.type = LIB_TYPE;
    CAPSLockTrack ((struct CapsTrackInfo *)&ci, caps_cont[drv], track / 2, track & 1, caps_flags);
    len = ci.tracklen;
    *tracklength = len * 8;
    mfm = mfmbuf;
    for (i = 0; i < (len + 1) / 2; i++) {
	uae_u8 *data = ci.trackbuf + i * 2;
	*mfm++ = 256 * *data + *(data + 1);
    }
    return 1;
}

int caps_loadtrack (uae_u16 *mfmbuf, uae_u16 *tracktiming, int drv, int track, int *tracklength, int *multirev, int *gapoffset, int *nextrev, bool sametrack)
{
    unsigned int i, len, type;
    uae_u16 *mfm;
    struct CapsTrackInfoT1 ci;

    ci.type = LIB_TYPE;
	if (tracktiming)
	    *tracktiming = 0;
    CAPSLockTrack ((struct CapsTrackInfo *)&ci, caps_cont[drv], track / 2, track & 1, caps_flags);
    mfm = mfmbuf;
    *multirev = (ci.type & CTIT_FLAG_FLAKEY) ? 1 : 0;
    type = ci.type & CTIT_MASK_TYPE;
    len = ci.tracklen;
    *tracklength = len * 8;
	*gapoffset = ci.overlap >= 0 ? ci.overlap * 8 : -1;
    for (i = 0; i < (len + 1) / 2; i++) {
		uae_u8 *data = ci.trackbuf + i * 2;
		*mfm++ = 256 * *data + *(data + 1);
    }
	if (ci.timelen > 0 && tracktiming) {
		for (i = 0; i < ci.timelen; i++)
		    tracktiming[i] = (uae_u16)ci.timebuf[i];
    }
    return 1;
}

#else /* #ifdef CAPS */

/* Stop OS X linker complaining about empty link library */

void caps_dummy (void);
void caps_dummy (void)
{
}

#endif
