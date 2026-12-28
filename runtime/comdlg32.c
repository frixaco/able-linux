/* comdlg32: file open/save and color/font choosers. The runtime has no widget toolkit of its own,
 * so each dialog runs a desktop chooser (zenity, kdialog or the desktop portal) and reads the answer
 * from its standard output. When no chooser is installed the dialog reports cancel
 * (FALSE with CommDlgExtendedError 0), which is what a user who dismisses it would see. */
#include "aw.h"
#include "k32.h"
#include <errno.h>
#include <fcntl.h>
#include <strings.h>
#include <sys/wait.h>
#include <unistd.h>

#define ERR_INVALID_PARAMETER 87
#define OFN_OVERWRITEPROMPT 0x00000002u
#define CC_RGBINIT 0x00000001u
#define FNERR_BUFFERTOOSMALL 0x00003003u

/* OPENFILENAME, x64: 152 bytes; A and W share the layout with char or WCHAR strings */
typedef struct {
    DWORD lStructSize;
    void *hwndOwner, *hInstance;
    const void *lpstrFilter;
    void *lpstrCustomFilter;
    DWORD nMaxCustFilter, nFilterIndex;
    void *lpstrFile;
    DWORD nMaxFile;
    void *lpstrFileTitle;
    DWORD nMaxFileTitle;
    const void *lpstrInitialDir, *lpstrTitle;
    DWORD Flags;
    WORD nFileOffset, nFileExtension;
    const void *lpstrDefExt;
    LPARAM lCustData;
    void *lpfnHook;
    const void *lpTemplateName;
    void *pvReserved;
    DWORD dwReserved, FlagsEx;
} OPENFILENAME_L;

/* CHOOSECOLOR, x64 */
typedef struct {
    DWORD lStructSize;
    void *hwndOwner, *hInstance;
    DWORD rgbResult;
    DWORD *lpCustColors;
    DWORD Flags;
    LPARAM lCustData;
    void *lpfnHook;
    const void *lpTemplateName;
} CHOOSECOLOR_L;

/* LOGFONT, x64 */
typedef struct {
    LONG lfHeight, lfWidth, lfEscapement, lfOrientation, lfWeight;
    BYTE lfItalic, lfUnderline, lfStrikeOut, lfCharSet, lfOutPrecision, lfClipPrecision, lfQuality, lfPitchAndFamily;
    char lfFaceName[32];
} LOGFONT_L;

/* LOGFONTW: the same numbers, a UTF-16 face name */
typedef struct {
    LONG lfHeight, lfWidth, lfEscapement, lfOrientation, lfWeight;
    BYTE lfItalic, lfUnderline, lfStrikeOut, lfCharSet, lfOutPrecision, lfClipPrecision, lfQuality, lfPitchAndFamily;
    WCHAR lfFaceName[32];
} LOGFONTW_L;

/* CHOOSEFONT, x64 */
typedef struct {
    DWORD lStructSize;
    void *hwndOwner, *hDC;
    LOGFONT_L *lpLogFont;
    INT iPointSize;
    DWORD Flags;
    DWORD rgbColors;
    LPARAM lCustData;
    void *lpfnHook;
    const void *lpTemplateName;
    void *hInstance;
    char *lpszStyle;
    WORD nFontType;
    INT nSizeMin, nSizeMax;
} CHOOSEFONT_L;

static DWORD cderr; /* CommDlgExtendedError */

API(comdlg32, DWORD, CommDlgExtendedError, (void)) { return cderr; }

/* ---- the chooser program ----------------------------------------------------------- */
/* Runs argv with stdout captured. Returns 0 when it exited 0, 1 when it exited otherwise
 * (cancel), -1 when the program could not be started. */
