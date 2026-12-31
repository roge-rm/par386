/* Portable installation. Keep the art and saves beside the EXE. */
#include "platform.h"
#include "front.h"
#include <string.h>

struct CeFile {
	char name[dmDBNameLength];
	WCHAR path[MAX_PATH];
	int present;
};

struct CeDatabase {
	HANDLE file;
	MemHandle records;
	UInt16 count;
	struct CeRecord single;  /* scratch grid or saved round */
};

static struct CeFile courses[FRONT_COURSES], scratch = {"Par386 Scratch"}, save = {"Par386 Save"};
static int courseCount;
static DmOpenRef art, writer;
static WCHAR folder[MAX_PATH];
static unsigned prefix;

static int path_for(WCHAR *path, const WCHAR *dir, const WCHAR *leaf)
{
	unsigned n = prefix;
	memcpy(path, folder, n * sizeof(WCHAR));
	while (*dir) {
		if (n >= MAX_PATH) return 0;
		path[n++] = *dir++;
	}
	do {
		if (n >= MAX_PATH) return 0;
		path[n++] = *leaf;
	} while (*leaf++);
	return 1;
}

static HANDLE open_read(const WCHAR *path)
{
	return CreateFile(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
}

static int read_at(HANDLE f, DWORD offset, void *data, DWORD length)
{
	DWORD got;
	return SetFilePointer(f, offset, NULL, FILE_BEGIN) == offset &&
	       ReadFile(f, data, length, &got, NULL) && got == length;
}

static UInt16 be16(const UInt8 *p)
{
	return (UInt16)((p[0] << 8) | p[1]);
}

static UInt32 be32(const UInt8 *p)
{
	return ((UInt32)be16(p) << 16) | be16(p + 2);
}

void DmCloseDatabase(DmOpenRef db)
{
	unsigned i;
	if (!db) return;
	if (writer == db) writer = NULL;
	if (db->file != INVALID_HANDLE_VALUE) CloseHandle(db->file);
	for (i = 0; i < db->count; i++)
		if (db->records[i].bytes) MemPtrFree(db->records[i].bytes);
	if (db->records && db->records != &db->single) MemPtrFree(db->records);
	MemPtrFree(db);
}

static DmOpenRef new_db(void)
{
	DmOpenRef db = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*db));
	if (db) db->file = INVALID_HANDLE_VALUE;
	return db;
}

/* Only directories stay resident. Read each record while its hole or
 * picture is in use. Palm offsets and resource codes are big endian. */
static DmOpenRef directory(const WCHAR *path, int resource, char *name)
{
	UInt8 header[78], *table = NULL, *p;
	unsigned step = resource ? 10 : 8, count, i;
	DWORD end;
	DmOpenRef db = new_db();
	if (!db) return NULL;
	db->file = open_read(path);
	if (db->file == INVALID_HANDLE_VALUE || !read_at(db->file, 0, header, sizeof(header))) goto fail;
	if (!resource) {
		if ((header[33] & 1) || memcmp(header + 60, "CrseP386", 8) ||
		    memcmp(header, "Par386 ", 7) || !header[7] || header[31]) goto fail;
		memcpy(name, header, dmDBNameLength);
	}
	count = be16(header + 76);
	end = GetFileSize(db->file, NULL);
	if (!count || count > 4096 || end > 0x7fffffffUL || end < 78 + count * step) goto fail;
	table = MemPtrNew(count * step);
	if (!table || !read_at(db->file, 78, table, count * step)) goto fail;
	db->records = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, count * sizeof(*db->records));
	if (!db->records) goto fail;
	db->count = (UInt16)count;
	for (i = count; i; i--) {
		MemHandle h = db->records + i - 1;
		p = table + step * (i - 1);
		if (resource) {
			h->type = be32(p);
			h->id = be16(p + 4);
			p += 6;
		}
		h->file = db->file;
		h->offset = be32(p);
		if (h->offset < 78 + count * step || h->offset >= end || end - h->offset > 65535) goto fail;
		h->size = end - h->offset;
		end = h->offset;
	}
	MemPtrFree(table);
	return db;
