/* doctor: --fix toolchain (the pinned release tools and the compilers, downloaded and checked against their pins) and
 * --fix orig (the game files checked against orig/INVENTORY.md, the gate target derived from the Final ELF). New in
 * the C doctor (DEVIATIONS.md D-doctor-8, D-doctor-9). */
#include "doctor.h"
#include "download_tool.h"
#include "dt_http.h"
#include "shsm_cli.h"

#include <stdlib.h>
#include <string.h>

#define A avp_arena()
#define FMT(...) ((char *)avp_pyfmt(A, __VA_ARGS__).p)
#define STEP(f, ...) doctor_fix_step((f), (const char *const[]){__VA_ARGS__}, sizeof((const char *const[]){__VA_ARGS__}) / sizeof(char *))

static void say(DoctorFixer *f, const char *msg) { doctor_say(f->out, msg); }

static const DoctorPin *fpin(const DoctorFixer *f, const char *key) {
    const DoctorPin *pins = f->pins ? f->pins : doctor_pins;
    size_t n = f->pins ? f->npins : doctor_npins;
    for (size_t i = 0; i < n; i++)
        if (strcmp(pins[i].key, key) == 0) return &pins[i];
    return NULL;
}

static char *root_path(const DoctorFixer *f, const char *rel) { return avp_path_join(A, f->d->root, rel); }

static char *sha256_file(const char *path) {
    char *h = avp_file_digest_hex(A, AVP_HASH_SHA256, path);
    if (!h) shsm_raise_io();
    return h;
}

static void ensure_parent(const char *path) {
    char *dir = avp_cz(A, avp_path_dirname(path));
    if (dir[0] && !avp_isdir(dir) && !avp_makedirs(dir, true)) shsm_raise_io();
}

/* ---- download ---------------------------------------------------------------------------------------------------- */
static bool collect(void *ctx, const void *p, size_t n) {
    AvpBytes *b = ctx;
    avp_vec_reserve(b, b->n + n);
    memcpy(b->v + b->n, p, n);
    b->n += n;
    return true;
}

/* GET url into *out (a heap vector), through download_tool's dt_get and its mirror seam. */
static bool fetch(DoctorFixer *f, const char *name, const char *url, AvpBytes *out) {
    const char *mirror = avp_getenv(A, DT_MIRROR_ENV);
    say(f, FMT("%s: downloading %s%s", name, url,
               mirror && *mirror ? FMT(" (from the mirror %s)", mirror) : ""));
    memset(out, 0, sizeof *out);
    DtSink sink = {NULL, collect, out};
    DtHttpResult r;
    if (dt_get(A, url, &sink, &r)) return true;
    if (r.status) say(f, FMT("%s: download failed: HTTP Error %d: %s", name, (i64)r.status, r.reason));
    else say(f, FMT("%s: download failed: %s", name, r.error[0] ? r.error : "aborted"));
    avp_vec_free(out);
    return false;
}

/* fetch, then the body's sha256 against want: nothing is written on a mismatch. */
static bool fetch_pinned(DoctorFixer *f, const char *name, const char *url, const char *want, AvpBytes *out) {
    if (!fetch(f, name, url, out)) return false;
    char *got = avp_sha256_hex(A, out->v, out->n);
    if (strcmp(got, want) == 0) return true;
    say(f, FMT("%s: the download's sha256 %s is not the pin %s; nothing installed", name, got, want));
    avp_vec_free(out);
    return false;
}

/* An empty staging folder build/tmp/doctor_fix/<name> holding the unpacked zip. */
static char *unpack(DoctorFixer *f, const char *name, const AvpBytes *zip) {
    char *stage = root_path(f, avp_sprintf(A, "%s/%s", DOCTOR_FIX_STAGE, name));
    if (avp_lexists(stage) && !avp_rmtree(stage, AVP_RMTREE_CLEAR_READONLY)) shsm_raise_io();
    if (!avp_makedirs(stage, true)) shsm_raise_io();
    DtErr err;
    if (!dt_zip_extract_all(A, zip->v, zip->n, stage, &err)) {
        say(f, FMT("%s: cannot unpack the download: %s: %s", name, err.cls, err.text));
        avp_rmtree(stage, AVP_RMTREE_CLEAR_READONLY | AVP_RMTREE_IGNORE_ERRORS);
        return NULL;
    }
    return stage;
}

