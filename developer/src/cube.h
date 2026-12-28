/* cube.h - streaming Adobe/Resolve .cube 3D LUT -> GX80 9x9x9 YCbCr table (same bytes as tools/cube2gx3.py except
 * +-1 LSB where the float reference lands on a rounding tie: integer maths here; emu.py checks this),
 * plus the SD-card listing of a:\LUTS\*.CUB through the firmware's directory API (map/fs-directory.md).
 * Pass dayFS, 19 Nov 2026. Freestanding: no libc, no floating point, no 64-bit division, no unaligned access.
 *
 * Output table format (lut3d.h): 729 x {Y, Cb, Cr}, 6 bit each, index (iy*9 + icb)*9 + icr = the 2187 bytes a .GX3
 * file holds after its 16-byte header. Feed it to lut3d_pack() exactly like a table read from a .GX3 file.
 *
 * Memory: everything lives in the caller's work buffer (CUBE_WORK_SIZE is enough for every N from 2 to 65);
 * stack use ~320 bytes in cube_convert (clang -fstack-usage: 240 + 44 + 28), 80 bytes + the firmware's ~2.5 KiB
 * inside cube_scan.
 * Context: a task that may use the file system (NOVA's own task). Not reentrant (uses p_fopen's single stream).
 */
#ifndef CUBE_H
#define CUBE_H
#include "plat.h"

#define CUBE_TABLE_BYTES 2187u
#define CUBE_WORK_SIZE   0xD200u                /* 53.7 KB: need = 3036 + 12*N*N bytes (N = 65 -> 53736)      */
#define CUBE_WORK_NEED(n) (3036u + 12u * (u32)(n) * (u32)(n))
#define CUBE_NAME_LEN    13                     /* "NAME.EXT" + NUL (8.3 names: see fs-directory.md §3)         */
#define CUBE_DIR         "a:\\LUTS\\"
#define CUBE_PATH_LEN    32                     /* CUBE_DIR + "FOLDER01\\" + "NAME.CUB" + NUL = 30             */
#define CUBE_VLOG_LIFT   2

enum {                                          /* cube_convert / cube_scan return codes (0 = ok)              */
    CUBE_OK = 0,
    CUBE_E_OPEN  = -1,                          /* p_fopen failed                                              */
    CUBE_E_READ  = -2,                          /* p_fread error                                               */
    CUBE_E_NOSIZE = -3,                         /* data before / without LUT_3D_SIZE                           */
    CUBE_E_SIZE  = -4,                          /* LUT_3D_SIZE outside 2..65                                   */
    CUBE_E_1D    = -5,                          /* LUT_1D_SIZE present (1D / shaper LUTs not supported)        */
    CUBE_E_COUNT = -6,                          /* number of data lines != N^3                                 */
    CUBE_E_WORK  = -7,                          /* work buffer too small for this N                            */
    CUBE_E_DOMAIN = -8,                         /* DOMAIN_MAX <= DOMAIN_MIN, or more than 256 apart             */
    CUBE_E_ABORT = -10,                         /* cube_poll asked to stop: try again later                    */
    CUBE_E_FS    = -9                           /* cube_scan: volume not available / firmware error            */
};

/* Convert the .cube file at `path` (e.g. "a:\\LUTS\\PORTRA4.CUB") into `table` (CUBE_TABLE_BYTES).
 * clip = 0: cube2gx3.py default (out-of-gamut nodes get the LUT's delta), clip = 1: cube2gx3.py --clip.
 * clip | CUBE_VLOG_LIFT: the table is for NOVA's V-Log base (the V-Log record without its 12.5 % black lift): each node is
 * lifted first (Y' = 32 + 0.875 Y, chroma x 0.875, 8-bit units) and the cube sampled there, so T(node) = cube(lift(node)).
 * title: optional (may be 0), receives the TITLE "..." text, NUL-terminated, at most 31 chars.
 * work: 4-byte aligned, work_len >= CUBE_WORK_NEED(N) (CUBE_WORK_SIZE always suffices).
 * Returns CUBE_OK or a CUBE_E_* code; `table` is only valid on CUBE_OK. */
int cube_convert(const char *path, u8 *table, int clip, void *work, u32 work_len, char *title);

/* The same in steps, for the open menu: cube_begin (CUBE_OK or an error), then cube_step until it stops returning CUBE_MORE.
 * A step runs for about `ms` milliseconds (0 = to the end) and leaves no file open. path, table, work and title must stay
 * in place until the last step. */
#define CUBE_MORE 1
typedef struct { int n, dmin[3], dmax[3]; u32 den[3]; } cube_geo;   /* LUT_3D_SIZE; domain, Q16; 255*(dmax-dmin) in Q16 */
typedef struct { const char *path; u8 *table, *work; char *title; u32 work_len, pos, count, total, plane_vals; int clip, fsz, open, ll, ri, gi, bi, started; cube_geo g; } cube_job;
int cube_begin(cube_job *j, const char *path, u8 *table, int clip, void *work, u32 work_len, char *title);
int cube_step(cube_job *j, u32 ms);

/* Asked between two reads of cube_convert (0 = never): non-zero stops the conversion with CUBE_E_ABORT. */
extern int (*cube_poll)(void);

/* One file (or folder) of a:\LUTS. Names are 8.3: the firmware API does not list longer ones. Hidden entries are skipped
 * (macOS writes "._NAME.CUB" companions). key: a hash of the size and of the time of the last change. */
typedef struct { char stem[9]; u8 dir, ext, st; u32 key; } cube_ent;   /* ext: bit i = letter i of "CUB" is lower case; dir, st: the caller's */
/* List the .CUB files (dirs = 0) or the folders (dirs = 1) of a:\LUTS or of its folder `sub` (0 = LUTS itself), in
 * directory order, into out[max]. Uses `work` (4-byte aligned, 0x80 bytes per entry) only if the callback form of the
 * firmware's search gives nothing. Returns the number of entries or CUBE_E_FS. */
int cube_scan(const char *sub, int dirs, cube_ent *out, int max, void *work, u32 work_len);

/* dst (>= CUBE_PATH_LEN bytes) = full path of the file e in the folder `sub` (0 = LUTS itself). */
void cube_ent_path(char *dst, const char *sub, const cube_ent *e);

/* Single-pass root directory scan returning bitmasks (bit i = 1..16 for LUTii.GX3, 1..12 for LOOKii.GXL).
 * Returns 0 on success (at least one root entry seen), <0 on fallback (caller probes all slots). */
int cube_root_masks(u32 *gx3_mask, u32 *gxl_mask);

#endif