static int run_capture(char *const argv[], char *out, size_t cap)
{
    out[0] = 0;
    int ep[2], op[2];
    if (pipe2(ep, O_CLOEXEC) != 0)
        return -1;
    if (pipe2(op, O_CLOEXEC) != 0) {
        close(ep[0]);
        close(ep[1]);
        return -1;
    }
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) {
        close(ep[0]);
        close(ep[1]);
        close(op[0]);
        close(op[1]);
        return -1;
    }
    if (pid == 0) {
        close(ep[0]);
        close(op[0]);
        dup2(op[1], 1); /* dup2 clears close-on-exec on the new descriptor */
        execvp(argv[0], argv);
        int e = errno;
        (void)!write(ep[1], &e, sizeof e);
        _exit(127);
    }
    close(ep[1]);
    close(op[1]);
    int err = 0;
    ssize_t r;
    do
        r = read(ep[0], &err, sizeof err);
    while (r < 0 && errno == EINTR);
    close(ep[0]);
    size_t len = 0;
    if (r == (ssize_t)sizeof err) {
        close(op[0]);
        waitpid(pid, NULL, 0);
        return -1;
    }
    for (;;) {
        if (len + 1 >= cap)
            break;
        ssize_t k = read(op[0], out + len, cap - 1 - len);
        if (k < 0 && errno == EINTR)
            continue;
        if (k <= 0)
            break;
        len += (size_t)k;
    }
    out[len] = 0;
    close(op[0]);
    int st = 0;
    while (waitpid(pid, &st, 0) < 0)
        if (errno != EINTR)
            return 1;
    return len + 1 < cap && WIFEXITED(st) && WEXITSTATUS(st) == 0 ? 0 : 1;
}

/* Runs the first chooser installed; returns the run_capture result of that chooser */
static int run_chooser(char **zenity_argv, char **kdialog_argv, char *out, size_t cap, int *used_kde)
{
    int r = run_capture(zenity_argv, out, cap);
    *used_kde = 0;
    if (r == -1 && kdialog_argv) {
        *used_kde = 1;
        r = run_capture(kdialog_argv, out, cap);
    }
    return r;
}

static void strip_eol(char *s)
{
    size_t n = strlen(s);
    while (n && (s[n - 1] == '\n' || s[n - 1] == '\r'))
        s[--n] = 0;
}

/* ---- file dialogs ------------------------------------------------------------------- */
/* Filters are name/pattern pairs in UTF-8, with a NULL name ending the list */
typedef struct {
    char **items; /* name, pattern, name, pattern, ..., NULL */
    int count;    /* pairs */
} filters_t;

static void filters_free(filters_t *f)
{
    for (int i = 0; i < f->count * 2; i++)
        free(f->items[i]);
    free(f->items);
}

/* ANSI or wide double-NUL list: strings until an empty one */
static void filters_parse(filters_t *f, const void *list, int wide)
{
    f->items = calloc(2 * 64 + 1, sizeof *f->items);
    f->count = 0;
    if (!list)
        return;
    int n = 0;
    if (wide) {
        const WCHAR *w = list;
        while (*w && n < 128) {
            f->items[n++] = aw_w2u(w, -1);
            w += aw_wcslen(w) + 1;
        }
    } else {
        const char *c = list;
        while (*c && n < 128) {
            f->items[n++] = strdup(c);
            c += strlen(c) + 1;
        }
    }
    f->count = n / 2;
}

enum file_mode { OPEN_FILE, SAVE_FILE, PICK_FOLDER };

/* Optional desktop fallback when neither chooser command is installed. GTK runs in an
 * isolated child, never in the ELF. Pass all application data as argv, not as source. */
static const char portal_chooser[] =
    "import os, sys\n"
    "os.environ['GTK_USE_PORTAL']='1'\n"
    "try:\n"
    " import gi\n"
    " gi.require_version('Gtk','3.0')\n"
    " from gi.repository import Gtk\n"
    "except (ImportError, ValueError): sys.exit(1)\n"
    "action, title, initial = sys.argv[1:4]\n"
    "d = Gtk.FileChooserNative.new(title, None, getattr(Gtk.FileChooserAction,action), None, None)\n"
    "if initial:\n"
    " folder, name = os.path.split(initial)\n"
    " if folder: d.set_current_folder(folder)\n"
    " if action=='SAVE': d.set_current_name(name)\n"
    " elif name: d.set_filename(initial)\n"
    "d.set_do_overwrite_confirmation(True)\n"
    "for label, patterns in zip(sys.argv[4::2],sys.argv[5::2]):\n"
    " f = Gtk.FileFilter()\n"
    " f.set_name(label)\n"
    " for p in patterns.split(): f.add_pattern('*' if p=='*.*' else p)\n"
    " d.add_filter(f)\n"
    "if d.run()!=Gtk.ResponseType.ACCEPT or not d.get_filename(): sys.exit(1)\n"
    "print(d.get_filename())\n";

