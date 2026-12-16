// test_json.cpp: the --format json records (src/record.hpp) and a check that
// the text document is unchanged. Fixtures are made up, in tests/fixtures/:
// <name>.info.json and <name>.en.json3 shaped like yt-dlp's output, and
// <name>.txt, the text document the pre-JSON code produced from them.
#include "doctest.h"

#include "../src/cli.hpp"
#include "../src/doc.hpp"
#include "../src/record.hpp"
#include "../src/transcript.hpp"

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <limits>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using core::json;
using rjson = record::json;  // insertion-ordered; what the records are built from

namespace {

// The fixture directory, so the tests pass from any working directory:
//   1. $KIROKU_FIXTURE_DIR at run time, if set;
//   2. KIROKU_FIXTURE_DIR, an absolute path the Makefile and CMake build in;
//   3. next to this source file, as a last resort for a bare compile (only
//      right when __FILE__ is absolute or the tests run from the repo root).
std::filesystem::path fixture_dir() {
    if (const char* env = std::getenv("KIROKU_FIXTURE_DIR"); env && *env)
        return env;
#if defined(KIROKU_FIXTURE_DIR)
    return KIROKU_FIXTURE_DIR;
#else
    return std::filesystem::path(__FILE__).parent_path() / "fixtures";
#endif
}

std::filesystem::path fixture(const std::string& name) { return fixture_dir() / name; }

std::string read_file(const std::string& name) {
    std::ifstream f(fixture(name), std::ios::binary);
    REQUIRE(f);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

json read_json(const std::string& name) { return json::parse(read_file(name)); }

struct Built {
    std::string document;
    rjson       video;
};

// The same steps process_video in src/kiroku.cpp takes once yt-dlp has
// written <id>.info.json and (maybe) <id>.<lang>.json3.
Built build(const std::string& name, bool with_subs) {
    const json info = read_json(name + ".info.json");
    doc::VideoMeta meta = doc::parse_info_json(info);
    const std::string id = meta.id;
    const doc::VideoMeta parsed = meta;
    if (meta.title.empty()) meta.title = id;
    std::vector<transcript::Cue> cues;
    std::string text, lang;
    if (with_subs) {
        const std::string subs_name = id + ".en.json3";
        cues = transcript::parse_json3_cues(read_json(name + ".en.json3"));
        text = transcript::render_transcript(cues, meta.chapters);
        lang = record::lang_from_subs_filename(subs_name, id);
    }
    return {doc::compose_document(meta, text),
            record::video_json(id, parsed, cues, lang, record::is_auto_generated(info, lang))};
}

std::vector<std::string> lines(const std::string& s) {
    std::vector<std::string> out;
    std::istringstream ss(s);
    std::string l;
    while (std::getline(ss, l)) out.push_back(l);
    return out;
}

}  // namespace

TEST_CASE("text output unchanged: documents match the pre-JSON goldens byte for byte") {
    CHECK(build("basic", true).document == read_file("basic.txt"));
    CHECK(build("unicode", true).document == read_file("unicode.txt"));
    CHECK(build("sparse", false).document == read_file("sparse.txt"));
}

TEST_CASE("parse_json3_cues: end times from duration, next start, or a dropped duplicate") {
    auto cues = transcript::parse_json3_cues(read_json("basic.en.json3"));
    REQUIRE(cues.size() == 4);
    CHECK(cues[0].end_s == doctest::Approx(1.5));
    // "Today we build a compiler." repeats at 3.5s for 1s: the duplicate is
    // dropped and stretches the first cue to 4.5s.
    CHECK(cues[1].start_s == doctest::Approx(1.5));
    CHECK(cues[1].end_s == doctest::Approx(4.5));
    CHECK(cues[2].end_s == doctest::Approx(8.5));
    // Last cue has no dDurationMs and nothing after it.
    CHECK(cues[3].end_s == doctest::Approx(9.0));

    json no_dur = json::parse(R"({"events":[{"tStartMs":1000,"segs":[{"utf8":"a"}]},
                                           {"tStartMs":2500,"segs":[{"utf8":"b"}]}]})");
    auto c2 = transcript::parse_json3_cues(no_dur);
    REQUIRE(c2.size() == 2);
    CHECK(c2[0].end_s == doctest::Approx(2.5));
    CHECK(c2[1].end_s == doctest::Approx(2.5));
}

