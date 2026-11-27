/* match: the pure pieces of the port against values tools/match.py gives (dependency files, compiler error lines,
 * function and summary lines, the folding of exact functions, changes, JSON equality). The tool as a whole is checked
 * by the differential harness (diff/cases.txt). */
#include "avp/test.h"
#include "match.h"

static AvpJson *rec(const char *name, const char *status, i64 rows, i64 targets, const double *pct, i64 size) {
    AvpArena *a = avp_arena();
    AvpJson *r = avp_json_obj(a);
    avp_json_set(a, r, AVP_S("name"), avp_json_strz(a, name));
    avp_json_set(a, r, AVP_S("status"), avp_json_strz(a, status));
    avp_json_set(a, r, AVP_S("rows"), avp_json_int(a, rows));
    avp_json_set(a, r, AVP_S("targets"), avp_json_int(a, targets));
    avp_json_set(a, r, AVP_S("unresolved"), avp_json_int(a, 0));
    avp_json_set(a, r, AVP_S("percent"), pct ? avp_json_float(a, *pct) : avp_json_null());
    avp_json_set(a, r, AVP_S("size"), avp_json_int(a, size));
    return r;
}

static AvpJson *strs(const char *const *v, size_t n) {
    AvpJson *arr = avp_json_arr(avp_arena());
    for (size_t i = 0; i < n; i++) avp_json_arr_push(avp_arena(), arr, avp_json_strz(avp_arena(), v[i]));
    return arr;
}

static AvpJson *sample_records(void) {
    AvpArena *a = avp_arena();
    double p100 = 100.0, p87 = 87.123456, p0 = 0.0;
    AvpJson *recs = avp_json_arr(a);
    AvpJson *e = rec("a", "EXACT", 0, 0, &p100, 0x40);
    static const char *const vr[] = {"x", "y"};
    avp_json_set(a, e, AVP_S("value_rows"), strs(vr, 2));
    avp_json_arr_push(a, recs, e);
    avp_json_arr_push(a, recs, rec("b", "DIFF", 3, 1, &p87, 0x100));
    avp_json_arr_push(a, recs, rec("c", "MISSING", 0, 0, &p0, 0));
    avp_json_arr_push(a, recs, rec("d", "EXTRA", 0, 0, NULL, 8));
    AvpJson *p = rec("e", "MATCH-PENDING", 0, 0, &p100, 12);
    static const char *const mr[] = {"R4", "R17", "R4"};
    avp_json_set(a, p, AVP_S("match_rules"), strs(mr, 3));
    avp_json_arr_push(a, recs, p);
    return recs;
}

AVP_TEST(parse_depfile) {
    AvpStrVec d = match_parse_depfile(avp_arena(), AVP_S("x.o: a.c \\\n  b\\ c.h  sub/d.h a.c C:\\abs\\e.h\n"), "X:\\r");
    REQUIRE(d.n == 4);
    CHECK_STR(d.v[0], "X:\\r\\a.c");
    CHECK_STR(d.v[1], "X:\\r\\b c.h");
    CHECK_STR(d.v[2], "X:\\r\\sub\\d.h");
    CHECK_STR(d.v[3], "C:\\abs\\e.h");
}

AVP_TEST(first_error_lines) {
    AvpStrVec v = match_first_error_lines(avp_arena(), AVP_S("### Usage Warning\n# a\n# b\nerr1  \n\n# c\nerr2\n"), 12);
    REQUIRE(v.n == 3);
    CHECK_STR(v.v[0], "err1");
    CHECK_STR(v.v[1], "# c");
    CHECK_STR(v.v[2], "err2");
    v = match_first_error_lines(avp_arena(), AVP_S("1\n2\n3\n4\n"), 3);
    REQUIRE(v.n == 4);
    CHECK_STR(v.v[3], "... 1 more lines, more compiler output");
}