/* Runs the file chooser. On success *result is a malloc'd Windows path. Returns 1 or 0. */
static int file_dialog(enum file_mode mode, int overwrite, const char *title, const char *dir_win, const char *file_win,
                       filters_t *f, DWORD index, char **result)
{
    int save = mode == SAVE_FILE, folder = mode == PICK_FOLDER;
    char initial[4096] = "";
    char *file = aw_unix_path(file_win), *dir = aw_unix_path(dir_win);
    if (dir && *dir && (!file || *file != '/'))
        snprintf(initial, sizeof initial, "%s/%s", dir, file ? file : "");
    else if (file)
        snprintf(initial, sizeof initial, "%s", file);
    free(file);
    free(dir);
    /* the selected filter is offered first */
    int sel = index >= 1 && index <= (DWORD)f->count ? (int)index - 1 : 0;
    char *filt[32][2];
    int nf = 0;
    if (!folder && f->count) {
        filt[nf][0] = f->items[sel * 2];
        filt[nf][1] = f->items[sel * 2 + 1];
        nf++;
        for (int i = 0; i < f->count && nf < 32; i++)
            if (i != sel) {
                filt[nf][0] = f->items[i * 2];
                filt[nf][1] = f->items[i * 2 + 1];
                nf++;
            }
    }
    for (int i = 0; i < nf; i++) /* both choosers separate patterns with spaces, Win32 with ';' */
        for (char *p = filt[i][1]; *p; p++)
            if (*p == ';')
                *p = ' ';
    char *z[96], *k[16];
    char bufs[40][512];
    int zi = 0, ki = 0, bi = 0;
    z[zi++] = "zenity";
    z[zi++] = "--file-selection";
    z[zi++] = "--title";
    char *caption = (char *)(title && *title ? title : save ? "Save As" : "Open");
    z[zi++] = caption;
    if (folder)
        z[zi++] = "--directory";
    if (save)
        z[zi++] = "--save";
    if (save && overwrite)
        z[zi++] = "--confirm-overwrite";
    if (initial[0]) {
        snprintf(bufs[bi], sizeof bufs[bi], "--filename=%s", initial);
        z[zi++] = bufs[bi++];
    }
    for (int i = 0; i < nf; i++) {
        snprintf(bufs[bi], sizeof bufs[bi], "--file-filter=%s | %s", filt[i][0], filt[i][1]);
        z[zi++] = bufs[bi++];
    }
    z[zi] = NULL;
    /* kdialog takes a start folder and a filter line of "patterns|name" */
    k[ki++] = "kdialog";
    k[ki++] = folder ? "--getexistingdirectory" : save ? "--getsavefilename" : "--getopenfilename";
    k[ki++] = initial[0] ? initial : (char *)".";
    if (nf) {
        snprintf(bufs[bi], sizeof bufs[bi], "%s|%s", filt[0][1], filt[0][0]);
        k[ki++] = bufs[bi++];
    }
    k[ki] = NULL;
    char out[8192];
    int used_kde = 0;
    int r = run_chooser(z, k, out, sizeof out, &used_kde);
    if (r == -1 && getenv("DBUS_SESSION_BUS_ADDRESS")) {
        char *args[8 + 2 * 32] = {"python3", "-I", "-c", (char *)portal_chooser,
                                 folder ? "SELECT_FOLDER" : save ? "SAVE" : "OPEN", caption, initial};
        for (int i = 0; i < nf; i++) {
            args[7 + 2 * i] = filt[i][0];
            args[8 + 2 * i] = filt[i][1];
        }
        r = run_capture(args, out, sizeof out);
    }
    strip_eol(out);
    /* aw_win_path adds a drive prefix. Never truncate a selected save path. */
    if (r != 0 || !out[0] || strlen(out) > 4093) {
        cderr = 0;
        return 0;
    }
    *result = aw_win_path(out);
    if (!*result) {
        cderr = ERR_INVALID_PARAMETER;
        return 0;
    }
    return 1;
}

