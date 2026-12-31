/* Worldgroup 3.x NT compatibility wrappers for MajorBBS 6.2 / WG2 DOS games. */
#include "gcomm.h"
#include "majorbbs.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Btrieve -> DFA wrappers for DOS modules compiled without LAYER.H */
DFAFILE *opnbtv(char *fn, int sz) { return dfaOpen(fn, sz, NULL); }
/* Open a mirrored Btrieve database through the NT DFA layer. */
DFAFILE *omdbtv(char *fn, int sz, int mode) { (void)mode; return dfaOpen(fn, sz, NULL); }
/* Select the DFA block for subsequent Btrieve operations. */
void setbtv(DFAFILE *fp) { dfaSetBlk(fp); }
/* Restore the previously selected DFA block. */
void rstbtv(void) { dfaRstBlk(); }
/* Return the absolute position of the currently selected record. */
long absbtv(void) { return dfaAbs(); }
/* Try to fetch the record at an absolute position using the given key. */
int aabbtv(void *buf, long pos, int key) { return dfaAcqAbs(buf, pos, key); }
/* Update the current DFA record from the supplied buffer. */
void updbtv(void *buf) { dfaUpdate(buf); }
/* Insert a new fixed-length record through DFA. */
void insbtv(void *buf) { dfaInsert(buf); }
/* Delete the current record through DFA. */
void delbtv(void) { dfaDelete(); }
/* Close the DFA block that backs an open Btrieve file. */
void clsbtv(DFAFILE *fp) { dfaClose(fp); }
/* Position the DFA cursor equal to the key without copying a record. */
int qeqbtv(void *key, int knum) { return dfaQueryEQ(key, knum); }
/* Move to the next indexed record without copying it. */
int qnxbtv(void) { return dfaQueryNX(); }
/* Move to the previous indexed record without copying it. */
int qprbtv(void) { return dfaQueryPR(); }
/* Position the DFA cursor at the low end of the index without copying a record. */
int qlobtv(int knum) { return dfaQueryLO(knum); }
/* Position the DFA cursor at the high end of the index without copying a record. */
int qhibtv(int knum) { return dfaQueryHI(knum); }
/* Read the current record into the supplied buffer using the given key. */
void gcrbtv(void *buf, int knum) { dfaAbsRec(buf, knum); }
/* Try to fetch an exact key match into the caller's buffer. */
int acqbtv(void *buf, void *key, int knum) { return dfaAcqEQ(buf, key, knum); }
/* Read the record equal to the key into the caller's buffer. */
void geqbtv(void *buf, void *key, int knum) { dfaGetEQ(buf, key, knum); }
/* Read the next indexed record into the caller's buffer. */
void gnxbtv(void *buf) { dfaGetNX(buf); }
/* Read the previous indexed record into the caller's buffer. */
void gprbtv(void *buf) { dfaGetPR(buf); }
/* Read the record at the low end of the index into the caller's buffer. */
void globtv(void *buf, int knum) { dfaGetLO(buf, knum); }
/* Read the record at the high end of the index into the caller's buffer. */
void ghibtv(void *buf, int knum) { dfaGetHI(buf, knum); }
/* Read the record at or above the key into the caller's buffer. */
void ggebtv(void *buf, void *key, int knum) { dfaGetGE(buf, key, knum); }
/* Read the record above the key into the caller's buffer. */
void ggtbtv(void *buf, void *key, int knum) { dfaGetGT(buf, key, knum); }
/* Read the record at or below the key into the caller's buffer. */
void glebtv(void *buf, void *key, int knum) { dfaGetLE(buf, key, knum); }
/* Read the record below the key into the caller's buffer. */
void gltbtv(void *buf, void *key, int knum) { dfaGetLT(buf, key, knum); }
/* Position the DFA cursor at or above the key without copying a record. */
int qgebtv(void *key, int knum) { return dfaQueryGE(key, knum); }
/* Position the DFA cursor above the key without copying a record. */
int qgtbtv(void *key, int knum) { return dfaQueryGT(key, knum); }
/* Position the DFA cursor at or below the key without copying a record. */
int qlebtv(void *key, int knum) { return dfaQueryLE(key, knum); }
/* Position the DFA cursor below the key without copying a record. */
int qltbtv(void *key, int knum) { return dfaQueryLT(key, knum); }
/* Try to read the next indexed record for callers using the anxbv entry point. */
int anxbv(void *buf) { return dfaAcqNX(buf); }
/* Try to read the next indexed record for callers using the anxb entry point. */
int anxb(void *buf) { return dfaAcqNX(buf); }
/* Try to read the next indexed record through DFA. */
int anxbtv(void *buf) { return dfaAcqNX(buf); }
/* Try to read the previous indexed record through DFA. */
int aprbtv(void *buf) { return dfaAcqPR(buf); }
/* Try to read the record at the low end of the index through DFA. */
int alobtv(void *buf, int knum) { return dfaAcqLO(buf, knum); }
/* Try to read the record at the high end of the index through DFA. */
int ahibtv(void *buf, int knum) { return dfaAcqHI(buf, knum); }
/* Try to read the record at or above the key through DFA. */
int agebtv(void *buf, void *key, int knum) { return dfaAcqGE(buf, key, knum); }
/* Try to read the record above the key through DFA. */
int agtbtv(void *buf, void *key, int knum) { return dfaAcqGT(buf, key, knum); }
/* Try to read the record at or below the key through DFA. */
int alebtv(void *buf, void *key, int knum) { return dfaAcqLE(buf, key, knum); }
/* Try to read the record below the key through DFA. */
int altbtv(void *buf, void *key, int knum) { return dfaAcqLT(buf, key, knum); }
/* Update the current record with a variable-length buffer. */
void upvbtv(void *buf, int len) { dfaUpdateV(buf, len); }
/* Insert a variable-length record from the supplied buffer. */
void invbtv(void *buf, int len) { dfaInsertV(buf, len); }
/* Fetch the record at an absolute position through DFA. */
void gabbtv(void *buf, long pos, int key) { dfaGetAbs(buf, pos, key); }
/* Read the first physical record in the data file. */
int slobtv(void *buf) { return dfaStepLO(buf); }
/* Read the last physical record in the data file. */
int shibtv(void *buf) { return dfaStepHI(buf); }
/* Read the next physical record in the data file. */
int snxbtv(void *buf) { return dfaStepNX(buf); }
/* Read the previous physical record in the data file. */
int sprbtv(void *buf) { return dfaStepPR(buf); }
/* Insert a record for callers using the DOS direct-write entry point. */
void dinsbtv(void *buf) { dfaInsert(buf); }
/* Update a record for callers using the DOS direct-write entry point. */
void dupdbtv(void *buf) { dfaUpdate(buf); }
/* Delete a record for callers using the DOS direct-write entry point. */
void ddelbtv(void) { dfaDelete(); }

/* 18.2 Hz real-time interrupt handler compatibility for WG3 NT (uses 1-sec rtkick) */
static void (*_nt_rti_cb)(void) = NULL; /* DOS callback dispatched by the NT timer. */
/* Call the DOS timer callback and schedule the next NT timer tick. */
static void _nt_rti_thunk(void) {
    if (_nt_rti_cb) _nt_rti_cb();
    rtkick(1, _nt_rti_thunk);
}
/* Install the DOS timer callback and start the NT one-second timer. */
void rtihdlr(void (*rouptr)(void)) {
    _nt_rti_cb = rouptr;
    if (rouptr) rtkick(1, _nt_rti_thunk);
}

#ifdef __cplusplus
}
#endif