AVP_TEST(function_lines) {
    AvpJson *recs = sample_records();
    static const char *const want[] = {
        "EXACT                  2 row(s) by value    0x40  a",
        "DIFF            87.12% 3 rows 1 tgt        0x100  b",
        "MISSING          0.00% not in the object     0x0  c",
        "EXTRA                  not in retail         0x8  d",
        "MATCH-PENDING  100.00%                       0xc  e  (byte-exact, [match] R17,R4)",
    };
    for (size_t i = 0; i < AVP_ARRAY_LEN(want); i++) CHECK_STR(match_function_line(avp_arena(), avp_json_at(recs, i)), want[i]);
}

AVP_TEST(summary_line) {
    AvpArena *a = avp_arena();
    AvpJson *res = avp_json_obj(a);
    avp_json_set(a, res, AVP_S("unit"), avp_json_strz(a, "main/x"));
    avp_json_set(a, res, AVP_S("ok"), avp_json_bool(true));
    avp_json_set(a, res, AVP_S("functions"), sample_records());
    AvpJson *lay = avp_json_obj(a);
    avp_json_set(a, lay, AVP_S("status"), avp_json_strz(a, "differs"));
    avp_json_set(a, res, AVP_S("layout"), lay);
    AvpJson *rr = avp_json_obj(a);
    avp_json_set(a, rr, AVP_S("ok"), avp_json_bool(true));
    static const char *const f[] = {"1", "2"};
    avp_json_set(a, rr, AVP_S("findings"), strs(f, 2));
    avp_json_set(a, rr, AVP_S("r13_note"), avp_json_strz(a, "skipped"));
    avp_json_set(a, res, AVP_S("rules"), rr);
    avp_json_set(a, res, AVP_S("percent_source"), avp_json_strz(a, "objdiff"));
    avp_json_set(a, res, AVP_S("cached"), avp_json_bool(true));
    AvpJson *sec = avp_json_obj(a);
    avp_json_set(a, sec, AVP_S("compile"), avp_json_float(a, 1.234));
    avp_json_set(a, sec, AVP_S("compare"), avp_json_float(a, 0.5));
    avp_json_set(a, sec, AVP_S("total"), avp_json_float(a, 2.0));
    avp_json_set(a, res, AVP_S("seconds"), sec);
    CHECK_STR(match_summary_line(a, res),
              "main/x: 1/4 exact (1 diff, 1 missing, 1 match-pending, 1 extra) worst c 0.00% layout differs rules 2 "
              "[match], R13 NOT CHECKED | % from objdiff | compile 1.23s (cached), compare 0.50s, total 2.00s");
    MatchSummary s = match_summarise(res);
    CHECK(!s.matched && s.layout_bad && s.total == 4 && s.exact == 1);
    /* more lines than the limit: exact functions folded into one line */
    AvpStrVec v = match_unit_lines(a, res, false, 2);
    REQUIRE(v.n == 4);
    CHECK_STR(v.v[2], "... 2 more lines, use --all");
    CHECK_STR(v.v[3], "(1 exact functions not listed, use --all)");
    CHECK_EQ_U64(match_unit_lines(a, res, true, 2).n, 5);
}

AVP_TEST(changes) {
    AvpArena *a = avp_arena();
    AvpJson *old = avp_json_obj(a), *of = avp_json_obj(a);
    double p50 = 50.0, p60 = 60.0, p100 = 100.0;
    avp_json_set(a, of, AVP_S("b"), rec("b", "DIFF", 3, 0, &p50, 4));
    avp_json_set(a, of, AVP_S("c"), rec("c", "EXACT", 0, 0, &p100, 4));
    avp_json_set(a, of, AVP_S("gone"), rec("gone", "DIFF", 1, 0, &p50, 4));
    avp_json_set(a, of, AVP_S("same"), rec("same", "EXACT", 0, 0, &p100, 4));
    avp_json_set(a, old, AVP_S("functions"), of);
    AvpJson *now = avp_json_arr(a);
    avp_json_arr_push(a, now, rec("b", "DIFF", 2, 0, &p60, 4));
    avp_json_arr_push(a, now, rec("c", "DIFF", 1, 0, &p60, 4));
    avp_json_arr_push(a, now, rec("same", "EXACT", 0, 0, &p100, 4));
    avp_json_arr_push(a, now, rec("new", "EXACT", 0, 0, &p100, 4));
    MatchChange *ch = NULL;
    size_t n = match_changes(a, old, now, false, &ch);
    REQUIRE(n == 4);
    CHECK_CZ(ch[0].kind, "improved");
    CHECK_CZ(ch[1].kind, "newly broken");
    CHECK_CZ(ch[2].kind, "new");
    CHECK_CZ(ch[3].kind, "gone");
    CHECK_EQ_U64(match_changes(a, old, now, true, &ch), 3);
}