/* writes a Windows path into the caller's buffer (wide or ANSI) and fills the offsets */
static int store_file(OPENFILENAME_L *o, int wide, const char *win)
{
    DWORD cap = o->nMaxFile;
    size_t n = strlen(win);
    if (wide) {
        WCHAR *w = aw_u2w(win, -1);
        size_t wl = aw_wcslen(w);
        if (wl + 1 > cap) {
            free(w);
            cderr = FNERR_BUFFERTOOSMALL;
            return 0;
        }
        memcpy(o->lpstrFile, w, (wl + 1) * sizeof(WCHAR));
        free(w);
    } else {
        if (n + 1 > cap) {
            cderr = FNERR_BUFFERTOOSMALL;
            return 0;
        }
        memcpy(o->lpstrFile, win, n + 1);
    }
    const char *base = strrchr(win, '\\');
    const char *slash = strrchr(win, '/');
    if (!base || (slash && slash > base))
        base = slash;
    base = base ? base + 1 : win;
    o->nFileOffset = (WORD)(base - win);
    const char *dot = strrchr(base, '.');
    o->nFileExtension = (WORD)(dot ? (dot + 1) - win : 0);
    return 1;
}

static int common_file(OPENFILENAME_L *o, int wide, int save)
{
    if (!o) {
        cderr = ERR_INVALID_PARAMETER;
        return 0;
    }
    cderr = 0;
    char *title = NULL, *dir = NULL, *file = NULL;
    if (o->lpstrTitle)
        title = wide ? aw_w2u(o->lpstrTitle, -1) : strdup(o->lpstrTitle);
    if (o->lpstrInitialDir)
        dir = wide ? aw_w2u(o->lpstrInitialDir, -1) : strdup(o->lpstrInitialDir);
    if (o->lpstrFile && o->nMaxFile) {
        file = wide ? aw_w2u(o->lpstrFile, -1) : strdup(o->lpstrFile);
    }
    filters_t f;
    filters_parse(&f, o->lpstrFilter, wide);
    char *result = NULL;
    int ok = file_dialog(save ? SAVE_FILE : OPEN_FILE, (o->Flags & OFN_OVERWRITEPROMPT) != 0,
                         title, dir, file, &f, o->nFilterIndex, &result);
    if (ok && result) {
        ok = store_file(o, wide, result);
    }
    free(result);
    filters_free(&f);
    free(title);
    free(dir);
    free(file);
    return ok;
}

API(comdlg32, BOOL, GetOpenFileNameA, (OPENFILENAME_L * o)) { return common_file(o, 0, 0); }
API(comdlg32, BOOL, GetOpenFileNameW, (OPENFILENAME_L * o)) { return common_file(o, 1, 0); }
API(comdlg32, BOOL, GetSaveFileNameA, (OPENFILENAME_L * o)) { return common_file(o, 0, 1); }
API(comdlg32, BOOL, GetSaveFileNameW, (OPENFILENAME_L * o)) { return common_file(o, 1, 1); }

/* ---- Common Item Dialog: a single filesystem file or folder -------------------------- */
#define E_NOTIMPL ((HRESULT)0x80004001u)
#define E_NOINTERFACE ((HRESULT)0x80004002u)
#define E_POINTER ((HRESULT)0x80004003u)
#define E_FAIL ((HRESULT)0x80004005u)
#define E_OUTOFMEMORY ((HRESULT)0x8007000eu)
#define E_INVALIDARG ((HRESULT)0x80070057u)
#define FOS_PICKFOLDERS 0x20
#define SIGDN_FILESYSPATH 0x80058000u

typedef struct { DWORD a; WORD b, c; BYTE d[8]; } GUID;
static const GUID CLSID_FileOpenDialog = {0xdc1c5a9c, 0xe88a, 0x4dde, {0xa5,0xa1,0x60,0xf8,0x2a,0x20,0xae,0xf7}};
static const GUID CLSID_FileSaveDialog = {0xc0b4e2f3, 0xba21, 0x4773, {0x8d,0xba,0x33,0x5e,0xc9,0x46,0xeb,0x8b}};
static const GUID IID_IUnknown = {0, 0, 0, {0xc0,0,0,0,0,0,0,0x46}};
static const GUID IID_IShellItem = {0x43826d1e, 0xe718, 0x42ee, {0xbc,0x55,0xa1,0xe2,0x61,0xc3,0x7b,0xfe}};
static const GUID IID_IModalWindow = {0xb4db1657, 0x70d7, 0x485e, {0x8e,0x3e,0x6f,0xcb,0x5a,0x5c,0x18,0x02}};
static const GUID IID_IFileDialog = {0x42f85136, 0xdb7e, 0x439c, {0x85,0xf1,0xe4,0x07,0x5d,0x13,0x5f,0xc8}};
static const GUID IID_IFileOpenDialog = {0xd57c7288, 0xd4ad, 0x4768, {0xbe,0x02,0x9d,0x96,0x95,0x32,0xd9,0x60}};
static const GUID IID_IFileSaveDialog = {0x84bccd23, 0x5fde, 0x4cdb, {0xae,0xa4,0xaf,0x64,0xb8,0x3d,0x78,0xab}};

