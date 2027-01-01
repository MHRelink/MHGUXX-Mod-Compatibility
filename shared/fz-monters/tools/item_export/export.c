/* Read the four named resources via the launcher's DAT provider. This is an
 * external native mod for the 32-bit v2 API. Only use with extract.toml.
 * No process injection, binary patching, login, or game startup is needed. */
#include <windows.h>

typedef int (__cdecl *Stage)(void *);
typedef struct {
    int (__cdecl *create)(const void *, void **);
    Stage prepare, attach, ready, stop, drain;
    void (__cdecl *release)(void *);
} Mod;
typedef struct {
    void *ctx, *reserved[4];
    int (__cdecl *publish)(void *, const char *, unsigned, const void *);
} Host;
typedef struct { void *ctx; int (__cdecl *launch)(void *, void *); } Launch;
_Static_assert(sizeof(void *) == 4, "the launcher requires an x86 DLL");

#define STAGE_DIR "item-export.part"
#define EXPORT_DIR "item-export"
#define RESOURCE(file) {"dat\\" file, STAGE_DIR "\\" file}
static const struct {const char *input, *output;} files[] = {
    RESOURCE("mhfdat.bin"), RESOURCE("mhfpac.bin"),
    RESOURCE("mhfemd.bin"), RESOURCE("mhfsdt.bin")
};
enum { Required = 2, Count = sizeof(files)/sizeof(files[0]) };
static int token;

static int save(int i) {
    static unsigned char buf[65536];
    const DWORD share = FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE;
    HANDLE src = CreateFileA(files[i].input, GENERIC_READ, share, NULL, OPEN_EXISTING,
                             FILE_ATTRIBUTE_NORMAL, NULL);
    if (src == INVALID_HANDLE_VALUE) {
        DWORD code = GetLastError();
        if (i >= Required && (code == ERROR_FILE_NOT_FOUND || code == ERROR_PATH_NOT_FOUND)) return 0;
        return 10 + i;
    }
    HANDLE dst = CreateFileA(files[i].output, GENERIC_WRITE, 0, NULL, CREATE_NEW,
                             FILE_ATTRIBUTE_NORMAL, NULL);
    if (dst == INVALID_HANDLE_VALUE) {
        CloseHandle(src);
        return 20 + i;
    }
    DWORD total = 0, n, written;
    int error = 0;
    for (;;) {
        if (!ReadFile(src, buf, sizeof buf, &n, NULL)) {error = 30 + i; break;}
        if (n == 0) break;
        if (!WriteFile(dst, buf, n, &written, NULL) || n != written) {error = 40 + i; break;}
        total += n;
    }
    if (!error && (total < 16 || !FlushFileBuffers(dst))) error = 50 + i;
    if (!CloseHandle(dst) && !error) error = 60 + i;
    CloseHandle(src);
    return error;
}

static int __cdecl run(void *ctx, void *args) {
    (void)ctx; (void)args;
    /* Staging and final directory share a volume. Never replace an existing
       export, including when another copy finishes during this invocation. */
    if (GetFileAttributesA(EXPORT_DIR) != INVALID_FILE_ATTRIBUTES) return 71;
    if (!CreateDirectoryA(STAGE_DIR, NULL)) return 72;
    int error = 0;
    for (int i = 0; i < Count && !error; ++i) error = save(i);
    /* Status 6 completes the launch request without starting the game. */
    if (!error && MoveFileA(STAGE_DIR, EXPORT_DIR)) return 6;
    for (int i = 0; i < Count; ++i) DeleteFileA(files[i].output);
    RemoveDirectoryA(STAGE_DIR);
    return error ? error : 73;
}

static int __cdecl create(const void *host, void **out) {
    if (!host || !out) return 1;
    *out = (void *)host;
    return 0;
}
static int __cdecl prepare(void *ctx) {
    static const Launch launch = { &token, run };
    static const char service[] = "mhf.launch.v1";
    const Host *host = (const Host *)ctx;
    return host->publish(host->ctx, service, sizeof service - 1, &launch);
}
static void __cdecl release(void *ctx) {(void)ctx;}
static const Mod api = {create,prepare,NULL,NULL,NULL,NULL,release};
const Mod *__cdecl mhf_mod_query_v2(void) {return &api;}