/* A function byte-exact in source but bound differently from retail (an inline virtual that retail has weak,
 * defined out of line and so global in the object) is BINDING, not EXACT, and the unit is not matched. */
AVP_TEST(binding) {
    AvpArena *a = avp_arena();
    AvpMap *retail = cc_parse_listing(a,
                                      AVP_S(".fn isStream__Q24FMOD6SoundIFv, weak\n"
                                            "/* 80123450 0011F450  38 60 00 00 */\tli r3, 0x0\n"
                                            ".endfn isStream__Q24FMOD6SoundIFv\n"
                                            ".fn \"__sinit_\\x_cpp\", local\n"
                                            ".endfn \"__sinit_\\x_cpp\"\n"
                                            ".fn g, global\n"
                                            ".endfn g\n"),
                                      NULL);
    const CcFn *rw = avp_map_get(retail, AVP_S("isStream__Q24FMOD6SoundIFv"))->p;
    CHECK_STR(rw->bind, "weak");
    CHECK_STR(((const CcFn *)avp_map_get(retail, AVP_S("__sinit_\\x_cpp"))->p)->bind, "local");
    CHECK_STR(((const CcFn *)avp_map_get(retail, AVP_S("g"))->p)->bind, "global");

    /* the compiled side: the ELF symbol's binding wins over the listing's */
    CcSym syms[2] = {{0}, {.name = AVP_S("isStream__Q24FMOD6SoundIFv"), .bind = 1, .type = CC_STT_FUNC, .shndx = 1}};
    CcElf elf = {.symbols = syms, .nsymbols = 2, .functions = avp_map_new()};
    avp_map_put(elf.functions, syms[1].name, NULL)->i = 1;
    CcFn cfn = {.name = syms[1].name, .elf = &elf, .bind = AVP_S("weak")};
    CHECK_STR(match_compiled_binding(&cfn), "global");
    syms[1].bind = 2;
    CHECK_STR(match_compiled_binding(&cfn), "weak");
    syms[1].bind = 0;
    CHECK_STR(match_compiled_binding(&cfn), "local");
    CcFn listed = {.name = AVP_S("other"), .elf = &elf, .bind = AVP_S("global")};
    CHECK_STR(match_compiled_binding(&listed), "global"); /* no ELF symbol: the listing's */
    CHECK(!match_compiled_binding(NULL).n);

    CHECK_CZ(match_binding_detail(a, AVP_S("global"), rw->bind), "source global, target weak");
    CHECK_CZ(match_binding_detail(a, AVP_S("global"), AVP_S("local")), "source global, target local");
    CHECK(!match_binding_detail(a, AVP_S("weak"), rw->bind));
    CHECK(!match_binding_detail(a, AVP_S(""), rw->bind));
    CHECK(!match_binding_detail(a, AVP_S("global"), AVP_S("")));

    double p100 = 100.0;
    AvpJson *b = rec("isStream__Q24FMOD6SoundIFv", MATCH_BINDING, 0, 0, &p100, 8);
    avp_json_set(a, b, AVP_S("binding"), avp_json_strz(a, "source global, target weak"));
    CHECK_STR(match_function_line(a, b),
              "BINDING        100.00% byte-exact            0x8  isStream__Q24FMOD6SoundIFv  (source global, target weak)");
    AvpJson *res = avp_json_obj(a), *recs = avp_json_arr(a);
    avp_json_arr_push(a, recs, rec("a", "EXACT", 0, 0, &p100, 4));
    avp_json_arr_push(a, recs, b);
    avp_json_set(a, res, AVP_S("unit"), avp_json_strz(a, "main/x"));
    avp_json_set(a, res, AVP_S("ok"), avp_json_bool(true));
    avp_json_set(a, res, AVP_S("functions"), recs);
    MatchSummary s = match_summarise(res);
    CHECK(!s.matched && s.exact == 1 && s.total == 2 && s.counts[MATCH_S_BINDING] == 1);
    CHECK(match_exit_code(&res, 1) == SHSM_EXIT_FINDING);
    CHECK(avp_str_contains(match_summary_line(a, res), AVP_S("main/x: 1/2 exact (1 binding) worst isStream")));
}