fail:
	if (table) MemPtrFree(table);
	DmCloseDatabase(db);
	return NULL;
}

/* The controller assumes a returned record can be locked. */
static MemHandle load_record(MemHandle h)
{
	if (!h->bytes) {
		void *data = MemPtrNew(h->size);
		if (!data) return NULL;
		if (!read_at(h->file, h->offset, data, h->size)) {
			MemPtrFree(data);
			return NULL;
		}
		h->bytes = data;
	}
	return h;
}

void *MemHandleLock(MemHandle h)
{
	h->locks++;
	return h->bytes;
}

void MemHandleUnlock(MemHandle h)
{
	if (h->locks && !--h->locks && h->file != INVALID_HANDLE_VALUE) {
		MemPtrFree(h->bytes);
		h->bytes = NULL;
	}
}

MemHandle DmGetResource(UInt32 type, UInt16 id)
{
	unsigned i;
	for (i = 0; i < art->count; i++) {
		MemHandle h = art->records + i;
		if (h->type == type && h->id == id) return load_record(h);
	}
	return NULL;
}

LocalID DmFindDatabase(int card, const char *name)
{
	int i;
	if (!strcmp(name, save.name)) return save.present ? &save : NULL;
	if (!strcmp(name, scratch.name)) return scratch.present ? &scratch : NULL;
	for (i = 0; i < courseCount; i++)
		if (!strcmp(courses[i].name, name)) return courses + i;
	return NULL;
}

static void scan_courses(const WCHAR *dir)
{
	WCHAR path[MAX_PATH];
	WIN32_FIND_DATA item;
	HANDLE search;
	if (courseCount >= FRONT_COURSES || !path_for(path, dir, L"*.pdb")) return;
	search = FindFirstFile(path, &item);
	if (search != INVALID_HANDLE_VALUE) {
		do {
			LocalID id = courses + courseCount;
			DmOpenRef db;
			if (!path_for(id->path, dir, item.cFileName)) continue;
			db = directory(id->path, 0, id->name);
			if (!db) continue;
			DmCloseDatabase(db);
			if (!DmFindDatabase(0, id->name) && strcmp(id->name, save.name) && strcmp(id->name, scratch.name))
				courseCount++;
		} while (courseCount < FRONT_COURSES && FindNextFile(search, &item));
		FindClose(search);
	}
}

int storage_init(void)
{
	WCHAR path[MAX_PATH];
	prefix = GetModuleFileName(NULL, folder, MAX_PATH);
	if (prefix >= MAX_PATH) return 0;
	while (prefix && folder[prefix - 1] != L'\\') prefix--;
	if (!prefix || prefix + 18 > MAX_PATH) return 0;
	path_for(save.path, L"", L"Par386.sav");
	save.present = GetFileAttributes(save.path) != (DWORD)-1;
	path_for(path, L"", L"Par386.dat");
	art = directory(path, 1, NULL);
	if (!art) return 0;
	courseCount = 0;
	scan_courses(L"maps\\");
	scan_courses(L"");
	return 1;
}

void storage_close(void)
{
	DmCloseDatabase(art);
	art = NULL;
}

int DmGetNextDatabaseByTypeCreator(int first, int *index, UInt32 type, UInt32 creator,
                                   int latest, UInt16 *card, LocalID *id)
{
	if (first) *index = 0;
	if (*index >= courseCount) return -1;
	*card = 0;
	*id = courses + (*index)++;
	return 0;
}

int ce_info(LocalID id, char *name, UInt16 *attr)
{
	if (name) memcpy(name, id->name, dmDBNameLength);
	if (attr) *attr = 0;
	return 0;
}

int DmCreateDatabase(int card, const char *name, UInt32 creator, UInt32 type, int res)
{
	if (!strcmp(name, save.name)) save.present = 1;
	else if (!strcmp(name, scratch.name)) scratch.present = 1;
	else return -1;
	return 0;
}

