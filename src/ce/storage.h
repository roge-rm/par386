#ifndef CE_STORAGE_H
#define CE_STORAGE_H

int storage_init(void);
void storage_close(void);

#define dmDBNameLength 32
#define dmModeReadOnly 0
#define dmModeReadWrite 1
#define dmHdrAttrBackup 8
#define noPreferenceFound (-1)

typedef struct CeDatabase *DmOpenRef;
typedef struct CeFile *LocalID;
typedef struct CeRecord {
	UInt32 offset, size, type;
	UInt16 id, locks;
	void *bytes;
	HANDLE file;
} *MemHandle;
typedef int DmSearchStateType;

#define MemPtrNew(n) HeapAlloc(GetProcessHeap(), 0, (n))
#define MemPtrFree(p) HeapFree(GetProcessHeap(), 0, (p))
#define MemHandleSize(h) ((h)->size)
void *MemHandleLock(MemHandle h);
void MemHandleUnlock(MemHandle h);
MemHandle DmGetResource(UInt32 type, UInt16 id);
/* The last unlock releases the resource data. */
#define DmReleaseResource(h) ((void)0)

int DmGetNextDatabaseByTypeCreator(int first, int *index, UInt32 type, UInt32 creator,
                                   int latest, UInt16 *card, LocalID *id);
LocalID DmFindDatabase(int card, const char *name);
int ce_info(LocalID id, char *name, UInt16 *attr);
#define DmDatabaseInfo(c,i,n,a,b,d,e,f,g,j,k,l,m) ce_info(i,n,a)
#define DmSetDatabaseInfo(c,i,n,a,b,d,e,f,g,j,k,l,m) ((void)0)
int DmCreateDatabase(int card, const char *name, UInt32 creator, UInt32 type, int res);
void DmDeleteDatabase(int card, LocalID id);
DmOpenRef DmOpenDatabase(int card, LocalID id, int mode);
void DmCloseDatabase(DmOpenRef db);
UInt16 DmNumRecords(DmOpenRef db);
MemHandle DmQueryRecord(DmOpenRef db, UInt16 n);
MemHandle DmNewRecord(DmOpenRef db, UInt16 *at, UInt32 len);
int DmRemoveRecord(DmOpenRef db, int n);
int DmWrite(void *dest, UInt32 offset, const void *src, UInt32 len);
#define DmResizeRecord(db,n,len) DmNewRecord(db,NULL,len)
#define DmGetRecord(db,n) DmQueryRecord(db,n)
#define DmReleaseRecord(db,n,dirty) ((void)0)

Int16 PrefGetAppPreferences(UInt32 creator, UInt16 id, void *data, UInt16 *size, int backup);
void PrefSetAppPreferences(UInt32 creator, UInt16 id, Int16 version, const void *data, UInt16 size, int backup);

#endif