/* Every row matches but a call names a symbol the game does not have (WorldSectorDeinstanceAll for retail's
 * _rpWorldSectorDeinstanceAll): RELOC, naming both, and not matched. */
AVP_TEST(reloc) {
    AvpArena *a = avp_arena();
    CcRow rrows[2] = {{.text = AVP_S("bl _rpWorldSectorDeinstanceAll"), .has_ref = true,
                       .ref = {.name = AVP_S("_rpWorldSectorDeinstanceAll"), .kind = AVP_S("rel24")}},
                      {.text = AVP_S("lwz r3, lbl_80401230@sda21(r13)"), .has_ref = true,
                       .ref = {.name = AVP_S("lbl_80401230"), .off = 8, .kind = AVP_S("sda21")}}};
    CcSym syms[3] = {{0},
                     {.name = AVP_S("WorldSectorDeinstanceAll"), .bind = 1, .type = 0, .shndx = 0},
                     {.name = AVP_S(".sbss"), .type = CC_STT_SECTION, .shndx = 2}};
    CcSection secs[3] = {{0}, {.name = AVP_S(".text")}, {.name = AVP_S(".sbss")}};
    CcElf elf = {.sections = secs, .nsections = 3, .symbols = syms, .nsymbols = 3, .functions = avp_map_new()};
    CcReloc rel[2] = {{.offset = 0, .type = CC_R_REL24, .sym = 1}, {.offset = 4, .type = CC_R_EMB_SDA21, .sym = 2, .addend = 4}};
    CcRow crows[2] = {{.text = AVP_S("bl WorldSectorDeinstanceAll"), .reloc = &rel[0]},
                      {.text = AVP_S("lwz r3, ...(r13)"), .reloc = &rel[1]}};
    CcFn rfn = {.name = AVP_S("f"), .rows = rrows, .nrows = 2}, cfn = {.name = AVP_S("f"), .rows = crows, .nrows = 2, .elf = &elf};
    CcTargetDiff tds[2] = {{.i = 0, .j = 0, .kind = "target"}, {.i = 1, .j = 1, .kind = "unresolved"}};
    CcTdList tl = {tds, 1}, ul = {tds + 1, 1}, none = {NULL, 0};
    CcCompareResult c = {.retail_fn = &rfn, .compiled_fn = &cfn, .target_mismatches = &tl, .unresolved = &none};
    CHECK_CZ(match_reloc_detail(a, &c), "source WorldSectorDeinstanceAll, target _rpWorldSectorDeinstanceAll");
    c.unresolved = &ul;
    CHECK_CZ(match_reloc_detail(a, &c), "source WorldSectorDeinstanceAll, target _rpWorldSectorDeinstanceAll; 1 more");
    c.target_mismatches = &none; /* an undecided target alone is not exact either */
    CHECK_CZ(match_reloc_detail(a, &c), "source .sbss+0x4, target lbl_80401230+0x8");
    c.unresolved = &none;
    CHECK(!match_reloc_detail(a, &c)); /* every target resolved: EXACT */
    c.target_mismatches = &tl;
    c.edit = 1; /* a row differs: DIFF */
    CHECK(!match_reloc_detail(a, &c));
    c.edit = 0;
    tds[0].kind = "branch"; /* control flow: DIFF */
    CHECK(!match_reloc_detail(a, &c));

    double p100 = 100.0;
    AvpJson *r = rec("f", MATCH_RELOC, 0, 1, &p100, 8);
    avp_json_set(a, r, AVP_S("reloc"), avp_json_strz(a, "source WorldSectorDeinstanceAll, target _rpWorldSectorDeinstanceAll"));
    AvpStr want = avp_pyfmt(a, "%-13s %8s %-17s %7s  %s", "RELOC", "100.00%", "rows match", "0x8",
                            "f  (source WorldSectorDeinstanceAll, target _rpWorldSectorDeinstanceAll)");
    CHECK_STR(match_function_line(a, r), want.p);
    AvpJson *res = avp_json_obj(a), *recs = avp_json_arr(a);
    avp_json_arr_push(a, recs, r);
    avp_json_set(a, res, AVP_S("unit"), avp_json_strz(a, "main/x"));
    avp_json_set(a, res, AVP_S("ok"), avp_json_bool(true));
    avp_json_set(a, res, AVP_S("functions"), recs);
    MatchSummary s = match_summarise(res);
    CHECK(!s.matched && s.exact == 0 && s.counts[MATCH_S_RELOC] == 1);
    CHECK(match_exit_code(&res, 1) == SHSM_EXIT_FINDING);
    CHECK(avp_str_contains(match_summary_line(a, res), AVP_S("main/x: 0/1 exact (1 reloc) worst f")));
}