static void drop_stage(const char *stage) {
    if (stage && avp_lexists(stage)) avp_rmtree(stage, AVP_RMTREE_CLEAR_READONLY | AVP_RMTREE_IGNORE_ERRORS);
}

/* ---- the tools --------------------------------------------------------------------------------------------------- */
/* An executable pinned by its own sha256 (dtk, objdiff-cli, sjiswrap). */
static bool install_exe(DoctorFixer *f, const DoctorPin *pin) {
    char *dst = root_path(f, pin->path);
    if (avp_isfile(dst)) {
        if (strcmp(sha256_file(dst), pin->sha256) == 0) {
            say(f, FMT("%s: ok (%s %s, sha256 matches the pin)", pin->key, pin->path, pin->version));
            return true;
        }
        say(f, FMT("%s: %s is there with another sha256 than the %s pin; move it away first", pin->key, pin->path,
                   pin->version));
        return false;
    }
    AvpBytes b;
    if (!fetch_pinned(f, pin->key, pin->url, pin->sha256, &b)) return false;
    ensure_parent(dst);
    char *tmp = avp_sprintf(A, "%s.download", dst);
    bool ok = avp_write_file(tmp, b.v, b.n) && avp_replace(tmp, dst);
    avp_vec_free(&b);
    if (!ok) shsm_raise_io();
    say(f, FMT("%s: installed %s %s (sha256 matches the pin)", pin->key, pin->path, pin->version));
    return true;
}

/* ninja: one executable from a zip pinned by the zip's sha256; an installed copy is judged by `--version`. */
static bool install_ninja(DoctorFixer *f, const DoctorPin *pin) {
    char *dst = root_path(f, pin->path);
    if (avp_isfile(dst)) {
        DoctorRunResult r = f->d->runner(f->d->runner_ctx, (const char *const[]){dst, "--version"}, 2, NULL);
        if (r.rc == 0 && strcmp(FMT("v%s", r.out), pin->version) == 0) {
            say(f, FMT("ninja: ok (%s --version %s)", pin->path, r.out));
            return true;
        }
        say(f, FMT("ninja: %s is there and is not ninja %s; move it away first", pin->path, pin->version));
        return false;
    }
    AvpBytes zip;
    if (!fetch_pinned(f, "ninja", pin->url, pin->zip_sha256, &zip)) return false;
    char *stage = unpack(f, "ninja", &zip);
    avp_vec_free(&zip);
    if (!stage) return false;
    const char *name = avp_cz(A, avp_path_basename(pin->path));
    char *exe = avp_path_join(A, stage, name);
    if (!avp_isfile(exe)) {
        say(f, FMT("ninja: the archive holds no %s", name));
        drop_stage(stage);
        return false;
    }
    ensure_parent(dst);
    if (!avp_move(exe, dst)) shsm_raise_io();
    drop_stage(stage);
    say(f, FMT("ninja: installed %s %s (zip sha256 matches the pin)", pin->path, pin->version));
    return true;
}