/* Unsupported vtable slots still have to pop the right number of arguments on i386. */
static HRESULT WINAPI ni0(void *t) { return E_NOTIMPL; }
static HRESULT WINAPI ni1(void *t, ULONG_PTR a) { return E_NOTIMPL; }
static HRESULT WINAPI ni2(void *t, ULONG_PTR a, ULONG_PTR b) { return E_NOTIMPL; }
static HRESULT WINAPI ni3(void *t, ULONG_PTR a, ULONG_PTR b, ULONG_PTR c) { return E_NOTIMPL; }
static HRESULT WINAPI ni4(void *t, ULONG_PTR a, ULONG_PTR b, ULONG_PTR c, ULONG_PTR d) { return E_NOTIMPL; }

typedef struct {
    const void *const *vt;
    LONG refs;
    char path[];
} shell_item;

static ULONG WINAPI item_addref(shell_item *s) { return __atomic_add_fetch(&s->refs, 1, __ATOMIC_RELAXED); }
static ULONG WINAPI item_release(shell_item *s)
{
    ULONG n = __atomic_sub_fetch(&s->refs, 1, __ATOMIC_ACQ_REL);
    if (!n)
        free(s);
    return n;
}

static HRESULT WINAPI item_query(shell_item *s, const GUID *iid, void **out)
{
    if (!out || !iid)
        return E_POINTER;
    *out = NULL;
    if (memcmp(iid, &IID_IShellItem, 16) && memcmp(iid, &IID_IUnknown, 16))
        return E_NOINTERFACE;
    item_addref(s);
    *out = s;
    return 0;
}

static HRESULT WINAPI item_name(shell_item *s, DWORD format, WCHAR **out)
{
    if (!out)
        return E_POINTER;
    *out = NULL;
    const char *name = s->path;
    if (!format || format == 0x80018001u || format == 0x80080001u) {
        const char *p = strrchr(name, '\\');
        if (p && p[1])
            name = p + 1;
    } else if (format != SIGDN_FILESYSPATH && format != 0x80028000u)
        return E_NOTIMPL;
    *out = aw_u2w(name, -1); /* CoTaskMemFree */
    return 0;
}

static const void *const item_vt[] = {item_query, item_addref, item_release, ni4, ni1, item_name, ni2, ni3};

static HRESULT make_item(const char *path, const GUID *iid, void **out)
{
    if (!out)
        return E_POINTER;
    *out = NULL;
    if (!path)
        return E_FAIL;
    shell_item *s = malloc(sizeof *s + strlen(path) + 1);
    if (!s)
        return E_OUTOFMEMORY;
    s->vt = item_vt;
    s->refs = 1;
    strcpy(s->path, path);
    HRESULT hr = item_query(s, iid, out);
    item_release(s);
    return hr;
}

API(shell32, HRESULT, SHCreateItemFromParsingName, (const WCHAR *name, void *ctx, const GUID *iid, void **out))
{
    if (!out)
        return E_POINTER;
    *out = NULL;
    if (!name || !*name)
        return E_INVALIDARG;
    char *path = aw_unix_pathW(name);
    char *full = path ? realpath(path, NULL) : NULL;
    free(path);
    if (!full)
        return (HRESULT)0x80070002u; /* ERROR_FILE_NOT_FOUND */
    char *win = aw_win_path(full);
    free(full);
    HRESULT hr = make_item(win, iid, out);
    free(win);
    return hr;
}

typedef struct {
    const void *const *vt;
    LONG refs;
    BOOL save;
    DWORD options, index;
    filters_t filters;
    char *title, *folder, *name, *ext, *result;
} file_dlg;