TEST_CASE("single video: ok record has every documented field") {
    const Built b = build("basic", true);
    const rjson r = record::ok_record(b.video, false, "downloaded/Building a Tiny Compiler.txt",
                                     "", {});
    CHECK(r["schema_version"] == record::SCHEMA_VERSION);
    CHECK(r["status"] == "ok");
    CHECK(r["id"] == "AbCdEfGhIjK");
    CHECK(r["url"] == "https://www.youtube.com/watch?v=AbCdEfGhIjK");
    CHECK(r["title"] == "Building a Tiny Compiler");
    CHECK(r["channel"] == "Made Up Channel");
    CHECK(r["upload_date"] == "2026-08-05");
    CHECK(r["duration"] == 754);
    CHECK(r["language"] == "en");
    CHECK(r["auto_generated"] == false);  // "en" is listed under subtitles
    CHECK(r["has_transcript"] == true);
    REQUIRE(r["segments"].size() == 4);
    CHECK(r["segments"][0] == rjson({{"start", 0.0}, {"end", 1.5}, {"text", "Hello and welcome."}}));
    CHECK(r["segments"][1]["text"] == "Today we build a compiler.");
    CHECK(r["segments"][1]["end"] == 4.5);
    CHECK(r["text"] == "Hello and welcome. Today we build a compiler. First, the lexer. "
                       "It splits text into tokens.");
    CHECK(r["description"] == "A made-up video used as a test fixture.\nSecond line.");
    CHECK(r["tags"] == rjson({"compilers", "tutorial"}));
    CHECK(r["chapters"] == rjson::parse(R"([{"start":0.0,"title":"Intro"},{"start":6.0,"title":"Lexer"}])"));
    CHECK(r["view_count"] == 45000);
    CHECK(r["like_count"] == 1200);
    CHECK(r["cached"] == false);
    CHECK(r["files"]["transcript"] == "downloaded/Building a Tiny Compiler.txt");
    CHECK(r["files"]["media"].is_null());
    CHECK(r["warnings"] == rjson::array());
    CHECK_FALSE(r.contains("error"));

    const std::string out = record::to_jsonl({r});
    REQUIRE(lines(out).size() == 1);
    CHECK(out.back() == '\n');
    CHECK(rjson::parse(lines(out)[0]) == r);
}

TEST_CASE("batch with one failure: one line per video, input order, error inside the JSON") {
    const rjson ok1 = record::ok_record(build("basic", true).video, true, "a.txt", "a.mp4", {});
    const rjson bad = record::error_record("Fail_000001", ytdlp::Err::Unavailable);
    const rjson ok2 = record::ok_record(build("unicode", true).video, false, "b.txt", "",
                                       record::split_notes("video download failed: network error"));
    const auto ls = lines(record::to_jsonl({ok1, bad, ok2}));
    REQUIRE(ls.size() == 3);

    const rjson r0 = rjson::parse(ls[0]), r1 = rjson::parse(ls[1]), r2 = rjson::parse(ls[2]);
    CHECK(r0["id"] == "AbCdEfGhIjK");
    CHECK(r0["cached"] == true);
    CHECK(r0["files"]["media"] == "a.mp4");

    CHECK(r1["schema_version"] == record::SCHEMA_VERSION);
    CHECK(r1["status"] == "error");
    CHECK(r1["id"] == "Fail_000001");
    CHECK(r1["url"] == "https://www.youtube.com/watch?v=Fail_000001");
    CHECK(r1["error"] == rjson({{"code", "unavailable"}, {"message", "video unavailable"}}));
    CHECK_FALSE(r1.contains("segments"));

    CHECK(r2["id"] == "Uni_code-01");
    CHECK(r2["status"] == "ok");
    CHECK(r2["warnings"] == rjson({"video download failed: network error"}));
}

TEST_CASE("error codes cover every failure kind") {
    using E = ytdlp::Err;
    CHECK(record::error_record("x", E::IpBlocked)["error"]["code"] == "ip_blocked");
    CHECK(record::error_record("x", E::IpBlocked)["error"]["message"] == "ip blocked (429)");
    CHECK(record::error_record("x", E::Network)["error"]["code"] == "network");
    CHECK(record::error_record("x", E::Timeout)["error"]["code"] == "timeout");
    CHECK(record::error_record("x", E::NoYtdlp)["error"]["code"] == "ytdlp_missing");
    CHECK(record::error_record("x", E::ParseFailed)["error"]["code"] == "parse_failed");
}

TEST_CASE("unicode: raw UTF-8 survives, auto captions detected, bad bytes don't abort") {
    const Built b = build("unicode", true);
    const rjson r = record::ok_record(b.video, false, "", "", {});
    CHECK(r["title"] == "記録のテスト: café, naïve, and 🎬 emoji");
    CHECK(r["channel"] == "Ünïcødé Channel ✓");
    CHECK(r["tags"] == rjson({"日本語", "español"}));
    CHECK(r["auto_generated"] == true);  // only under automatic_captions
    CHECK(r["duration"] == 3725);
    REQUIRE(r["segments"].size() == 3);
    CHECK(r["segments"][0]["text"] == "こんにちは world 🌍");
    CHECK(r["segments"][2]["start"] == 3700.0);
    CHECK(r["segments"][2]["end"] == 3701.5);

    const std::string line = record::to_jsonl({r});
    // Written as UTF-8, not \u escapes, and quotes/backslashes escaped.
    CHECK(line.find("記録のテスト") != std::string::npos);
    CHECK(line.find("\\\"quoted\\\"") != std::string::npos);
    CHECK(line.find("back\\\\slash") != std::string::npos);
    CHECK(rjson::parse(line) == r);

    // A truncated UTF-8 sequence in metadata becomes U+FFFD instead of throwing.
    rjson v = b.video;
    v["title"] = std::string("broken \xE8\xA8");
    std::string out;
    CHECK_NOTHROW(out = record::to_jsonl({record::ok_record(v, false, "", "", {})}));
    CHECK(rjson::parse(out)["title"] == "broken \xEF\xBF\xBD");
}