/* gc-wii-binutils into DOCTOR_TOOLCHAIN_BINUTILS: a zip pinned by its sha256, unpacked whole. */
static bool install_binutils(DoctorFixer *f, const DoctorPin *pin) {
    static const char probe[] = "powerpc-eabi-as.exe";
    char *dst = root_path(f, DOCTOR_TOOLCHAIN_BINUTILS);
    if (avp_isdir(dst)) {
        if (avp_isfile(avp_path_join(A, dst, probe))) {
            say(f, "binutils: ok (" DOCTOR_TOOLCHAIN_BINUTILS " has powerpc-eabi-as.exe)");
            return true;
        }
        say(f, "binutils: " DOCTOR_TOOLCHAIN_BINUTILS " is there without powerpc-eabi-as.exe; move it away first");
        return false;
    }
    if (avp_lexists(dst)) {
        say(f, "binutils: " DOCTOR_TOOLCHAIN_BINUTILS " is there and is not a folder; move it away first");
        return false;
    }
    AvpBytes zip;
    if (!fetch_pinned(f, "binutils", pin->url, pin->zip_sha256, &zip)) return false;
    char *stage = unpack(f, "binutils", &zip);
    avp_vec_free(&zip);
    if (!stage) return false;
    if (!avp_isfile(avp_path_join(A, stage, probe))) {
        say(f, "binutils: the archive holds no powerpc-eabi-as.exe");
        drop_stage(stage);
        return false;
    }
    ensure_parent(dst);
    if (!avp_move(stage, dst)) shsm_raise_io();
    say(f, FMT("binutils: installed " DOCTOR_TOOLCHAIN_BINUTILS " %s (zip sha256 matches the pin)", pin->version));
    return true;
}

/* The compilers zip: every file pinned with .from = "compilers" is checked in the unpacked copy before anything is
 * put in place; then the files tools/compilers lacks are moved in (an existing file is never replaced). */
static bool install_compilers(DoctorFixer *f, const DoctorPin *pin) {
    const DoctorPin *pins = f->pins ? f->pins : doctor_pins;
    size_t npins = f->pins ? f->npins : doctor_npins;
    char *dst = root_path(f, pin->path);
    size_t prefix = strlen(pin->path) + 1; /* "tools/compilers/" */
    size_t pinned = 0, present = 0;
    for (size_t i = 0; i < npins; i++) {
        const DoctorPin *fp = &pins[i];
        if (!fp->from || strcmp(fp->from, pin->key) != 0) continue;
        pinned++;
        char *p = root_path(f, fp->path);
        if (!avp_isfile(p)) continue;
        if (strcmp(sha256_file(p), fp->sha256) != 0) {
            say(f, FMT("compilers: %s is there with another sha256 than its pin; move it away first", fp->path));
            return false;
        }
        present++;
    }
    if (pinned && present == pinned) {
        say(f, FMT("compilers: ok (%d pinned files in %s, sha256 match)", (i64)pinned, pin->path));
        return true;
    }
    AvpBytes zip;
    if (!fetch(f, "compilers", pin->url, &zip)) return false;
    say(f, FMT("compilers: the zip's sha256 is %s (not pinned: its %d pinned files are checked)",
               avp_sha256_hex(A, zip.v, zip.n), (i64)pinned));
    char *stage = unpack(f, "compilers", &zip);
    avp_vec_free(&zip);
    if (!stage) return false;
    for (size_t i = 0; i < npins; i++) {
        const DoctorPin *fp = &pins[i];
        if (!fp->from || strcmp(fp->from, pin->key) != 0) continue;
        const char *rel = fp->path + prefix;
        char *p = avp_path_join(A, stage, rel);
        const char *why = !avp_isfile(p) ? "is not in the archive" : strcmp(sha256_file(p), fp->sha256) != 0
                                                                          ? "differs from its pin (another zip revision?)"
                                                                          : NULL;
        if (why) {
            say(f, FMT("compilers: %s %s; nothing installed", rel, why));
            drop_stage(stage);
            return false;
        }
    }
    if (!avp_lexists(dst)) {
        ensure_parent(dst);
        if (!avp_move(stage, dst)) shsm_raise_io();
        say(f, FMT("compilers: installed %s from compilers_%s.zip (%d pinned files, sha256 match)", pin->path,
                   pin->version, (i64)pinned));
        return true;
    }
    /* tools/compilers exists (some versions copied by hand): add what it lacks */
    i64 added = 0;
    AvpWalk *w = avp_walk_open(stage, true);
    AvpWalkItem it = {0};
    while (avp_walk_next(w, &it)) {
        const char *dir = avp_cz(A, it.dirpath);
        for (size_t i = 0; i < it.files.n; i++) {
            char *src = avp_path_join(A, dir, avp_cz(A, it.files.v[i]));
            char *rel;
            if (!avp_path_relpath(A, src, stage, &rel)) shsm_raise_io();
            char *to = avp_path_join(A, dst, rel);
            if (avp_lexists(to)) continue;
            ensure_parent(to);
            if (!avp_move(src, to)) shsm_raise_io();
            added++;
        }
    }
    avp_walk_close(w);
    drop_stage(stage);
    say(f, FMT("compilers: added %d files from compilers_%s.zip to %s (existing files kept; %d pinned files, sha256 "
               "match)",
               added, pin->version, pin->path, (i64)pinned));
    return true;
}