static ULONG WINAPI fd_addref(file_dlg *d) { return __atomic_add_fetch(&d->refs, 1, __ATOMIC_RELAXED); }
static ULONG WINAPI fd_release(file_dlg *d)
{
    ULONG n = __atomic_sub_fetch(&d->refs, 1, __ATOMIC_ACQ_REL);
    if (!n) {
        filters_free(&d->filters);
        free(d->title);
        free(d->folder);
        free(d->name);
        free(d->ext);
        free(d->result);
        free(d);
    }
    return n;
}

static HRESULT WINAPI fd_query(file_dlg *d, const GUID *iid, void **out)
{
    if (!out || !iid)
        return E_POINTER;
    *out = NULL;
    if (memcmp(iid, &IID_IUnknown, 16) && memcmp(iid, &IID_IModalWindow, 16) &&
        memcmp(iid, &IID_IFileDialog, 16) && memcmp(iid, d->save ? &IID_IFileSaveDialog : &IID_IFileOpenDialog, 16))
        return E_NOINTERFACE;
    fd_addref(d);
    *out = d;
    return 0;
}

static HRESULT WINAPI fd_show(file_dlg *d, HWND owner)
{
    free(d->result);
    d->result = NULL;
    enum file_mode mode = d->save ? SAVE_FILE : d->options & FOS_PICKFOLDERS ? PICK_FOLDER : OPEN_FILE;
    int overwrite = d->options & OFN_OVERWRITEPROMPT;
    if (!file_dialog(mode, overwrite, d->title, d->folder, d->name, &d->filters, d->index, &d->result))
        return (HRESULT)0x800704c7u; /* HRESULT_FROM_WIN32(ERROR_CANCELLED) */
    const char *leaf = strrchr(d->result, '\\');
    if (d->save && d->ext && *d->ext && !strchr(leaf ? leaf + 1 : d->result, '.')) {
        /* A selected file type with one literal suffix updates the default.
         * Keep SetDefaultExtension for wildcards and ambiguous pattern lists. */
        const char *ext = d->ext;
        if (d->index && d->index <= d->filters.count) {
            const char *pattern = d->filters.items[2 * d->index - 1];
            if (!strncmp(pattern, "*.", 2) && pattern[2] && !strpbrk(pattern + 2, "*?; /\\"))
                ext = pattern + 2;
        }
        char *full = NULL;
        int len = asprintf(&full, "%s.%s", d->result, ext);
        free(d->result);
        d->result = NULL;
        if (len < 0)
            return E_OUTOFMEMORY;
        /* The chooser only confirmed the typed name, not the extended one. */
        char *path = aw_unix_path(full);
        int exists = path && access(path, F_OK) == 0;
        free(path);
        if (overwrite && exists) {
            free(full);
            return (HRESULT)0x80070050u; /* ERROR_FILE_EXISTS */
        }
        d->result = full;
    }
    return 0;
}

typedef struct { const WCHAR *name, *spec; } filter_spec;
static HRESULT WINAPI fd_types(file_dlg *d, UINT n, const filter_spec *specs)
{
    if (!specs || !n || n > 64)
        return E_INVALIDARG;
    if (d->filters.items)
        return (HRESULT)0x8000ffffu; /* SetFileTypes can only be called once */
    for (UINT i = 0; i < n; i++)
        if (!specs[i].name || !specs[i].spec)
            return E_INVALIDARG;
    d->filters.items = calloc(2 * n + 1, sizeof(char *));
    if (!d->filters.items)
        return E_OUTOFMEMORY;
    d->filters.count = n;
    for (UINT i = 0; i < n; i++) {
        d->filters.items[2 * i] = aw_w2u(specs[i].name, -1);
        d->filters.items[2 * i + 1] = aw_w2u(specs[i].spec, -1);
    }
    return 0;
}