TEST_CASE("missing metadata fields come out as null, not empty strings or zeros") {
    const rjson r = record::ok_record(build("sparse", false).video, false, "", "", {});
    CHECK(r["status"] == "ok");
    CHECK(r["id"] == "Sparse_0001");
    CHECK(r["url"] == "https://www.youtube.com/watch?v=Sparse_0001");
    CHECK(r["title"].is_null());
    CHECK(r["channel"].is_null());
    CHECK(r["upload_date"].is_null());  // "2026" isn't YYYYMMDD
    CHECK(r["duration"].is_null());
    CHECK(r["language"].is_null());
    CHECK(r["auto_generated"].is_null());
    CHECK(r["has_transcript"] == false);
    CHECK(r["segments"] == rjson::array());
    CHECK(r["text"] == "");
    CHECK(r["description"].is_null());
    CHECK(r["tags"] == rjson::array());
    CHECK(r["chapters"] == rjson::array());
    CHECK(r["view_count"].is_null());
    CHECK(r["like_count"].is_null());
    CHECK(r["files"] == rjson({{"transcript", nullptr}, {"media", nullptr}}));

    // An info.json without even an id falls back to the requested id.
    const rjson v = record::video_json("Given_id_01", doc::parse_info_json(json::object()),
                                      {}, "", std::nullopt);
    CHECK(v["id"] == "Given_id_01");
}

TEST_CASE("lang_from_subs_filename") {
    CHECK(record::lang_from_subs_filename("AbCdEfGhIjK.en.json3", "AbCdEfGhIjK") == "en");
    CHECK(record::lang_from_subs_filename("AbCdEfGhIjK.en-US.json3", "AbCdEfGhIjK") == "en-US");
    CHECK(record::lang_from_subs_filename("AbCdEfGhIjK.en-orig.json3", "AbCdEfGhIjK") == "en-orig");
    CHECK(record::lang_from_subs_filename("AbCdEfGhIjK.json3", "AbCdEfGhIjK") == "");
    CHECK(record::lang_from_subs_filename("Other_id_00.en.json3", "AbCdEfGhIjK") == "");
    CHECK(record::lang_from_subs_filename("AbCdEfGhIjK.en.vtt", "AbCdEfGhIjK") == "");
}

TEST_CASE("is_auto_generated") {
    const json info = json::parse(R"({
      "subtitles": {"en": [{"ext":"json3"}], "de": []},
      "automatic_captions": {"en": [{"ext":"json3"}], "de": [{"ext":"json3"}], "fr": [{"ext":"json3"}]}
    })");
    CHECK(record::is_auto_generated(info, "en") == std::optional<bool>(false));
    CHECK(record::is_auto_generated(info, "de") == std::optional<bool>(true));  // empty uploaded list
    CHECK(record::is_auto_generated(info, "fr") == std::optional<bool>(true));
    CHECK(record::is_auto_generated(info, "en-orig") == std::optional<bool>(true));
    CHECK_FALSE(record::is_auto_generated(info, "ja").has_value());
    CHECK_FALSE(record::is_auto_generated(json::object(), "en").has_value());
    CHECK_FALSE(record::is_auto_generated(info, "").has_value());
}