AVP_TEST(stale_asm_line) {
    AvpArena *a = avp_arena();
    char *dir = avp_mkdtemp(a, "matchstale", "", NULL);
    REQUIRE(dir != NULL);
    ShsmRepo r = {0};
    r.root = dir;
    r.version = GAME_ID;
    r.asm_dir = avp_join(a, dir, "asm");
    r.symbols_txt = avp_join(a, dir, "symbols.txt");
    r.splits_txt = avp_join(a, dir, "splits.txt");
    const char *asm_path = shsm_repo_asm_path(a, &r, "main/game/Foo");
    REQUIRE(avp_makedirs(avp_cz(a, avp_path_dirname(asm_path)), true));
    REQUIRE(avp_write_file(asm_path, "x", 1));
    REQUIRE(avp_write_file(r.symbols_txt, "x", 1));
    REQUIRE(avp_write_file(r.splits_txt, "x", 1));
    const i64 sec = 1000000000LL;
    REQUIRE(avp_utime_ns(asm_path, 2000 * sec, 2000 * sec));
    REQUIRE(avp_utime_ns(r.symbols_txt, 1000 * sec, 1000 * sec));
    REQUIRE(avp_utime_ns(r.splits_txt, 1000 * sec, 1000 * sec));
    CHECK(match_stale_asm_line(a, &r, "main/game/Foo") == NULL);
    REQUIRE(avp_utime_ns(r.symbols_txt, 3000 * sec, 3000 * sec));
    const char *line = match_stale_asm_line(a, &r, "main/game/Foo");
    REQUIRE(line != NULL);
    CHECK(strstr(line, "is older than config/" GAME_ID "/symbols.txt") != NULL);
    CHECK(strstr(line, "run `tools/bin/ninja.exe`") != NULL);
    REQUIRE(avp_utime_ns(r.symbols_txt, 1000 * sec, 1000 * sec));
    REQUIRE(avp_utime_ns(r.splits_txt, 3000 * sec, 3000 * sec));
    line = match_stale_asm_line(a, &r, "main/game/Foo");
    REQUIRE(line != NULL);
    CHECK(strstr(line, "splits.txt") != NULL);
    CHECK(match_stale_asm_line(a, &r, "main/game/NoAsm") == NULL);
    avp_tempdir_cleanup(dir);
}

AVP_TEST(json_eq) {
    AvpArena *a = avp_arena();
    AvpJson *x = avp_json_parse(a, AVP_S("{\"a\": 1, \"b\": [1.0, null, \"s\"]}"), NULL);
    AvpJson *y = avp_json_parse(a, AVP_S("{\"b\": [1, null, \"s\"], \"a\": 1.0}"), NULL);
    CHECK(match_json_eq(x, y));
    CHECK(match_json_eq(match_json_copy(a, x), x));
    CHECK(!match_json_eq(x, avp_json_parse(a, AVP_S("{\"a\": 1}"), NULL)));
    CHECK(match_json_eq(NULL, avp_json_null()));
}

AVP_TEST_MAIN("match")