static HRESULT WINAPI fd_set_index(file_dlg *d, UINT index)
{
    if (!index || index > (UINT)d->filters.count)
        return E_INVALIDARG;
    d->index = index;
    return 0;
}
static HRESULT WINAPI fd_get_index(file_dlg *d, UINT *index)
{
    if (!index)
        return E_POINTER;
    *index = d->index;
    return 0;
}
static HRESULT WINAPI fd_set_options(file_dlg *d, DWORD opts) { d->options = opts; return 0; }
static HRESULT WINAPI fd_get_options(file_dlg *d, DWORD *opts)
{
    if (!opts)
        return E_POINTER;
    *opts = d->options;
    return 0;
}
static HRESULT WINAPI fd_set_folder(file_dlg *d, shell_item *s)
{
    if (!s)
        return E_INVALIDARG;
    /* The incoming IShellItem can belong to another implementation. */
    HRESULT (WINAPI *get_name)(shell_item *, DWORD, WCHAR **) = s->vt[5];
    WCHAR *w = NULL;
    HRESULT hr = get_name(s, SIGDN_FILESYSPATH, &w);
    if (hr < 0)
        return hr;
    free(d->folder);
    d->folder = aw_w2u(w, -1);
    free(w);
    return 0;
}
static HRESULT WINAPI fd_folder(file_dlg *d, void **out) { return make_item(d->folder, &IID_IShellItem, out); }
static HRESULT WINAPI fd_result(file_dlg *d, void **out) { return make_item(d->result, &IID_IShellItem, out); }
static HRESULT WINAPI fd_set_name(file_dlg *d, const WCHAR *name)
{
    free(d->name);
    d->name = aw_w2u(name, -1);
    return 0;
}
static HRESULT WINAPI fd_ext(file_dlg *d, const WCHAR *ext)
{
    free(d->ext);
    d->ext = aw_w2u(ext, -1);
    return 0;
}
static HRESULT WINAPI fd_title(file_dlg *d, const WCHAR *title)
{
    free(d->title);
    d->title = aw_w2u(title, -1);
    return 0;
}

static const void *const fd_vt[] = {
    fd_query, fd_addref, fd_release, fd_show,
    fd_types, fd_set_index, fd_get_index, ni2, ni1, /* Advise, Unadvise */
    fd_set_options, fd_get_options, fd_set_folder, fd_set_folder, fd_folder, fd_result,
    fd_set_name, ni1, fd_title, ni1, ni1, fd_result,
    ni2, fd_ext, ni1, ni1, ni0, ni1, /* AddPlace through SetFilter */
    ni1, ni1, /* GetResults, GetSelectedItems or SetSaveAsItem, SetProperties */
    ni2, ni1, ni4 /* SetCollectedProperties, GetProperties, ApplyProperties */
};

HRESULT aw_file_dialog_create(const void *clsid, void *outer, DWORD ctx, const void *iid, void **out)
{
    BOOL save = clsid && !memcmp(clsid, &CLSID_FileSaveDialog, 16);
    if (!clsid || (!save && memcmp(clsid, &CLSID_FileOpenDialog, 16)) || !(ctx & 1))
        return (HRESULT)0x80040154u; /* REGDB_E_CLASSNOTREG */
    if (!out || !iid)
        return E_POINTER;
    *out = NULL;
    if (outer)
        return (HRESULT)0x80040110u; /* CLASS_E_NOAGGREGATION */
    file_dlg *d = calloc(1, sizeof *d);
    if (!d)
        return E_OUTOFMEMORY;
    d->vt = fd_vt;
    d->refs = 1;
    d->index = 1;
    d->save = save;
    /* PATHMUSTEXIST and either OVERWRITEPROMPT | NOREADONLYRETURN or FILEMUSTEXIST. */
    d->options = 0x800 | (save ? 0x8002 : 0x1000);
    HRESULT hr = fd_query(d, iid, out);
    fd_release(d);
    return hr;
}