void DmDeleteDatabase(int card, LocalID id)
{
	if (id == &save) DeleteFile(save.path);
	id->present = 0;
}

DmOpenRef DmOpenDatabase(int card, LocalID id, int mode)
{
	DmOpenRef db;
	char name[dmDBNameLength];
	if (id != &scratch && id != &save) {
		db = directory(id->path, 0, name);
		if (db && strcmp(name, id->name)) {
			DmCloseDatabase(db);
			return NULL;
		}
		return db;
	}
	db = new_db();
	if (!db) return NULL;
	db->records = &db->single;
	db->single.file = INVALID_HANDLE_VALUE;
	if (id == &save) {
		if (mode == dmModeReadWrite) writer = db;
		else {
			db->file = open_read(save.path);
			if (db->file == INVALID_HANDLE_VALUE ||
			    !(db->single.size = GetFileSize(db->file, NULL)) || db->single.size > 65535 ||
			    !(db->single.bytes = MemPtrNew(db->single.size))) {
				DmCloseDatabase(db);
				return NULL;
			}
			db->count = 1;
			if (!read_at(db->file, 0, db->single.bytes, db->single.size)) {
				DmCloseDatabase(db);
				return NULL;
			}
		}
	}
	return db;
}

UInt16 DmNumRecords(DmOpenRef db)
{
	return db->count;
}

MemHandle DmQueryRecord(DmOpenRef db, UInt16 n)
{
	if (n >= db->count) return NULL;
	return load_record(db->records + n);
}

int DmRemoveRecord(DmOpenRef db, int n)
{
	if (db->single.bytes) MemPtrFree(db->single.bytes);
	db->single.bytes = NULL;
	db->count = 0;
	return 0;
}

MemHandle DmNewRecord(DmOpenRef db, UInt16 *at, UInt32 len)
{
	DmRemoveRecord(db, 0);
	db->single.bytes = MemPtrNew(len);
	if (!db->single.bytes) return NULL;
	db->single.size = len;
	db->count = 1;
	if (at) *at = 0;
	return &db->single;
}

static int store(const WCHAR *path, const void *head, DWORD header, const void *data, DWORD len)
{
	DWORD written;
	HANDLE f = CreateFile(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	int ok;
	if (f == INVALID_HANDLE_VALUE) return -1;
	ok = (!header || (WriteFile(f, head, header, &written, NULL) && written == header)) &&
	     WriteFile(f, data, len, &written, NULL) && written == len;
	if (!CloseHandle(f)) ok = 0;
	return ok ? 0 : -1;
}

int DmWrite(void *dest, UInt32 offset, const void *src, UInt32 len)
{
	/* The round is written in one call. The scratch grid is filled by row. */
	if (writer && writer->single.bytes == dest)
		return store(save.path, NULL, 0, src, len);
	memcpy((UInt8 *)dest + offset, src, len);
	return 0;
}

static void pref_path(WCHAR *path, UInt16 id)
{
	WCHAR leaf[] = L"Par386-0.cfg";
	leaf[7] += id;
	path_for(path, L"", leaf);
}

Int16 PrefGetAppPreferences(UInt32 creator, UInt16 id, void *data, UInt16 *size, int backup)
{
	WCHAR path[MAX_PATH];
	Int16 version;
	HANDLE f;
	DWORD len;
	pref_path(path, id);
	f = open_read(path);
	if (f == INVALID_HANDLE_VALUE) return noPreferenceFound;
	len = GetFileSize(f, NULL) - sizeof(version);
	if (len > *size || !read_at(f, 0, &version, sizeof(version)) || !read_at(f, sizeof(version), data, len))
		version = noPreferenceFound;
	else *size = (UInt16)len;
	CloseHandle(f);
	return version;
}

void PrefSetAppPreferences(UInt32 creator, UInt16 id, Int16 version, const void *data, UInt16 size, int backup)
{
	WCHAR path[MAX_PATH];
	pref_path(path, id);
	store(path, &version, sizeof(version), data, size);
}
