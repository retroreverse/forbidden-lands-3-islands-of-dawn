/* Worldgroup 3.x NT compatibility wrappers for The Islands of Dawn (CPTDAWN.DLL). */
#include "gcomm.h"
#include "majorbbs.h"
#include "dawn.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Compile-time verification of packed on-disk Btrieve player record size (0x268 = 616 bytes). */
typedef char check_advent_size[sizeof(struct advent) == 616 ? 1 : -1];

static char btv_scratch[4096];

/* Open a Btrieve database through the Worldgroup 3.x NT DFA layer. */
DFAFILE *opnbtv(char *fn, int sz) {
    return dfaOpen(fn, (USHORT)sz, NULL);
}

/* Select the active DFA file handle for subsequent Btrieve calls. */
void setbtv(DFAFILE *fp) {
    dfaSetBlk(fp);
}

/* Restore the previously active DFA file handle. */
void rstbtv(void) {
    dfaRstBlk();
}

/* Insert a new fixed-length record into the active DFA file. */
void insbtv(void *buf) {
    dfaInsert(buf);
}

/* Update the current record in the active DFA file. */
void updbtv(void *buf) {
    dfaUpdate(buf);
}

/* Delete the current record from the active DFA file. */
void delbtv(void) {
    dfaDelete();
}

/* Close a DFA file handle (NULL-safe). */
void clsbtv(DFAFILE *fp) {
    if (fp != NULL) {
        dfaClose(fp);
    }
}

/* Low-level key-only query matching DOS qrybtv(key, knum, op). */
int qrybtv(void *key, int knum, int op) {
    return dfaQuery(key, (SHORT)knum, (USHORT)op);
}

/* Low-level get matching DOS getbtv(buf, key, knum, op) with NULL-safe buffer. */
void getbtv(void *buf, void *key, int knum, int op) {
    dfaGetLock(buf != NULL ? buf : (void *)btv_scratch, key, (SHORT)knum, (USHORT)op, 0);
}

/* Low-level acquire matching DOS obtbtv(buf, key, knum, op) with NULL-safe buffer. */
int obtbtv(void *buf, void *key, int knum, int op) {
    return dfaAcqLock(buf != NULL ? buf : (void *)btv_scratch, key, (SHORT)knum, (USHORT)op, 0);
}

/* Return the absolute position of the currently selected record. */
long absbtv(void) {
    return dfaAbs();
}

/* Fetch the record at an absolute position through DFA (NULL-safe buffer). */
void gabbtv(void *buf, long pos, int key) {
    dfaGetAbs(buf != NULL ? buf : (void *)btv_scratch, pos, (SHORT)key);
}

#ifdef __cplusplus
}
#endif