/* ---- color chooser -------------------------------------------------------------------- */
API(comdlg32, BOOL, ChooseColorA, (CHOOSECOLOR_L * cc))
{
    if (!cc) {
        cderr = ERR_INVALID_PARAMETER;
        return FALSE;
    }
    cderr = 0;
    char start[32];
    DWORD c = cc->rgbResult;
    snprintf(start, sizeof start, "#%02x%02x%02x", c & 0xff, (c >> 8) & 0xff, (c >> 16) & 0xff);
    char a1[] = "zenity", a2[] = "--color-selection", a3[64];
    snprintf(a3, sizeof a3, "--color=%s", (cc->Flags & CC_RGBINIT) ? start : "#ffffff");
    char *z[] = {a1, a2, a3, NULL};
    char *k[] = {"kdialog", "--getcolor", NULL};
    char out[128];
    int used_kde = 0;
    int r = run_chooser(z, k, out, sizeof out, &used_kde);
    strip_eol(out);
    unsigned rr = 0, gg = 0, bb = 0;
    int parsed = 0;
    if (r == 0 && out[0] == '#')
        parsed = sscanf(out, "#%2x%2x%2x", &rr, &gg, &bb) == 3;
    else if (r == 0)
        parsed = sscanf(out, "rgb(%u,%u,%u)", &rr, &gg, &bb) == 3;
    if (!parsed)
        return FALSE;
    cc->rgbResult = rr | (gg << 8) | (bb << 16);
    return TRUE;
}

/* ---- font chooser ---------------------------------------------------------------------- */
/* Runs the chooser with `face` preselected and reads "Family [Style words] Size" as it prints it; the
 * size is the last word. Returns 0 when cancelled or when no chooser is installed. */
typedef struct {
    char face[128];
    int size, bold, italic;
} font_choice;

static int font_dialog(const char *face, int pt, font_choice *c)
{
    char a3[160];
    snprintf(a3, sizeof a3, "--font=%s %d", *face ? face : "Sans", pt);
    char *z[] = {"zenity", "--font-selection", a3, NULL};
    char out[256];
    int used_kde = 0;
    int r = run_chooser(z, NULL, out, sizeof out, &used_kde);
    strip_eol(out);
    if (r != 0 || !out[0])
        return 0;
    char *last = strrchr(out, ' ');
    if (!last)
        return 0;
    int size = atoi(last + 1);
    *last = 0;
    c->size = size > 0 ? size : pt;
    c->bold = c->italic = 0;
    size_t fl = 0;
    for (char *tok = strtok(out, " "); tok; tok = strtok(NULL, " ")) {
        if (!strcasecmp(tok, "Bold")) {
            c->bold = 1;
            continue;
        }
        if (!strcasecmp(tok, "Italic")) {
            c->italic = 1;
            continue;
        }
        size_t tl = strlen(tok);
        if (fl + tl + 2 > sizeof c->face)
            break;
        if (fl)
            c->face[fl++] = ' ';
        memcpy(c->face + fl, tok, tl);
        fl += tl;
    }
    c->face[fl] = 0;
    return 1;
}

/* A and W: the CHOOSEFONT layout is the same, only the LOGFONT face name differs */
static BOOL choose_font(CHOOSEFONT_L *cf, int wide)
{
    if (!cf || !cf->lpLogFont) {
        cderr = ERR_INVALID_PARAMETER;
        return FALSE;
    }
    cderr = 0;
    LOGFONT_L *a = cf->lpLogFont;
    LOGFONTW_L *w = (LOGFONTW_L *)cf->lpLogFont;
    char face[128];
    if (wide) {
        int n = 0;
        while (n < 31 && w->lfFaceName[n])
            n++;
        aw_w2u_term(w->lfFaceName, n, face, sizeof face);
    } else {
        snprintf(face, sizeof face, "%.31s", a->lfFaceName);
    }
    font_choice c;
    if (!font_dialog(face, cf->iPointSize > 0 ? cf->iPointSize / 10 : 10, &c))
        return FALSE;
    /* the numeric members are at the same offsets in both structures */
    a->lfWeight = c.bold ? 700 : 400;
    a->lfItalic = (BYTE)c.italic;
    a->lfHeight = -(LONG)(c.size * 96 / 72);
    if (wide) {
        memset(w->lfFaceName, 0, sizeof w->lfFaceName);
        WCHAR *name = aw_u2w(c.face, -1);
        for (int i = 0; name && i < 31 && name[i]; i++)
            w->lfFaceName[i] = name[i];
        free(name);
    } else {
        snprintf(a->lfFaceName, sizeof a->lfFaceName, "%.31s", c.face);
    }
    cf->iPointSize = (INT)(c.size * 10);
    return TRUE;
}

API(comdlg32, BOOL, ChooseFontA, (CHOOSEFONT_L * cf)) { return choose_font(cf, 0); }
API(comdlg32, BOOL, ChooseFontW, (CHOOSEFONT_L * cf)) { return choose_font(cf, 1); }