TEST_CASE("cached sidecar is reused only for the same id and schema version") {
    rjson v = build("basic", true).video;
    CHECK(record::cached_video_usable(v, "AbCdEfGhIjK"));
    CHECK_FALSE(record::cached_video_usable(v, "Other_id_00"));

    // Corrupt sidecars are rejected without throwing, so the video is refetched.
    for (const char* bad : {
             R"({"schema_version":"1","id":"AbCdEfGhIjK","segments":[],"text":""})",
             R"({"schema_version":1.5,"id":"AbCdEfGhIjK","segments":[],"text":""})",
             R"({"schema_version":null,"id":"AbCdEfGhIjK","segments":[],"text":""})",
             R"({"schema_version":[1],"id":"AbCdEfGhIjK","segments":[],"text":""})",
             R"({"schema_version":1,"id":42,"segments":[],"text":""})",
             R"({"schema_version":1,"id":"AbCdEfGhIjK","segments":"x","text":""})",
             R"({"schema_version":1,"id":"AbCdEfGhIjK","segments":[]})",
             R"({"id":"AbCdEfGhIjK","segments":[],"text":""})",
             R"("just a string")"}) {
        CAPTURE(bad);
        bool usable = true;
        CHECK_NOTHROW(usable = record::cached_video_usable(rjson::parse(bad), "AbCdEfGhIjK"));
        CHECK_FALSE(usable);
    }
    v["schema_version"] = record::SCHEMA_VERSION + 1;
    CHECK_FALSE(record::cached_video_usable(v, "AbCdEfGhIjK"));
    CHECK_FALSE(record::cached_video_usable(rjson::array(), "AbCdEfGhIjK"));
}

TEST_CASE("split_notes") {
    CHECK(record::split_notes("").empty());
    CHECK(record::split_notes("one") == std::vector<std::string>{"one"});
    CHECK(record::split_notes("video download timed out; doc write failed: x.txt") ==
          std::vector<std::string>{"video download timed out", "doc write failed: x.txt"});
}

TEST_CASE("parse_args: --format") {
    auto no_file = [](const std::string&) { return false; };
    {
        const char* argv[] = {"kiroku", "https://youtu.be/AbCdEfGhIjK"};
        auto a = cli::parse_args(2, const_cast<char**>(argv), no_file);
        CHECK(a.format == "text");
        CHECK(cli::format_valid(a));
    }
    {
        const char* argv[] = {"kiroku", "--format", "json", "https://youtu.be/AbCdEfGhIjK"};
        auto a = cli::parse_args(4, const_cast<char**>(argv), no_file);
        CHECK(a.format == "json");
        CHECK(cli::format_valid(a));
        REQUIRE(a.urls.size() == 1);
    }
    {
        const char* argv[] = {"kiroku", "--format=json"};
        CHECK(cli::parse_args(2, const_cast<char**>(argv), no_file).format == "json");
    }
    {
        const char* argv[] = {"kiroku", "--format", "xml"};
        CHECK_FALSE(cli::format_valid(cli::parse_args(3, const_cast<char**>(argv), no_file)));
    }
}

TEST_CASE("secs: rounds to milliseconds; NaN, infinity and absurd values become null") {
    CHECK(record::secs(1.23456) == rjson(1.235));
    CHECK(record::secs(0.0) == rjson(0.0));
    CHECK(record::secs(-2.5) == rjson(-2.5));
    CHECK(record::secs(3700.0) == rjson(3700.0));
    CHECK(record::secs(std::numeric_limits<double>::quiet_NaN()).is_null());
    CHECK(record::secs(std::numeric_limits<double>::infinity()).is_null());
    CHECK(record::secs(-std::numeric_limits<double>::infinity()).is_null());
    CHECK(record::secs(1e300).is_null());
    CHECK(record::secs(record::MAX_SECONDS * 2).is_null());

    // A json3 time far out of range gives a null start instead of garbage.
    json doc = json::parse(R"({"events":[{"tStartMs":1e300,"dDurationMs":10,"segs":[{"utf8":"x"}]}]})");
    const doc::VideoMeta meta;
    const rjson v = record::video_json("AbCdEfGhIjK", meta, transcript::parse_json3_cues(doc),
                                       "en", std::nullopt);
    REQUIRE(v["segments"].size() == 1);
    CHECK(v["segments"][0]["start"].is_null());
    CHECK(v["segments"][0]["end"].is_null());
    CHECK(v["segments"][0]["text"] == "x");
    CHECK_NOTHROW(record::to_jsonl({v}));
}

TEST_CASE("to_jsonl escapes U+0085, U+2028 and U+2029 so line splitters see one line per record") {
    rjson r = record::error_record("AbCdEfGhIjK", ytdlp::Err::Network);
    r["title"] = "a\xC2\x85" "b\xE2\x80\xA8" "c\xE2\x80\xA9" "d \xE2\x80\xA6 \xC2\xA9";
    const std::string out = record::to_jsonl({r, r});
    CHECK(out.find("\xC2\x85") == std::string::npos);
    CHECK(out.find("\xE2\x80\xA8") == std::string::npos);
    CHECK(out.find("\xE2\x80\xA9") == std::string::npos);
    CHECK(out.find(R"(a\u0085b\u2028c\u2029d)") != std::string::npos);
    // Other non-ASCII stays raw UTF-8 (U+2026 and U+00A9 share lead bytes).
    CHECK(out.find("\xE2\x80\xA6 \xC2\xA9") != std::string::npos);
    REQUIRE(lines(out).size() == 2);
    // Escaping doesn't change the value.
    CHECK(rjson::parse(lines(out)[0]) == r);
}
