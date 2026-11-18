//
// Copyright © 2021-2024, David Priver <david@davidpriver.com>
//

#include "compiler_warnings.h"
// #define HEAVY_RECORDING
#define USE_TESTING_ALLOCATOR
#define REPLACE_MALLOCATOR
#define USE_RECORDED_ALLOCATOR
#include "Allocators/testing_allocator.h"
#define DNDC_EXAMPLE
#include <stdio.h>
#define DNDC_API static inline
#include "dndc.h"
#include "dndc_long_string.h"
#include "dndc.c"
#include "Utils/testing.h"
#include "Utils/argument_parsing.h"

#define TESTS(X) \
    X(TestDndc1) \
    X(TestDndc2) \
    X(TestDndc3) \
    X(TestDndcOutParam) \
    X(TestDndcFragment) \
    X(TestDndcTableMultiline) \
    X(TestFormatTable) \
    X(TestFormatList) \
    X(TestFormatBullets) \
    X(TestFormatKV) \
    X(TestFormatMD) \
    X(TestFormatTrailingColon) \
    X(TestCrashesFixed) \
    X(TestEscapedFixed) \
    X(TestExamplesWork) \
    X(TestUntrusted) \
    X(TestSpecialChars) \
    X(TestInlineEscapes) \
    X(TestBackticks) \
    X(TestMaliciousLinks) \
    X(TestImgAttributes) \
    X(TestJs) \
    X(TestFileCache) \
    X(TestExpand) \
    X(TestMd) \
    X(TestUtf16Syntax) \
    X(TestShebang) \

// These are forward function declarations.
#define X(t) static TestFunc t;
TESTS(X)
#undef X

int main(int argc, char** argv){
    testing_allocator_init();
    #define X(t) RegisterTest(t);
    TESTS(X)
    #undef X
    ArgToParse kw_args[] = {
        {
            .name = SV("-F"),
            .altname1 = SV("--fail-at"),
            .help = "Fail after this many allocations",
            .dest = ARGDEST(&THE_TestingAllocator.fail_at),
        }
    };
    ArgParseKwParams extra_kwargs = {
        .args = kw_args,
        .count = arrlen(kw_args),
    };
    int ret = test_main(argc, argv, &extra_kwargs);
    testing_assert_all_freed();
    return ret;
}