bool doctor_fix_toolchain(DoctorFixer *f) {
    bool ok = true;
    static const char *const exes[] = {"dtk", "objdiff-cli"};
    for (size_t i = 0; i < 2; i++) ok = install_exe(f, fpin(f, exes[i])) && ok;
    ok = install_ninja(f, fpin(f, "ninja")) && ok;
    ok = install_exe(f, fpin(f, "sjiswrap")) && ok;
    ok = install_binutils(f, fpin(f, "binutils")) && ok;
    ok = install_compilers(f, fpin(f, "compilers")) && ok;
    return ok;
}

/* ---- the game files ---------------------------------------------------------------------------------------------- */
static AvpStr unquote(AvpStr s) {
    s = avp_str_strip(s);
    if (s.n >= 2 && s.p[0] == '`' && s.p[s.n - 1] == '`') s = avp_strn(s.p + 1, s.n - 2);
    return s;
}

static bool hex40(AvpStr s) {
    if (s.n != 40) return false;
    for (size_t i = 0; i < s.n; i++) {
        char c = s.p[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    }
    return true;
}

DoctorInventory doctor_parse_inventory(AvpArena *a, AvpStr text) {
    DoctorInventory rows = {0};
    AvpStrVec lines = avp_str_splitlines(text, false);
    bool inside = false;
    for (size_t i = 0; i < lines.n; i++) {
        AvpStr ln = avp_str_strip(lines.v[i]);
        if (avp_str_startswith(ln, AVP_S("## "))) {
            inside = avp_str_eqz(ln, "## orig/" GAME_ID "/");
            continue;
        }
        if (!inside || !avp_str_startswith(ln, AVP_S("|"))) continue;
        AvpStrVec cells = avp_str_split(ln, AVP_S("|"), -1); /* "", file, size, sha1, "" */
        if (cells.n < 5) continue;
        AvpStr file = avp_str_strip(cells.v[1]), size = avp_str_strip(cells.v[2]), sha = unquote(cells.v[3]);
        if (!hex40(sha) || avp_str_contains(file, AVP_S("(derived)"))) continue;
        i64 n = 0;
        for (size_t k = 0; k < size.n; k++)
            if (size.p[k] >= '0' && size.p[k] <= '9') n = n * 10 + (size.p[k] - '0');
        DoctorInventoryRow r = {avp_cz(a, unquote(file)), n, avp_cz(a, sha)};
        avp_vec_push(&rows, r);
    }
    return rows;
}

/* config/<id>/build.sha1's hash (lower case), NULL when absent. */
static char *contract_sha1(const DoctorFixer *f) {
    AvpStr t;
    if (!avp_read_text(A, root_path(f, "config/" GAME_ID "/build.sha1"), AVP_TM_UTF8, &t)) return NULL;
    AvpStrVec w = avp_str_split(t, (AvpStr){0}, -1);
    return w.n ? avp_cz(A, avp_str_lower(A, w.v[0])) : NULL;
}

bool doctor_fix_orig(DoctorFixer *f) {
    AvpStr text;
    if (!avp_read_text(A, root_path(f, "orig/INVENTORY.md"), AVP_TM_UTF8, &text)) {
        say(f, "orig: orig/INVENTORY.md cannot be read; restore it from git");
        return false;
    }
    DoctorInventory inv = doctor_parse_inventory(A, text);
    if (!inv.n) {
        say(f, "orig: orig/INVENTORY.md has no sha1 table under \"## orig/" GAME_ID "/\"");
        return false;
    }
    const char *dir = "orig/" GAME_ID;
    AvpStrVec missing = {0};
    bool bad = false, have_final = false;
    for (size_t i = 0; i < inv.n; i++) {
        const DoctorInventoryRow *r = &inv.v[i];
        char *rel = avp_sprintf(A, "%s/%s", dir, r->rel);
        char *p = root_path(f, rel);
        if (!avp_isfile(p)) {
            avp_vec_push(&missing, avp_str(rel));
            continue;
        }
        char *got = avp_file_digest_hex(A, AVP_HASH_SHA1, p);
        if (!got) shsm_raise_io();
        if (strcmp(got, r->sha1) != 0) {
            say(f, FMT("orig: %s sha1 %s is not the inventory's %s", rel, got, r->sha1));
            bad = true;
            continue;
        }
        if (strcmp(r->rel, DOCTOR_FINAL_ELF) == 0) have_final = true;
        say(f, FMT("orig: %s sha1 ok", rel));
    }
    if (missing.n)
    {
        AvpStr list = avp_str_join(A, AVP_S(", "), missing.v, missing.n);
        say(f, avp_sprintf(A, "orig: missing %.*s: the game files are never downloaded; orig/INVENTORY.md says what "
                              "they are and where they come from",
                           AVP_SF(list)));
    }
    if (bad) return false;
    const char *final_rel = avp_sprintf(A, "%s/%s", dir, DOCTOR_FINAL_ELF);
    if (!have_final) {
        say(f, FMT("orig: %s is needed to derive sys/main.dol (the gate target)", final_rel));
        return false;
    }
    char *want = contract_sha1(f);
    if (!want) {
        say(f, "orig: config/" GAME_ID "/build.sha1 not found; restore it from git");
        return false;
    }
    const char *dol_rel = avp_sprintf(A, "%s/sys/main.dol", dir);
    char *dol = root_path(f, dol_rel);
    if (avp_isfile(dol)) {
        char *got = avp_file_digest_hex(A, AVP_HASH_SHA1, dol);
        if (!got) shsm_raise_io();
        if (strcmp(got, want) == 0) {
            say(f, FMT("orig: %s ok (sha1 matches config/" GAME_ID "/build.sha1)", dol_rel));
            return true;
        }
        /* removed first, so that a hard link shared with another checkout is not written through */
        say(f, FMT("orig: %s sha1 %s is not build.sha1's; deriving it again", dol_rel, got));
        if (!avp_remove(dol)) shsm_raise_io();
    }
    const char *dtk = root_path(f, doctor_pin("dtk")->path);
    if (!avp_isfile(dtk)) {
        say(f, "orig: tools/bin/dtk.exe is missing: run build/tools/doctor.exe --fix toolchain first");
        return false;
    }
    ensure_parent(dol);
    if (!STEP(f, dtk, "elf2dol", final_rel, dol_rel)) return false;
    if (!avp_isfile(dol)) {
        say(f, FMT("orig: dtk elf2dol wrote no %s", dol_rel));
        return false;
    }
    char *got = avp_file_digest_hex(A, AVP_HASH_SHA1, dol);
    if (!got) shsm_raise_io();
    if (strcmp(got, want) != 0) {
        say(f, FMT("orig: the derived %s has sha1 %s, not config/" GAME_ID "/build.sha1's %s", dol_rel, got, want));
        return false;
    }
    say(f, FMT("orig: derived %s (sha1 matches config/" GAME_ID "/build.sha1)", dol_rel));
    return true;
}