TestFunction(TestDndc1){
    TESTBEGIN();
    StringView source = SV(
        "::md\n"
        "   * Hello World\n"
        "   * This is amazing!\n"
        "::js\n"
        "  ctx.root.add_child('hello');\n"
    );
    uint64_t flags = DNDC_FLAGS_NONE
        | DNDC_SUPPRESS_WARNINGS
        | DNDC_DONT_PRINT_ERRORS
        | DNDC_DISALLOW_ATTRIBUTE_DIRECTIVE_OVERLAP
        ;
    LongString output = {0};
    int e = run_the_dndc(OUTPUT_HTML, flags, SV(""), source, SV(""), &output, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
    TestExpectFalse(e);
    if(!e) dndc_free_string(output);
    TESTEND();
}

TestFunction(TestDndc2){
    TESTBEGIN();
    StringView source = SV(
        "::md\n"
        "   * Hello World\n"
        "   * This is amazing!\n"
        "::js\n"
        "  ctx.root.add_child('hello')\n"
    );
    uint64_t flags = DNDC_FLAGS_NONE
        | DNDC_SUPPRESS_WARNINGS
        | DNDC_DONT_PRINT_ERRORS
        | DNDC_DISALLOW_ATTRIBUTE_DIRECTIVE_OVERLAP
        ;
    LongString output = {0};
    int e = run_the_dndc(OUTPUT_HTML, flags, SV(""), source, SV(""), &output, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
    TestExpectFalse(e);
    if(!e) dndc_free_string(output);
    TESTEND();
}
TestFunction(TestDndc3){
    TESTBEGIN();
    StringView source = SV(
        "::asjdiasjdmd\n"
        "   * Hello World\n"
        "   * This is amazing!\n"
        "::js\n"
        "  ctx.root.add_child('hello')\n"
    );
    uint64_t flags = DNDC_FLAGS_NONE
        | DNDC_SUPPRESS_WARNINGS
        | DNDC_DONT_PRINT_ERRORS
        | DNDC_DISALLOW_ATTRIBUTE_DIRECTIVE_OVERLAP
        ;
    LongString output = {0};
    int e = run_the_dndc(OUTPUT_HTML, flags, SV(""), source, SV(""), &output, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
    TestExpectFalse(output.text);
    TestExpectTrue(e);
    TESTEND();
}


TestFunction(TestImgAttributes){
    TESTBEGIN();
    StringView source = SV(
        "::img #noinline\n"
        "   SomeImg.png\n"
        "   width=600\n"
        "   height = 800\n"
        "   alt = \"Hello World!\"\n"
    );
    LongString expected = LS(
            "<div>\n"
            "<img src=\"SomeImg.png\" width=\"600\" height=\"800\" alt=\"&quot;Hello World!&quot;\">\n"
            "</div>\n"
            );
    uint64_t flags = DNDC_FLAGS_NONE
        | DNDC_SUPPRESS_WARNINGS
        | DNDC_DONT_PRINT_ERRORS
        | DNDC_DISALLOW_ATTRIBUTE_DIRECTIVE_OVERLAP
        | DNDC_FRAGMENT_ONLY
        ;
    LongString output = {0};
    int e = run_the_dndc(OUTPUT_HTML, flags, SV(""), source, SV(""), &output, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
    TestExpectFalse(e);
    TestExpectEquals2(LS_equals, output, expected);
    dndc_free_string(output);
    TESTEND();
}
TestFunction(TestDndcOutParam){
    TESTBEGIN();
    StringView source = SV(
        "Hello::title\n"
        "::md\n"
        "   * Hello World\n"
        "   * This is amazing!\n"
        "::js\n"
        "  ctx.root.add_child('hello')\n"
    );
    uint64_t flags = DNDC_FLAGS_NONE
        | DNDC_SUPPRESS_WARNINGS
        | DNDC_DONT_PRINT_ERRORS
        | DNDC_DISALLOW_ATTRIBUTE_DIRECTIVE_OVERLAP
        ;
    LongString outdata = {0};
    int e = run_the_dndc(OUTPUT_HTML, flags, SV(""), source, SV(""), &outdata, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
    TestExpectFalse(e);
    if(!e){
        // A bit brittle of a test, but it shows that the outparam works.
        LongString expected = LS(
            "<!DOCTYPE html>\n"
            "<html lang=\"en\">\n"
            "<head>\n"
            "<meta charset=\"UTF-8\">\n"
            "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0, user-scalable=yes\">\n"
            "<title>Hello</title>\n"
            "</head>\n"
            "<body>\n"
            "<h1 id=\"hello\">Hello</h1>\n"
            "<div>\n"
            "<ul>\n"
            "<li>\n"
            "Hello World\n"
            "</li>\n"
            "<li>\n"
            "This is amazing!\n"
            "</li>\n"
            "</ul>\n"
            "</div>\n"
            "hello\n"
            "</body>\n"
            "</html>\n");
        TestExpectEquals(expected.length, outdata.length);
        TestExpectEquals2(LS_equals, expected, outdata);
        dndc_free_string(outdata);
    }
    TESTEND();
}
TestFunction(TestDndcFragment){
    TESTBEGIN();
    StringView source = SV(
        "Hello::title\n"
        "::md\n"
        "   * Hello World\n"
        "   - This is amazing!\n"
        "   o round bullets\n"
        "   • unicode bullets\n"
        "::js\n"
        "  ctx.root.add_child('hello')\n"
        "::css\n"
        "  p { color: blue;}\n"
    );
    uint64_t flags = DNDC_FLAGS_NONE
        | DNDC_SUPPRESS_WARNINGS
        | DNDC_DONT_PRINT_ERRORS
        | DNDC_FRAGMENT_ONLY
        | DNDC_DISALLOW_ATTRIBUTE_DIRECTIVE_OVERLAP
        ;
    LongString outdata = {0};
    int e = run_the_dndc(OUTPUT_HTML, flags, SV(""), source, SV(""), &outdata, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
    TestExpectFalse(e);
    if(!e){
        // A bit brittle of a test, but it shows that the outparam works.
        LongString expected = LS(
            "<style>\n"
            "p { color: blue;}\n"
            "</style>\n"
            "<h1 id=\"hello\">Hello</h1>\n"
            "<div>\n"
            "<ul>\n"
            "<li>\n"
            "Hello World\n"
            "</li>\n"
            "<li>\n"
            "This is amazing!\n"
            "</li>\n"
            "<li>\n"
            "round bullets\n"
            "</li>\n"
            "<li>\n"
            "unicode bullets\n"
            "</li>\n"
            "</ul>\n"
            "</div>\n"
            "hello\n"
            );
        TestExpectEquals(expected.length, outdata.length);
        TestExpectEquals2(LS_equals, expected, outdata);
        dndc_free_string(outdata);
    }
    TESTEND();
}
TestFunction(TestDndcTableMultiline){
    TESTBEGIN();
    StringView source = SV(
        "::table\n"
        "  d8|thing\n"
        "  1|this is a multiline\n"
        "    table\n"
        "  2| This is a singleline cell\n"
        "  3| This\n"
        "     is\n"
        "     another\n"
        "     multiline\n"
        "     table\n"
    );
    uint64_t flags = DNDC_FLAGS_NONE
        | DNDC_SUPPRESS_WARNINGS
        | DNDC_DONT_PRINT_ERRORS
        | DNDC_DISALLOW_ATTRIBUTE_DIRECTIVE_OVERLAP
        ;
    LongString outdata = {0};
    int e = run_the_dndc(OUTPUT_HTML, flags, SV(""), source, SV(""), &outdata, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
    TestExpectFalse(e);
    if(!e){
        // A bit brittle of a test, but it shows that the outparam works.
        LongString expected = LS(
            "<!DOCTYPE html>\n"
            "<html lang=\"en\">\n"
            "<head>\n"
            "<meta charset=\"UTF-8\">\n"
            "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0, user-scalable=yes\">\n"
            "</head>\n"
            "<body>\n"
            "<div>\n"
            "<table>\n"
            "<thead>\n"
            "<tr>\n"
            "<th>d8\n"
            "</th>\n"
            "<th>thing\n"
            "</th>\n"
            "</tr>\n"
            "</thead>\n"
            "<tbody>\n"
            "<tr>\n"
            "<td>1\n"
            "</td>\n"
            "<td>this is a multiline\n"
            "table\n"
            "</td>\n"
            "</tr>\n"
            "<tr>\n"
            "<td>2\n"
            "</td>\n"
            "<td>This is a singleline cell\n"
            "</td>\n"
            "</tr>\n"
            "<tr>\n"
            "<td>3\n"
            "</td>\n"
            "<td>This\n"
            "is\n"
            "another\n"
            "multiline\n"
            "table\n"
            "</td>\n"
            "</tr>\n"
            "</tbody></table>\n"
            "</div>\n"
            "</body>\n"
            "</html>\n"
            );
        TestExpectEquals(expected.length, outdata.length);
        TestExpectEquals2(LS_equals, expected, outdata);
        dndc_free_string(outdata);
    }
    TESTEND();
}
TestFunction(TestFormatTable){
    TESTBEGIN();
    StringView source = SV(
        "::table\n"
        "  d8|thing\n"
        "  1|this is a multiline\n"
        "    table\n"
        "  2| This is a singleline cell\n"
        "  3| This\n"
        "     is\n"
        "     another\n"
        "     multiline\n"
        "     table\n"
        "  4 | This is a really long text table. As you can see, it is much longer than it really needs to be. But whatever. Long things are long. Long live the long thing! So why not. Be long!\n"
    );
    uint64_t flags = DNDC_FLAGS_NONE
        | DNDC_SUPPRESS_WARNINGS
        | DNDC_DONT_PRINT_ERRORS
        | DNDC_DISALLOW_ATTRIBUTE_DIRECTIVE_OVERLAP
        ;
    LongString outdata = {0};
    int e = run_the_dndc(OUTPUT_REFORMAT, flags, SV(""), source, SV(""), &outdata, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
    TestExpectFalse(e);
    if(!e){
        // A bit brittle of a test, but it shows that the outparam works.
        LongString expected = LS(
        "::table\n"
        "  d8 | thing\n"
        "  1  | this is a multiline table\n"
        "  2  | This is a singleline cell\n"
        "  3  | This is another multiline table\n"
        "  4  | This is a really long text table. As you can see, it is much longer than\n"
        "       it really needs to be. But whatever. Long things are long. Long live the\n"
        "       long thing! So why not. Be long!\n"
            );
        TestExpectEquals(expected.length, outdata.length);
        TestExpectEquals2(LS_equals, expected, outdata);
        dndc_free_string(outdata);
    }
    source = SV(
            "::table\n"
            "  a\n"
            "  b\n"
            );
    outdata = (LongString){0};
    e = run_the_dndc(OUTPUT_REFORMAT, flags, SV(""), source, SV(""), &outdata, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
    TestExpectFalse(e);
    if(!e){
        LongString expected = LS(
                "::table\n"
                "  a\n"
                "  b\n");
        TestExpectEquals(expected.length, outdata.length);
        TestExpectEquals2(LS_equals, expected, outdata);
        dndc_free_string(outdata);
    }
    TESTEND();
}
TestFunction(TestFormatTrailingColon){
    TESTBEGIN();
    StringView source = SV(
        "24) STORERM#6: ::md .room @coord(813,873) #id(area-24)\n"
        "  Read aloud: ::quote\n"
        "    ::md\n"
        "      A room.\n"
        "  Contents: ::table\n"
        "    Item | Count\n"
        "    Key | 1\n"
        "Plain heading::md\n"
        "  Unchanged.\n"
    );
    LongString formatted = {0};
    int e = dndc_format(source, &formatted, NULL, NULL);
    TestExpectFalse(e);
    if(!e){
        LongString reformatted = {0};
        int e2 = dndc_format(LS_to_SV(formatted), &reformatted, NULL, NULL);
        TestExpectFalse(e2);
        if(!e2){
            TestExpectEquals2(LS_equals, formatted, reformatted);
            dndc_free_string(reformatted);
        }
        LongString before = {0}, after = {0};
        int e3 = run_the_dndc(OUTPUT_HTML, 0, SV(""), source, SV(""), &before, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
        int e4 = run_the_dndc(OUTPUT_HTML, 0, SV(""), LS_to_SV(formatted), SV(""), &after, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
        TestExpectFalse(e3);
        TestExpectFalse(e4);
        if(!e3 && !e4) TestExpectEquals2(LS_equals, before, after);
        dndc_free_string(before);
        dndc_free_string(after);
        dndc_free_string(formatted);
    }
    TESTEND();
}
TestFunction(TestFormatList){
    TESTBEGIN();
    StringView source = SV(
        "3.14 units and 1.First are prose.\n"
        "1. 1\n"
        "2. 2\n"
        "3. 3\n"
        "4. 4\n"
        "5. 5\n"
        "6. 1\n"
        "7. 2\n"
        "8. 3\n"
        "9. 4\n"
        "10. 5\n"
        "11. 5\n"
        "12. 5\n"
    );
    uint64_t flags = DNDC_FLAGS_NONE
        | DNDC_SUPPRESS_WARNINGS
        | DNDC_DONT_PRINT_ERRORS
        | DNDC_DISALLOW_ATTRIBUTE_DIRECTIVE_OVERLAP
        ;
    LongString outdata = {0};
    int e = run_the_dndc(OUTPUT_REFORMAT, flags, SV(""), source, SV(""), &outdata, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
    TestExpectFalse(e);
    if(!e){
        // A bit brittle of a test, but it shows that the outparam works.
        LongString expected = LS(
            "3.14 units and 1.First are prose.\n"
            "\n"
            "1. 1\n"
            "2. 2\n"
            "3. 3\n"
            "4. 4\n"
            "5. 5\n"
            "6. 1\n"
            "7. 2\n"
            "8. 3\n"
            "9. 4\n"
            "10. 5\n"
            "11. 5\n"
            "12. 5\n"
        );
        TestExpectEquals(expected.length, outdata.length);
        TestExpectEquals2(LS_equals, expected, outdata);
        {
            // check it parses after format
            LongString output = {0};
            int e2 = run_the_dndc(OUTPUT_REFORMAT, flags, SV(""), LS_to_SV(outdata),  SV(""), &output, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
            TestExpectFalse(e2);
            if(!e2) dndc_free_string(output);
        }
        dndc_free_string(outdata);
    }
    TESTEND();
}
TestFunction(TestFormatBullets){
    TESTBEGIN();
    StringView source = SV(
        "Hello\n"
        "* 1\n"
        "- 2\n"
        "+ 3\n"
        "• 4\n"
        "• 5\n"
        "  6\n"
        "o 7\n"
    );
    uint64_t flags = DNDC_FLAGS_NONE
        | DNDC_SUPPRESS_WARNINGS
        | DNDC_DONT_PRINT_ERRORS
        | DNDC_DISALLOW_ATTRIBUTE_DIRECTIVE_OVERLAP
        ;
    LongString outdata = {0};
    int e = run_the_dndc(OUTPUT_REFORMAT, flags, SV(""), source, SV(""), &outdata, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
    TestExpectFalse(e);
    if(!e){
        // A bit brittle of a test, but it shows that the outparam works.
        LongString expected = LS(
            "Hello\n"
            "\n"
            "• 1\n"
            "• 2\n"
            "• 3\n"
            "• 4\n"
            "• 5 6\n"
            "• 7\n"
        );
        TestExpectEquals(expected.length, outdata.length);
        TestExpectEquals2(LS_equals, expected, outdata);
        {
            // check it parses after format
            LongString output = {0};
            int e2 = run_the_dndc(OUTPUT_REFORMAT, flags, SV(""), LS_to_SV(outdata),  SV(""), &output, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
            TestExpectFalse(e2);
            if(!e2) dndc_free_string(output);
        }
        dndc_free_string(outdata);
    }
    TESTEND();
}
TestFunction(TestFormatKV){
    TESTBEGIN();
    StringView source = SV(
        "::kv.a.b.c.d.e.f\n"
        "  AC: 13\n"
        "  Attacks: +3 claws (2)\n"
        "    +5 bite\n"
        "  HP: 22\n"
        "  Ref: +3\n"
        "  Fort: +4\n"
        "  Will: +5\n"
    );
    uint64_t flags = DNDC_FLAGS_NONE
        | DNDC_SUPPRESS_WARNINGS
        | DNDC_DONT_PRINT_ERRORS
        | DNDC_DISALLOW_ATTRIBUTE_DIRECTIVE_OVERLAP
        ;
    LongString outdata = {0};
    int e = run_the_dndc(OUTPUT_REFORMAT, flags, SV(""), source, SV(""), &outdata, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
    TestExpectFalse(e);
    if(!e){
        // A bit brittle of a test, but it shows that the outparam works.
        LongString expected = LS(
            "::kv .a .b .c .d .e .f\n"
            "  AC:      13\n"
            "  Attacks: +3 claws (2) +5 bite\n"
            "  HP:      22\n"
            "  Ref:     +3\n"
            "  Fort:    +4\n"
            "  Will:    +5\n"
        );
        TestExpectEquals(expected.length, outdata.length);
        TestExpectEquals2(LS_equals, expected, outdata);
        {
            // check it parses after format
            LongString output = {0};
            int e2 = run_the_dndc(OUTPUT_REFORMAT, flags, SV(""),  LS_to_SV(outdata), SV(""), &output, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
            TestExpectFalse(e2);
            if(!e2){
                dndc_free_string(output);
            }
        }
        dndc_free_string(outdata);
    }
    TESTEND();
}
TestFunction(TestFormatMD){
    // This tests that we don't break in such a that breaks the
    // semantics of the document (mostly from lists).
    TESTBEGIN();
    struct {StringView src, expected;} test_cases[]= {
#if defined(TEN) || defined(EIGHTY) || defined(SEVENTYNINE)
#error "Why would you define TEN, EIGHTY or SEVENTYNINE?"
#endif
#define TEN "aaaaaaaaaa"
#define EIGHTY TEN TEN TEN TEN TEN TEN TEN TEN
#define SEVENTYNINE TEN TEN TEN TEN TEN TEN TEN "aaaaaaaaa"
        {
            .src = SV(EIGHTY),
            .expected = SV(EIGHTY "\n"),
        },
        {
            .src = SV(EIGHTY "\n"),
            .expected = SV(EIGHTY "\n"),
        },
        {
            .src = SV(EIGHTY " 1."),
            .expected = SV(EIGHTY " 1.\n"),
        },
        {
            .src      = SV(EIGHTY " 1. 1. 1. 1. 1. 1. 1."),
            .expected = SV(EIGHTY " 1. 1. 1. 1. 1. 1. 1.\n"),
        },
        {
            .src = SV(EIGHTY " b."),
            .expected = SV(EIGHTY "\nb.\n"),
        },
        {
            .src = SV(EIGHTY " - 1"),
            .expected = SV(EIGHTY " -\n1\n"),
        },
        {
            .src = SV(EIGHTY " • 1"),
            .expected = SV(EIGHTY " •\n1\n"),
        },
        {
            .src = SV(EIGHTY " - 1."),
            .expected = SV(EIGHTY " - 1.\n"),
        },
        {
            .src = SV(EIGHTY " + 1"),
            .expected = SV(EIGHTY " +\n1\n"),
        },
        {
            .src = SV(EIGHTY " * 1"),
            .expected = SV(EIGHTY " *\n1\n"),
        },
        {
            .src = SV(EIGHTY "   *        1"),
            .expected = SV(EIGHTY " *\n1\n"),
        },
        {
            .src = SV(SEVENTYNINE),
            .expected = SV(SEVENTYNINE "\n"),
        },
        {
            .src = SV(SEVENTYNINE "\n"),
            .expected = SV(SEVENTYNINE "\n"),
        },
        {
            .src = SV(SEVENTYNINE " 1."),
            .expected = SV(SEVENTYNINE " 1.\n"),
        },
        {
            .src = SV(SEVENTYNINE " o"),
            .expected = SV(SEVENTYNINE " o\n"),
        },
        {
            .src = SV(SEVENTYNINE " •"),
            .expected = SV(SEVENTYNINE " •\n"),
        },
        {
            .src = SV(SEVENTYNINE " - 1"),
            .expected = SV(SEVENTYNINE " -\n1\n"),
        },
        {
            .src = SV(SEVENTYNINE " - 1."),
            .expected = SV(SEVENTYNINE " - 1.\n"),
        },
        {
            .src = SV(SEVENTYNINE " + 1"),
            .expected = SV(SEVENTYNINE " +\n1\n"),
        },
        {
            .src = SV(SEVENTYNINE " * 1"),
            .expected = SV(SEVENTYNINE " *\n1\n"),
        },
        {
            .src = SV(SEVENTYNINE "   *        1"),
            .expected = SV(SEVENTYNINE " *\n1\n"),
        },
#undef TEN
#undef EIGHTY
#undef SEVENTYNINE
    };
    uint64_t flags = DNDC_FLAGS_NONE
        | DNDC_SUPPRESS_WARNINGS
        | DNDC_DONT_PRINT_ERRORS
        | DNDC_DISALLOW_ATTRIBUTE_DIRECTIVE_OVERLAP
        ;
    for(size_t i = 0; i < arrlen(test_cases); i++){
        StringView src = test_cases[i].src;
        StringView expected = test_cases[i].expected;
        LongString outdata = {0};
        int e = run_the_dndc(OUTPUT_REFORMAT, flags, SV(""), src, SV(""), &outdata, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,NULL, LS(""));
        TestExpectFalse(e);
        if(!e){
            TestExpectEquals2(LS_SV_equals, outdata, expected);
            dndc_free_string(outdata);
        }

    }
    (void)test_cases;
    TESTEND();
}

TestFunction(TestCrashesFixed){
    TESTBEGIN();
    uint64_t FLAGS = DNDC_FLAGS_NONE
        | DNDC_SUPPRESS_WARNINGS
        | DNDC_DONT_PRINT_ERRORS
        | DNDC_DISALLOW_ATTRIBUTE_DIRECTIVE_OVERLAP
        ;
    struct {
        LongString name;
        _Bool error; // if we expect an error
        uint64_t flags;
        enum OutputTarget target;
    } cases[] = {
        {.name=LS("TestCases/case1.dnd"),  .error=0, .flags=FLAGS, .target=OUTPUT_HTML},
        {.name=LS("TestCases/case2.dnd"),  .error=1,  .flags=FLAGS, .target=OUTPUT_HTML},
        {.name=LS("TestCases/case3.dnd"),  .error=1,  .flags=FLAGS, .target=OUTPUT_HTML},
        {.name=LS("TestCases/oob_md.dnd"), .error=0, .flags=FLAGS, .target=OUTPUT_MD},
    };
    for(size_t i = 0; i < arrlen(cases); i++){
        LongString output = {0};
        Allocator allocator = MALLOCATOR;
        // Read as binary to avoid appending a nul terminator
        // which can mask off-by-one read errors.
        ByteBuffer buff;
        FileError ferr = read_bin_file(cases[i].name.text, allocator, &buff);
        TestAssertSuccess(ferr);
        StringView text = {.length=buff.n_bytes, .text=buff.buff};
        int e = run_the_dndc(cases[i].target, cases[i].flags, SV("TestCases"), text, LS_to_SV(cases[i].name), &output, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
        if(cases[i].error){
            TestExpectTrue(e);
        }
        else {
            TestExpectFalse(e);
        }
        if(!e){
            dndc_free_string(output);
        }
        Allocator_free(allocator, text.text, text.length);
    }
    TESTEND();
}
TestFunction(TestEscapedFixed){
    TESTBEGIN();
    uint64_t FLAGS = DNDC_FLAGS_NONE
        | DNDC_SUPPRESS_WARNINGS
        | DNDC_DONT_PRINT_ERRORS
        | DNDC_DISALLOW_ATTRIBUTE_DIRECTIVE_OVERLAP
        ;
    struct {
        LongString name;
        _Bool error; // if we expect an error
        uint64_t flags;
    } cases[] = {
        {.name=LS("TestCases/class_escape.dnd"), .error=1, .flags=FLAGS},
        {.name=LS("TestCases/toc_escape.dnd"), .error=0, .flags=FLAGS},
    };
    for(size_t i = 0; i < arrlen(cases); i++){
        LongString output = {0};
        Allocator allocator = MALLOCATOR;
        // Read as binary to avoid appending a nul terminator
        // which can mask off-by-one read errors.
        ByteBuffer buff;
        FileError ferr = read_bin_file(cases[i].name.text, allocator, &buff);
        TestAssertSuccess(ferr);
        StringView text = {.length=buff.n_bytes, .text=buff.buff};
        int e = run_the_dndc(OUTPUT_HTML, cases[i].flags, SV("TestCases"), text, LS_to_SV(cases[i].name), &output, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
        if(cases[i].error){
            TestExpectTrue(e);
        }
        else {
            TestExpectFalse(e);
            if(!e){
                TestAssert(output.length);
                TestExpectFalse(strstr(output.text, "<script>"));
            }
        }
        if(!e){
            dndc_free_string(output);
        }
        Allocator_free(allocator, text.text, text.length);
    }
    TESTEND();
}
TestFunction(TestExamplesWork){
    TESTBEGIN();
    uint64_t flags = DNDC_FLAGS_NONE
        | DNDC_SUPPRESS_WARNINGS
        // | DNDC_DONT_PRINT_ERRORS
        | DNDC_DISALLOW_ATTRIBUTE_DIRECTIVE_OVERLAP
        ;
#include "TESTEXAMPLES.h"
    _Static_assert(arrlen(base_dirs) == arrlen(examples), "");
    DndcWorkerThread* worker = dndc_worker_thread_create();
    for(size_t i = 0; i < arrlen(examples); i++){
        LongString output = {0};
        Allocator allocator = MALLOCATOR;
        LongString data;
        FileError ferr = read_file(examples[i].text, allocator, &data);
        if(ferr.errored){
            TestPrintValue("Unable to open: examples[i]", examples[i]);
        }
        TestAssertSuccess(ferr);
        {
            int e = run_the_dndc(OUTPUT_HTML, flags, base_dirs[i], LS_to_SV(data), LS_to_SV(examples[i]), &output, NULL, NULL, dndc_stderr_log_func, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
            TestExpectFalse(e);
            if(e){
                TestPrintValue("Example failed:", examples[i]);
                TestPrintValue("Base dir:", base_dirs[i]);
            }
            else {
                dndc_free_string(output);
            }
        }
        {
            int e = run_the_dndc(OUTPUT_HTML, flags, base_dirs[i], LS_to_SV(data), LS_to_SV(examples[i]), &output, NULL, NULL, dndc_stderr_log_func, NULL, NULL, NULL, NULL, NULL, (WorkerThread*)worker, LS(""));
            TestExpectFalse(e);
            if(e){
                TestPrintValue("Example failed:", examples[i]);
                TestPrintValue("Base dir:", base_dirs[i]);
            }
            else {
                dndc_free_string(output);
            }
        }
        Allocator_free(allocator, data.text, data.length+1);
    }
    dndc_worker_thread_destroy(worker);
    TESTEND();
}
TestFunction(TestUntrusted){
    TESTBEGIN();
    uint64_t flags = DNDC_FLAGS_NONE
        | DNDC_SUPPRESS_WARNINGS
        | DNDC_DONT_PRINT_ERRORS
        | DNDC_INPUT_IS_UNTRUSTED
        | DNDC_DISALLOW_ATTRIBUTE_DIRECTIVE_OVERLAP
        ;
    LongString examples[] = {
        LS("Examples/Calendar/calendar.dnd"),
        LS("Examples/KrugsBasement/krugs-basement.dnd"),
        LS("Examples/Rules/mechanics.dnd"),
        LS("Examples/Rules/characters.dnd"),
        LS("TestCases/javascript_protocol.dnd"),
        // These aren't great tests.
        LS("TestCases/untrusted-imports.dnd"),
        LS("TestCases/untrusted-js.dnd"),
        LS("TestCases/untrusted-css.dnd"),
    };
    StringView base_dirs[] = {
        SV("Examples/Calendar"),
        SV("Examples/KrugsBasement"),
        SV("Examples/Rules"),
        SV("Examples/Rules"),
        SV("TestCases"),
        SV("TestCases"),
        SV("TestCases"),
        SV("TestCases"),
    };
    _Static_assert(arrlen(base_dirs) == arrlen(examples), "");
    for(size_t i = 0; i < arrlen(examples); i++){
        LongString output = {0};
        Allocator allocator = MALLOCATOR;
        LongString data;
        FileError ferr = read_file(examples[i].text, allocator, &data);
        TestAssertSuccess(ferr);
        int e = run_the_dndc(OUTPUT_HTML, flags, base_dirs[i], LS_to_SV(data), LS_to_SV(examples[i]), &output, NULL, NULL, dndc_stderr_log_func, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
        TestExpectFalse(output.text);
        TestExpectTrue(e);
        if(!e){
            TestPrintValue("source file", examples[i]);
        }
        Allocator_free(allocator, data.text, data.length+1);
    }
    StringView inline_examples[] = {
        SV(""
           "::script\n"
           "  foo.js\n"
        ),
        SV(""
           "::js\n"
           "  console.log(Args)\n"
        ),
    };
    for(size_t i = 0; i < arrlen(inline_examples); i++){
        LongString output = {0};
        StringView data = inline_examples[i];
        int e = run_the_dndc(OUTPUT_HTML, flags, base_dirs[i], data, SV("(string input"), &output, NULL, NULL, dndc_stderr_log_func, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
        TestExpectFalse(output.text);
        TestExpectTrue(e);
        if(!e){
            TestPrintValue("source file", examples[i]);
        }
    }
    TESTEND();
}

TestFunction(TestSpecialChars){
    TESTBEGIN();
    struct test_case {
        StringView source;
        StringView result;
    };
    uint64_t flags = 0
        | DNDC_ALLOW_BAD_LINKS
        | DNDC_SUPPRESS_WARNINGS
        | DNDC_FRAGMENT_ONLY
        ;
    struct test_case testcases[] = {
        {SV("prefix \\[literal\\] ordinary text -- more text <b>bold</b> & tail"),
         SV("prefix [literal] ordinary text &ndash; more text <b>bold</b> &amp; tail")},
        {SV("prefix café 日本語 \t middle\fword\x01 tail"),
         SV("prefix café 日本語 \t middle word tail")},
        {SV("---"), SV("&mdash;")},
        {SV("--"), SV("&ndash;")},
        {SV("--- ---"), SV("&mdash; &mdash;")},
        // e ones with all the numbers are long enough to trigger simd code
        {SV("1234567890123456 --- 1234567890123456"), SV("1234567890123456 &mdash; 1234567890123456")},
        {SV("1234567890123456 -- 1234567890123456"), SV("1234567890123456 &ndash; 1234567890123456")},
        {SV("1234567890123456 <p>hi!</p> 1234567890123456"), SV("1234567890123456 &lt;p&gt;hi!&lt;/p&gt; 1234567890123456")},
        {SV("<p>hi!</p> 1234567890123456"), SV("&lt;p&gt;hi!&lt;/p&gt; 1234567890123456")},
        {SV("<p>hi!</p>"), SV("&lt;p&gt;hi!&lt;/p&gt;")},
        {SV("1234567890123456 <i>hi!</i> 1234567890123456"), SV("1234567890123456 <i>hi!</i> 1234567890123456")},
        {SV("<i>hi!</i>"), SV("<i>hi!</i>")},
        {SV("1234567890123456 <b>hi!</b> 1234567890123456"), SV("1234567890123456 <b>hi!</b> 1234567890123456")},
        {SV("1234567890123456 <br>hi! 1234567890123456"), SV("1234567890123456 <br>hi! 1234567890123456")},
        {SV("1234567890123456 <s>hi!</s> 1234567890123456"), SV("1234567890123456 <s>hi!</s> 1234567890123456")},
        {SV("1234567890123456 [hi!] 1234567890123456"), SV("1234567890123456 <a href=\"hi\">hi!</a> 1234567890123456")},
        {SV("1234567890123456 \r 1234567890123456"), SV("1234567890123456   1234567890123456")},
        {SV("hi \r\n"), SV("hi")},
        {SV("<hr>hello!"), SV("<hr>hello!")},
        {SV("<b>hello!</b>"), SV("<b>hello!</b>")},
        {SV("<s>hello!</s>"), SV("<s>hello!</s>")},
        {SV("<i>hello!</i>"), SV("<i>hello!</i>")},
        {SV("<u>hello!</u>"), SV("<u>hello!</u>")},
        {SV("<tt>hello!</tt>"), SV("<tt>hello!</tt>")},
        {SV("<code>hello!</code>"), SV("<code>hello!</code>")},
    };

    for(size_t i = 0; i < arrlen(testcases); i++){
        LongString output = {0};
        int e = run_the_dndc(OUTPUT_HTML, flags, SV(""), testcases[i].source, SV(""), &output, NULL, NULL, dndc_stderr_log_func, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
        TestAssertFalse(e);
        TestExpectEquals2(SV_equals, sv_slice(LS_to_SV(output), sizeof("<p>\n")-1, testcases[i].result.length), testcases[i].result);
        if(!SV_equals(sv_slice(LS_to_SV(output), sizeof("<p>\n")-1, testcases[i].result.length), testcases[i].result)){
            TestPrintValue("output", output);
        }
        dndc_free_string(output);
    }
    TESTEND();
}
TestFunction(TestBackticks){
    TESTBEGIN();
    struct {StringView source, html, md;} cases[] = {
        {SV("`hello`"), SV("<tt>hello</tt>"), SV("`hello`")},
        {SV("`a` and `b`"), SV("<tt>a</tt> and <tt>b</tt>"), SV("`a` and `b`")},
        {SV("`unmatched"), SV("`unmatched"), SV("\\`unmatched")},
        {SV("\\`literal\\`"), SV("`literal`"), SV("\\`literal\\`")},
        {SV("`a\\`b`"), SV("<tt>a`b</tt>"), SV("``a`b``")},
        {SV("`\\[x\\] a\\|b std\\::vector \\\\`"),
         SV("<tt>[x] a|b std::vector \\</tt>"),
         SV("`[x] a|b std::vector \\`")},
        {SV("`[hello | target]`"), SV("<tt><a href=\"target\">hello</a></tt>"), SV("`[hello | target]`")},
        {SV("<tt>\\[x\\] <other></tt>"), SV("<tt>[x] &lt;other&gt;</tt>"), SV("`[x] <other>`")},
        {SV("<code>\\[x\\]</code>"), SV("<code>[x]</code>"), SV("<code>\\[x\\]</code>")},
        {SV("`<b>bold</b>`"), SV("<tt><b>bold</b></tt>"), SV("`<b>bold</b>`")},
        {SV("[a\\]b\\|c \\! \\` | target]"), SV("<a href=\"target\">a]b|c \\! `</a>"), SV("[a\\]b\\|c \\\\! \\`](target)")},
        {SV("C:\\notes \\! \\"), SV("C:\\notes \\! \\"), SV("C:\\\\notes \\\\! \\\\" )},
        {SV("<tt>a`b``c</tt>"), SV("<tt>a<tt>b</tt>`c</tt>"), SV("```a`b``c```")},
        {SV("<tt>\\`edge\\`</tt>"), SV("<tt>`edge`</tt>"), SV("`` `edge` ``")},
        {SV("<tt> padded </tt>"), SV("<tt> padded </tt>"), SV("`  padded  `")},
        {SV("<tt>   </tt>"), SV("<tt>   </tt>"), SV("`   `")},
        {SV("<tt>C:\\notes \\!</tt>"), SV("<tt>C:\\notes \\!</tt>"), SV("`C:\\notes \\!`")},
    };
    for(size_t i=0; i<arrlen(cases); i++){
        for(size_t prefix=0; prefix<33; prefix++){
            MStringBuilder source = {.allocator=MALLOCATOR};
            msb_write_nchar(&source, 'a', prefix);
            msb_write_char(&source, ' ');
            msb_write_str(&source, cases[i].source.text, cases[i].source.length);
            msb_write_char(&source, '\n');
            for(int md=0; md<2; md++){
                LongString output={0};
                int e = run_the_dndc(md ? OUTPUT_MD : OUTPUT_HTML, DNDC_ALLOW_BAD_LINKS | DNDC_SUPPRESS_WARNINGS,
                    SV(""), msb_borrow_sv(&source), SV(""), &output, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
                TestExpectFalse(e);
                if(!e){
                    StringView expected = md ? cases[i].md : cases[i].html;
                    TestExpectTrue(strstr(output.text, expected.text) != NULL);
                }
                dndc_free_string(output);
            }
            msb_destroy(&source);
        }
    }
    TESTEND();
}
TestFunction(TestInlineEscapes){
    TESTBEGIN();
    struct {StringView source, expected;} cases[] = {
        {SV("std\\::vector \\[literal\\] a\\|b \\\\ C:\\notes \\\n"),
         SV("std::vector [literal] a|b \\ C:\\notes \\\n")},
        {SV("[a\\]b\\|c | target]\nTarget::h\n"), SV("<a href=\"#target\">a]b|c</a>")},
        {SV("::table\n  Name | Value\n  [Go | target] | a\\|b\n  [target] [target] | [x\\]y | target]\nTarget::h\n"),
         SV("<td>a|b\n</td>")},
        {SV("Escaped\\::heading::md\n  body\n"), SV("Escaped::heading</h2>")},
        {SV("Even\\\\::md\n  body\n"), SV("Even\\</h2>")},
        {SV("Slash\\ ::md\n  body\n"), SV("Slash\\</h2>")},
        {SV("Odd\\\\\\::literal\n"), SV("Odd\\::literal")},
        {SV("First\\::literal then second\\::literal::md\n  body\n"), SV("First::literal then second::literal</h2>")},
        {SV("::pre\n  \\[x\\] std\\::vector \\\\\n"), SV("\\[x\\] std\\::vector \\\\")},
        {SV("::raw\n  \\[x\\] \\\\\n"), SV("\\[x\\] \\\\")},
        {SV("::js\n  node.parent.parse('std\\\\::vector');\n"), SV("std::vector")},
        {SV("A\\[B\\]::title\n::toc\nX\\[Y\\]::h\n"), SV("<title>A[B]</title>")},
        {SV("::toc\nX\\[Y\\]::h\n"), SV("X[Y]</a>")},
        {SV("::css\n  .x { content: '\\[x\\]'; }\n::script\n  const x = /\\[x\\]/;\n"), SV("const x = /\\[x\\]/;")},
        {SV("::table\n  A | B\n  \\[literal\\] | one\\\\|two\n"), SV("<td>one\\\n</td>")},
    };
    for(size_t i=0; i<arrlen(cases); i++){
        LongString html={0}, formatted={0}, again={0}, html2={0};
        int e = run_the_dndc(OUTPUT_HTML, 0, SV(""), cases[i].source, SV(""), &html, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
        TestExpectFalse(e);
        if(!e) TestExpectTrue(strstr(html.text, cases[i].expected.text) != NULL);
        e = dndc_format(cases[i].source, &formatted, NULL, NULL);
        TestExpectFalse(e);
        if(!e){
            e = dndc_format(LS_to_SV(formatted), &again, NULL, NULL);
            TestExpectFalse(e);
            if(!e) TestExpectEquals2(LS_equals, formatted, again);
            e = run_the_dndc(OUTPUT_HTML, 0, SV(""), LS_to_SV(formatted), SV(""), &html2, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
            TestExpectFalse(e);
            if(!e) TestExpectEquals2(LS_equals, html, html2);
        }
        dndc_free_string(html); dndc_free_string(formatted);
        dndc_free_string(again); dndc_free_string(html2);
    }
    // Exercise both sides of every SIMD boundary and backslash parity.
    for(size_t pad=0; pad<34; pad++){
        for(size_t slashes=1; slashes<=4; slashes++){
            MStringBuilder source={.allocator=MALLOCATOR}, expected={.allocator=MALLOCATOR};
            msb_write_nchar(&source, 'a', pad);
            msb_write_nchar(&expected, 'a', pad);
            msb_write_nchar(&source, '\\', slashes);
            msb_write_nchar(&expected, '\\', slashes/2);
            msb_write_literal(&source, "::md\n");
            if(slashes%2) msb_write_literal(&expected, "::md");
            else msb_write_literal(&expected, "</h2>");
            msb_write_char(&expected, 0);
            LongString html={0};
            int e = run_the_dndc(OUTPUT_HTML, DNDC_FRAGMENT_ONLY, SV(""), msb_borrow_sv(&source), SV(""), &html, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
            TestExpectFalse(e);
            if(!e) TestExpectTrue(strstr(html.text, expected.data) != NULL);
            dndc_free_string(html); msb_destroy(&source); msb_destroy(&expected);
        }
    }
    LongString md={0};
    int e = run_the_dndc(OUTPUT_MD, 0, SV(""), SV("\\[literal\\] a\\|b \\\\\n"), SV(""), &md, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
    TestExpectFalse(e);
    if(!e) TestExpectTrue(strstr(md.text, "\\[literal\\] a\\|b \\\\") != NULL);
    dndc_free_string(md);
    // Both editor encodings must agree with the parser on escaped delimiters.
    StringView syntax = SV("std\\::vector Heading::md");
    const char* colon = find_double_colon(syntax.text, syntax.length);
    TestExpectTrue(colon == syntax.text+20);
    StringViewUtf16 syntax16 = SV16("std\\::vector Heading::md");
    const uint16_t* colon16 = find_double_colon_utf16(syntax16.text, syntax16.length);
    TestExpectTrue(colon16 == syntax16.text+20);
    TESTEND();
}

TestFunction(TestMaliciousLinks){
    TESTBEGIN();
    struct test_case {
        StringView source;
    };
    uint64_t flags = 0
        | DNDC_ALLOW_BAD_LINKS
        | DNDC_SUPPRESS_WARNINGS
        | DNDC_FRAGMENT_ONLY
        ;
    struct test_case testcases[] = {
        {SV("[hello]\n"
            "::links\n"
            "  hello = \"><script>alert(\"pwned\")</script><a href=\""),},
    };

    for(size_t i = 0; i < arrlen(testcases); i++){
        LongString output = {0};
        int e = run_the_dndc(OUTPUT_HTML, flags, SV(""), testcases[i].source, SV(""), &output, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
        TestAssertEquals(e, DNDC_ERROR_LINK);
    }
    TESTEND();
}

struct TestToken {
    int type, line, col;
    StringViewUtf16 msg;
};

struct test_utf16_data {
    struct TestStats* ts;
    size_t idx;
};

static const struct TestToken tokens[] = {
    [ 0] = {DNDC_SYNTAX_HEADER,              0,  0, SV16INIT("This is a node")},
    [ 1] = {DNDC_SYNTAX_DOUBLE_COLON,        0, 14, SV16INIT("::")},
    [ 2] = {DNDC_SYNTAX_NODE_TYPE,           0, 16, SV16INIT("md")},
    [ 3] = {DNDC_SYNTAX_ATTRIBUTE,           0, 19, SV16INIT("@hello")},
    [ 4] = {DNDC_SYNTAX_DIRECTIVE,           0, 26, SV16INIT("#id")},
    [ 5] = {DNDC_SYNTAX_ATTRIBUTE_ARGUMENT,  0, 30, SV16INIT("hi")},
    [ 6] = {DNDC_SYNTAX_CLASS,               0, 34, SV16INIT(".a")},
    [ 7] = {DNDC_SYNTAX_CLASS,               0, 37, SV16INIT(".b")},
    [ 8] = {DNDC_SYNTAX_HEADER,              1,  2, SV16INIT("This is a table")},
    [ 9] = {DNDC_SYNTAX_DOUBLE_COLON,        1, 17, SV16INIT("::")},
    [10] = {DNDC_SYNTAX_NODE_TYPE,           1, 19, SV16INIT("table")},
    [11] = {DNDC_SYNTAX_ATTRIBUTE,           1, 25, SV16INIT("@ok")},
    [12] = {DNDC_SYNTAX_ATTRIBUTE_ARGUMENT,  1, 29, SV16INIT("((1))")},
    [13] = {DNDC_SYNTAX_DOUBLE_COLON,        4,  0, SV16INIT("::")},
    [14] = {DNDC_SYNTAX_NODE_TYPE,           4,  2, SV16INIT("import")},
    [15] = {DNDC_SYNTAX_DOUBLE_COLON,        6,  0, SV16INIT("::")},
    [16] = {DNDC_SYNTAX_NODE_TYPE,           6,  2, SV16INIT("css")},
    [17] = {DNDC_SYNTAX_DIRECTIVE,           6,  6, SV16INIT("#import")},
    [18] = {DNDC_SYNTAX_DOUBLE_COLON,        8,  0, SV16INIT("::")},
    [19] = {DNDC_SYNTAX_NODE_TYPE,           8,  2, SV16INIT("raw")},
    [20] = {DNDC_SYNTAX_RAW_STRING,          9,  2, SV16INIT("<div>Spooky!</div>")},
    [21] = {DNDC_SYNTAX_DOUBLE_COLON,       10,  0, SV16INIT("::")},
    [22] = {DNDC_SYNTAX_NODE_TYPE,          10,  2, SV16INIT("js")},
    [23] = {DNDC_SYNTAX_JS_KEYWORD,         11,  2, SV16INIT("for")},
    [24] = {DNDC_SYNTAX_JS_VAR,             11,  6, SV16INIT("let")},
    [25] = {DNDC_SYNTAX_JS_IDENTIFIER,      11, 10, SV16INIT("n")},
    [26] = {DNDC_SYNTAX_JS_IDENTIFIER,      11, 12, SV16INIT("of")},
    [27] = {DNDC_SYNTAX_JS_BUILTIN,         11, 15, SV16INIT("ctx")},
    [28] = {DNDC_SYNTAX_JS_IDENTIFIER,      11, 19, SV16INIT("select_nodes")},
    [29] = {DNDC_SYNTAX_JS_BRACE,           11, 32, SV16INIT("{")},
    [30] = {DNDC_SYNTAX_JS_IDENTIFIER,      11, 33, SV16INIT("type")},
    [31] = {DNDC_SYNTAX_JS_BUILTIN,         11, 38, SV16INIT("NodeType")},
    [32] = {DNDC_SYNTAX_JS_NODETYPE,        11, 47, SV16INIT("DIV")},
    [33] = {DNDC_SYNTAX_JS_IDENTIFIER,      11, 52, SV16INIT("classes")},
    [34] = {DNDC_SYNTAX_JS_STRING,          11, 61, SV16INIT("'hi'")},
    [35] = {DNDC_SYNTAX_JS_BRACE,           11, 65, SV16INIT("}")},
    [36] = {DNDC_SYNTAX_JS_BRACE,           11, 68, SV16INIT("{")},
    [37] = {DNDC_SYNTAX_JS_BUILTIN,         12,  4, SV16INIT("console")},
    [38] = {DNDC_SYNTAX_JS_IDENTIFIER,      12, 12, SV16INIT("log")},
    [39] = {DNDC_SYNTAX_JS_STRING,          12, 16, SV16INIT("`hi ${n}\\n`")},
    [40] = {DNDC_SYNTAX_JS_KEYWORD,         13,  4, SV16INIT("if")},
    [41] = {DNDC_SYNTAX_JS_STRING,          13,  7, SV16INIT("'foo bar'")},
    [42] = {DNDC_SYNTAX_JS_IDENTIFIER,      13, 17, SV16INIT("matches")},
    [43] = {DNDC_SYNTAX_JS_REGEX,           13, 25, SV16INIT("/foo\\sbar/g")},
    [44] = {DNDC_SYNTAX_JS_IDENTIFIER,      13, 38, SV16INIT("length")},
    [45] = {DNDC_SYNTAX_JS_KEYWORD,         14,  4, SV16INIT("for")},
    [46] = {DNDC_SYNTAX_JS_VAR,             14,  8, SV16INIT("let")},
    [47] = {DNDC_SYNTAX_JS_IDENTIFIER,      14, 12, SV16INIT("i")},
    [48] = {DNDC_SYNTAX_JS_NUMBER,          14, 16, SV16INIT("0")},
    [49] = {DNDC_SYNTAX_JS_IDENTIFIER,      14, 19, SV16INIT("i")},
    [50] = {DNDC_SYNTAX_JS_NUMBER,          14, 23, SV16INIT("10")},
    [51] = {DNDC_SYNTAX_JS_IDENTIFIER,      14, 27, SV16INIT("i")},
    [52] = {DNDC_SYNTAX_JS_BUILTIN,         14, 32, SV16INIT("console")},
    [53] = {DNDC_SYNTAX_JS_IDENTIFIER,      14, 40, SV16INIT("log")},
    [54] = {DNDC_SYNTAX_JS_IDENTIFIER,      14, 44, SV16INIT("i")},
    [55] = {DNDC_SYNTAX_JS_VAR,             15,  4, SV16INIT("let")},
    [56] = {DNDC_SYNTAX_JS_IDENTIFIER,      15,  8, SV16INIT("x")},
    [57] = {DNDC_SYNTAX_JS_NUMBER,          15, 13, SV16INIT("1")},
    [58] = {DNDC_SYNTAX_JS_VAR,             16,  4, SV16INIT("let")},
    [59] = {DNDC_SYNTAX_JS_IDENTIFIER,      16,  8, SV16INIT("m")},
    [60] = {DNDC_SYNTAX_JS_KEYWORD,         16, 12, SV16INIT("new")},
    [61] = {DNDC_SYNTAX_JS_IDENTIFIER,      16, 16, SV16INIT("Map")},
    [62] = {DNDC_SYNTAX_JS_COMMENT,         18,  4, SV16INIT("/* This is a ")},
    [63] = {DNDC_SYNTAX_JS_COMMENT,         19,  5, SV16INIT("* block")},
    [64] = {DNDC_SYNTAX_JS_COMMENT,         20,  5, SV16INIT("* comment */")},
    [65] = {DNDC_SYNTAX_JS_COMMENT,         21,  4, SV16INIT("// this is a line comment")},
    [66] = {DNDC_SYNTAX_JS_BRACE,           22,  2, SV16INIT("}")},
    [67] = {DNDC_SYNTAX_JS_KEYWORD,         23,  2, SV16INIT("for")},
    [68] = {DNDC_SYNTAX_JS_VAR,             23,  6, SV16INIT("let")},
    [69] = {DNDC_SYNTAX_JS_IDENTIFIER,      23, 10, SV16INIT("i")},
    [70] = {DNDC_SYNTAX_JS_NUMBER,          23, 14, SV16INIT("0")},
    [71] = {DNDC_SYNTAX_JS_IDENTIFIER,      23, 17, SV16INIT("i")},
    [72] = {DNDC_SYNTAX_JS_NUMBER,          23, 21, SV16INIT("10")},
    [73] = {DNDC_SYNTAX_JS_IDENTIFIER,      23, 27, SV16INIT("i")},
    [74] = {DNDC_SYNTAX_JS_BRACE,           23, 29, SV16INIT("{")},
    [75] = {DNDC_SYNTAX_JS_VAR,             24,  5, SV16INIT("const")},
    [76] = {DNDC_SYNTAX_JS_IDENTIFIER,      24, 11, SV16INIT("x")},
    [77] = {DNDC_SYNTAX_JS_BRACE,           24, 15, SV16INIT("{")},
    [78] = {DNDC_SYNTAX_JS_IDENTIFIER,      24, 16, SV16INIT("a")},
    [79] = {DNDC_SYNTAX_JS_NUMBER,          24, 18, SV16INIT("1")},
    [80] = {DNDC_SYNTAX_JS_STRING,          24, 21, SV16INIT("'b'")},
    [81] = {DNDC_SYNTAX_JS_NUMBER,          24, 26, SV16INIT("1")},
    [82] = {DNDC_SYNTAX_JS_NUMBER,          24, 28, SV16INIT("2")},
    [83] = {DNDC_SYNTAX_JS_NUMBER,          24, 30, SV16INIT("3")},
    [84] = {DNDC_SYNTAX_JS_BRACE,           24, 32, SV16INIT("}")},
    [85] = {DNDC_SYNTAX_JS_IDENTIFIER,      25,  7, SV16INIT("x")},
    [86] = {DNDC_SYNTAX_JS_STRING,          25,  9, SV16INIT("'a'")},
    [87] = {DNDC_SYNTAX_JS_BRACE,           26,  2, SV16INIT("}")},
};

void
test_syntax_func(void* ud_, int type, int line, int col, const unsigned short* begin, size_t length){
    struct test_utf16_data* ud = ud_;
    struct TestStats* ts = ud->ts;
    struct TestStats TEST_stats = *ts;
    if(ud->idx >= arrlen(tokens)){
        ts->failures++;
        return;
    }
    struct TestToken token = tokens[ud->idx++];
    TestExpectEquals(token.type, type);
    int fail1 = token.type != type;
    TestExpectEquals(token.line, line);
    int fail2 = token.line != line;
    TestExpectEquals(token.col, col);
    int fail3 = token.col != col;
    TestExpectEquals(token.msg.length, length);
    int fail4 = token.msg.length != length;
    StringViewUtf16 msg = {.text=begin, .length=length};
    int equals = SV_utf16_equals(token.msg, msg);
    TestExpectTrue(equals);
    int fail5 = !equals;
    if(fail1 || fail2 || fail3 || fail4 || fail5){
        TestPrintf("Failed for token: %d:%d\n", token.line, token.col);
        fprintf(stderr, "[%zu] = {%d,%d,%d, SV16(\"", ud->idx++, type, line, col);
        for(size_t i = 0; i < length; i++){
            fputc((char)begin[i], stderr);
        }
        fprintf(stderr, "\")},\n");
        fprintf(stderr, "vs {%d,%d,%d, SV16(\"", token.type, token.line, token.col);
        for(size_t i = 0; i < token.msg.length; i++){
            fputc((char)token.msg.text[i], stderr);
        }
        fprintf(stderr, "\")},\n");
    }
    *ts = TEST_stats;
#if 1
    // ts->failures++;
#endif
}


TestFunction(TestUtf16Syntax){
    TESTBEGIN();

    StringViewUtf16 source = SV16(
            "This is a node::md @hello #id(hi) .a .b\n"
            "  This is a table::table @ok(((1)))\n"
            "  a | b\n"
            "  1 | 2\n"
            "::import\n"
            "  somefile.dnd\n"
            "::css #import\n"
            "  somecss.css\n"
            "::raw\n"
            "  <div>Spooky!</div>\n"
            "::js\n"
            "  for(let n of ctx.select_nodes({type:NodeType.DIV, classes:['hi'})){\n"
            "    console.log(`hi ${n}\\n`);\n"
            "    if('foo bar'.matches(/foo\\sbar/g).length);\n"
            "    for(let i = 0; i < 10; i++) console.log(i);\n"
            "    let x = [1];\n"
            "    let m = new Map();\n"
            "\n"
            "    /* This is a \n"
            "     * block\n"
            "     * comment */\n"
            "    // this is a line comment\n"
            "  }\n"
            "  for(let i = 0; i < 10; --i){\n"
            "     const x = {a:1, 'b':[1,2,3]};\n"
            "     ++x['a'];\n"
            "  }\n"
            );
    struct test_utf16_data ud = {&TEST_stats, 0};
    dndc_analyze_syntax_utf16(source, test_syntax_func, &ud);
    TestExpectEquals(ud.idx, arrlen(tokens));
    TESTEND();
}

int
post_js_ast_func(void* user_data, DndcContext*ctx){
    struct TestStats* ts = user_data;
    struct TestStats TEST_stats = *ts;
    int n_md = 0;
    for(size_t i = 0; i < ctx->nodes.count; i++){
        Node* node = &ctx->nodes.data[i];
        if(node->type == NODE_MD){
            n_md++;
            TestExpectEquals2(endswith, node->header, SV("12345"));
            TestExpectTrue(node->flags & NODEFLAG_NOID);
            TestExpectTrue(node->flags & NODEFLAG_HIDE);
            TestExpectTrue(node->flags & NODEFLAG_NOINLINE);
            TestExpectTrue(node->attributes);
            if(node->attributes){
                TestExpectEquals(node->attributes->count, 1);
                if(node->attributes->count == 1){
                    StringView2* attr = AttrTable_items(node->attributes);
                    TestExpectEquals2(SV_equals, attr->key, SV("1"));
                    TestExpectEquals2(SV_equals, attr->value, SV("1"));
                }
            }
            TestExpectTrue(node->classes);
            if(node->classes){
                TestExpectEquals(node->classes->count, 1);
                RARRAY_FOR_EACH(StringView, cls, node->classes){
                    TestExpectEquals2(SV_equals, *cls, SV("hello"));
                }
            }
        }
        if(node->type == NODE_KEYVALUE){
            TestExpectEquals(node_children_count(node), 1);
        }
        if(node->type == NODE_STRING && NodeHandle_eq(node->parent, ctx->root_handle)){
            TestExpectEquals2(SV_equals, node->header, SV("hi"));
        }
    }
    TestExpectEquals(n_md, 4);

    *ts = TEST_stats;
    return 0;
}

TestFunction(TestJs){
    TESTBEGIN();
    StringView input = SV(""
            "Hello World::md\n"
            "  This is something special, ain't it\n"
            "::js\n"
            "  const md = ctx.select_nodes({type:NodeType.MD});\n"
            "  for(let m of md){\n"
            "    m.header += '12345';\n"
            "    m.hide = true;\n"
            "    m.id = 'hello';\n"
            "    m.id = 'world';\n"
            "    m.noid = true;\n"
            "    m.noinline = true;\n"
            "    if(m.noinline){\n"
            "        m.attributes.set('1', '1');\n"
            "        m.attributes.set('1', '1');\n"
            "        m.attributes.get('2');\n"
            "        m.classes.add('hello');\n"
            "    }\n"
            "    if(!m.has_class('hello')) m.err('oh noes');\n"
            "    m.clone();\n"
            "  }\n"
            "  const kv = ctx.root.make_child(NodeType.KEYVALUE);\n"
            "  kv.set('a', 'b');\n"
            "  kv.set('a', 'b');\n"
            "  if(kv.get('a') != 'b') kv.err();\n"
            "  ctx.root.add_child(ctx.make_string('hi'));\n"
            "  ctx.root.insert_child(0, ctx.make_string('hello'));\n"
            "  ctx.root.replace_child(ctx.root.children[0], ctx.make_string('hi'));\n"
            "  const d = ctx.root.make_child(NodeType.DIV, {header:""+ctx.root+ctx+ctx.base+ctx.nodes});\n"
            "  try {\n"
            "    ctx.root.err('lmao');\n"
            "  }catch(e){"
            "  }\n"
            "");
    uint64_t flags = 0;
    DndcLongString output;
    int e = run_the_dndc(OUTPUT_HTML, flags, SV(""),input, SV(""), &output, NULL, NULL, dndc_stderr_log_func, NULL, NULL, NULL, post_js_ast_func, &TEST_stats, NULL, LS(""));
    TestAssertFalse(e);
    dndc_free_string(output);
    TESTEND();
}

TestFunction(TestFileCache){
    TESTBEGIN();
    RecordingAllocator ra = {0};
    Allocator allocator = {
        ._data = &ra,
        .type = ALLOCATOR_RECORDED,
    };
    FileCache cache = {
        .allocator = allocator,
        .scratch = allocator,
    };
    StringView input = SV(
            "::img\n"
            "  Makefile\n"
            );
    uint64_t flags = 0;
    DndcLongString output;
    int e = run_the_dndc(OUTPUT_HTML, flags, SV(""), input, SV(""), &output, &cache, NULL, dndc_stderr_log_func, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
    TestExpectEquals(FileCache_has_file(&cache, SV("Makefile")), 1);
    TestExpectEquals(FileCache_n_paths(&cache), 1);
    int removed = FileCache_maybe_remove(&cache, SV("Makefile"));
    TestExpectEquals(removed, 1);
    TestExpectEquals(FileCache_has_file(&cache, SV("Makefile")), 0);
    TestExpectEquals(FileCache_n_paths(&cache), 0);
    FileCache_clear(&cache);
    for(size_t i = 0; i < ra.count; i++){
        TestExpectEquals((void*)ra.allocations[i], NULL);
        TestExpectEquals(ra.allocation_sizes[i], 0);
    }
    TestAssertFalse(e);
    dndc_free_string(output);
    recording_cleanup(&ra);
    TESTEND();
}

TestFunction(TestExpand){
    TESTBEGIN();
    StringView input = SV(
            "Hello::md #id(3)\n"
            "  world\n"
            "* It is good to see you\n"
            "* This is a document\n"
            "::js\n"
            "  let div = ctx.root.make_child(NodeType.DIV)\n"
            "  div.id = 'div';\n"
            "::script #noinline\n"
            "  somescript.js\n"
            );
    LongString expected = LS(
            "Hello::md #id(3)\n"
            "  world\n"
            "\n"
            "* It is good to see you\n"
            "* This is a document\n"
            "::script #noinline\n"
            "  somescript.js\n"
            "::div #id(div)\n"
            );
    LongString output;
    uint64_t flags = 0;
    int e = run_the_dndc(OUTPUT_EXPAND, flags, SV(""), input, SV(""), &output, NULL, NULL, dndc_stderr_log_func, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
    TestAssertFalse(e);
    TestExpectEquals2(LS_equals, expected, output);
    dndc_free_string(output);
    TESTEND();
}

TestFunction(TestMd){
    TESTBEGIN();
    if(1){
        StringView input = SV(
                "Go to campaign:\n"
                "* Hello\n"
                "* World\n"
                "\n"
                "<table>Hello</table>\n"
                "  <b>whoa it's a bee</b>\n"
                "\n"
                );
        LongString expected = LS(
                "<!-- This md file was generated from a dnd file. -->\n"
                "\n"
                "Go to campaign:\n"
                "\n"
                "\n"
                "* Hello\n"
                "* World\n"
                "\n"
                "\n"
                "&lt;table&gt;Hello&lt;/table&gt;\n"
                "**whoa it's a bee**\n"
                );
        LongString output;
        uint64_t flags = DNDC_FRAGMENT_ONLY;
        int e = run_the_dndc(OUTPUT_MD, flags, SV(""), input, SV(""), &output, NULL, NULL, dndc_stderr_log_func, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
        TestAssertFalse(e);
        TestExpectEquals2(LS_equals, expected, output);
        dndc_free_string(output);
        if(1){

            input = SV(
                    "::js\n"
                    "  let s = 'Go to campaign:\\n* Hello\\n* World\\n<table>Hello</table>\\n  <b>whoa it\\'s a bee</b>\\n';\n"
                    "  node.parent.parse(s)\n"
                    // This was for debugging the order of the nodes
                    // "  function ltree(n, pref){\n"
                    // "       console.log(pref, n); \n"
                    // "       for(let child of n.children) \n"
                    // "           ltree(child, pref+ '  '); \n"
                    // "  }\n"
                    // " ltree(node.parent);\n"
                    );
            e = run_the_dndc(OUTPUT_MD, flags, SV(""), input, SV(""), &output, NULL, NULL, dndc_stderr_log_func, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
            TestAssertFalse(e);
            TestExpectEquals2(LS_equals, expected, output);
            dndc_free_string(output);
        }
    }
    if(1){
        StringView input = SV(
                "::pre\n"
                "  <table>Table!</table>\n"
                "  <b>whoa it's a bee</b>\n"
                );
        LongString expected = LS(
                "<!-- This md file was generated from a dnd file. -->\n"
                "```\n"
                "<table>Table!</table>\n"
                "<b>whoa it's a bee</b>\n"
                "```\n"
                );
        LongString output;
        uint64_t flags = DNDC_FRAGMENT_ONLY;
        int e = run_the_dndc(OUTPUT_MD, flags, SV(""), input, SV(""), &output, NULL, NULL, dndc_stderr_log_func, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
        TestAssertFalse(e);
        TestExpectEquals2(LS_equals, expected, output);
        dndc_free_string(output);
    }
    TESTEND();
}
TestFunction(TestShebang){
    TESTBEGIN();
    StringView source = SV(
        "#!/usr/bin/env dndc\n"
        "hello\n"
        "#! this is also ignored\n"
        "  #! this ignored as well\n"
        "::div\n"
        "  in div\n"
        "  #! ignored\n"
        "#! ignored, but ends div\n"
        "  #! ignored\n"
        "  not ignored\n"
        "#! ignored\n"
    );
    if(1){
        LongString expected = LS(
            "<p>\n"
            "hello\n"
            "</p>\n"
            "<div>\n"
            "in div\n"
            "</div>\n"
            "<p>\n"
            "not ignored\n"
            "</p>\n"
        );
        uint64_t flags = DNDC_FLAGS_NONE
            | DNDC_SUPPRESS_WARNINGS
            | DNDC_DONT_PRINT_ERRORS
            | DNDC_DISALLOW_ATTRIBUTE_DIRECTIVE_OVERLAP
            | DNDC_FRAGMENT_ONLY
            ;
        LongString output = {0};
        int e = run_the_dndc(OUTPUT_HTML, flags, SV(""), source, SV(""), &output, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
        TestExpectFalse(e);
        TestExpectEquals2(LS_equals, output, expected);
        dndc_free_string(output);
    }
    if(1){
        StringView ssource = SV(
            "hello\n"
        );
        LongString expected = LS(
            "hello\n\n" // extra newline
        );
        uint64_t flags = DNDC_FLAGS_NONE
            | DNDC_SUPPRESS_WARNINGS
            | DNDC_DONT_PRINT_ERRORS
            | DNDC_DISALLOW_ATTRIBUTE_DIRECTIVE_OVERLAP
            ;
        LongString output = {0};
        int e = run_the_dndc(OUTPUT_EXPAND, flags, SV(""), ssource, SV(""), &output, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
        TestExpectFalse(e);
        TestExpectEquals2(LS_equals, output, expected);
        dndc_free_string(output);
    }
    if(1){
        StringView ssource = SV(
            "::div\n"
            "  in div\n"
            "  #! ignored\n"
        );
        LongString expected = LS(
            "::div\n"
            "  in div\n"
            "  #! ignored\n"
        );
        uint64_t flags = DNDC_FLAGS_NONE
            | DNDC_SUPPRESS_WARNINGS
            | DNDC_DONT_PRINT_ERRORS
            | DNDC_DISALLOW_ATTRIBUTE_DIRECTIVE_OVERLAP
            ;
        LongString output = {0};
        int e = run_the_dndc(OUTPUT_EXPAND, flags, SV(""), ssource, SV(""), &output, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
        TestExpectFalse(e);
        TestExpectEquals2(LS_equals, output, expected);
        dndc_free_string(output);
    }
    if(1){
        LongString expected = LS(
            "#!/usr/bin/env dndc\n"
            "hello\n"
            "\n"
            "#! this is also ignored\n"
            "#! this ignored as well\n"
            "::div\n"
            "  in div\n"
            "  #! ignored\n"
            "#! ignored, but ends div\n"
            "#! ignored\n"
            "not ignored\n"
            "\n"
            "#! ignored\n"
        );
        uint64_t flags = DNDC_FLAGS_NONE
            | DNDC_SUPPRESS_WARNINGS
            | DNDC_DONT_PRINT_ERRORS
            | DNDC_DISALLOW_ATTRIBUTE_DIRECTIVE_OVERLAP
            ;
        LongString output = {0};
        int e = run_the_dndc(OUTPUT_EXPAND, flags, SV(""), source, SV(""), &output, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
        TestExpectFalse(e);
        TestExpectEquals2(LS_equals, output, expected);
        dndc_free_string(output);
    }
    if(1){
        LongString expected = LS(
            "#!/usr/bin/env dndc\n"
            "hello\n"
            "\n"
            "#! this is also ignored\n"
            "#! this ignored as well\n"
            "::div\n"
            "  in div\n"
            "  #! ignored\n"
            "#! ignored, but ends div\n"
            "#! ignored\n"
            "not ignored\n"
            "\n"
            "#! ignored\n"
        );
        uint64_t flags = DNDC_FLAGS_NONE
            | DNDC_SUPPRESS_WARNINGS
            | DNDC_DONT_PRINT_ERRORS
            | DNDC_DISALLOW_ATTRIBUTE_DIRECTIVE_OVERLAP
            ;
        LongString output = {0};
        int e = run_the_dndc(OUTPUT_REFORMAT, flags, SV(""), source, SV(""), &output, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
        TestExpectFalse(e);
        TestExpectEquals2(LS_equals, output, expected);
        dndc_free_string(output);
    }
    if(1){
        LongString expected = LS(
            "<!-- This md file was generated from a dnd file. -->\n"
            "\n"
            "hello\n"
            "\n"
            "<div>\n"
            "in div\n"
            "</div>\n"
            "\n"
            "\n"
            "not ignored\n"
        );
        uint64_t flags = DNDC_FLAGS_NONE
            | DNDC_SUPPRESS_WARNINGS
            | DNDC_DONT_PRINT_ERRORS
            | DNDC_DISALLOW_ATTRIBUTE_DIRECTIVE_OVERLAP
            ;
        LongString output = {0};
        int e = run_the_dndc(OUTPUT_MD, flags, SV(""), source, SV(""), &output, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, LS(""));
        TestExpectFalse(e);
        TestExpectEquals2(LS_equals, output, expected);
        dndc_free_string(output);
    }
    TESTEND();
}
