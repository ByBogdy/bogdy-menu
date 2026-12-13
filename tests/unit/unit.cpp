// Unit tests for the parts with no game: the Phone Remote's request handling and the camera path maths.
//   cl /std:c++17 /EHsc /Isrc tests\unit\unit.cpp      or      g++ -std=c++17 -Isrc tests/unit/unit.cpp
#include <cmath>
#include <cstdio>

#include "cinema_math.h"
#include "remote_core.h"
#include "input_core.h"

static int g_pass = 0, g_fail = 0;
#define CHECK(x) \
    do { \
        if (x) ++g_pass; \
        else { ++g_fail; std::printf("FAIL line %d: %s\n", __LINE__, #x); } \
    } while (0)

using namespace remotecore;

static const std::string HOST = "192.168.1.20:8765", KEY = "abcdefgh23456789jkmnpqrs";

static std::string req(const std::string& method, const std::string& path, const std::string& body = "",
                       const std::string& key = KEY, const std::string& host = HOST) {
    std::string r = method + " " + path + " HTTP/1.1\r\nHost: " + host + "\r\n";
    if (!key.empty()) r += "X-Bogdy-Key: " + key + "\r\n";
    if (!body.empty()) r += "Content-Length: " + std::to_string(body.size()) + "\r\n";
    return r + "\r\n" + body;
}

static Result run(const std::string& raw) {
    Request q;
    if (parse(raw, &q) != Parse::Ok) return Result{};
    return handle(q, HOST, KEY, "<page>", "{\"fps\":30}");
}

static bool status(const Result& r, int s) { return r.reply.rfind("HTTP/1.1 " + std::to_string(s) + " ", 0) == 0; }

int main() {
    Request q;
    CHECK(parse("GET / HTTP/1.1\r\nHost: a\r\n", &q) == Parse::Incomplete);
    CHECK(parse("DELETE / HTTP/1.1\r\n\r\n", &q) == Parse::Bad);
    CHECK(parse("GET /\r\n\r\n", &q) == Parse::Bad);
    CHECK(parse("garbage\r\n\r\n", &q) == Parse::Bad);
    CHECK(parse("GET / HTTP/1.1\r\nnocolon\r\n\r\n", &q) == Parse::Bad);
    CHECK(parse("GET / HTTP/1.1\r\nHost: a\r\nHost: b\r\n\r\n", &q) == Parse::Bad);
    CHECK(parse("POST /cmd HTTP/1.1\r\nContent-Length: 999\r\n\r\n", &q) == Parse::Bad);
    CHECK(parse("POST /cmd HTTP/1.1\r\nContent-Length: -1\r\n\r\n", &q) == Parse::Bad);
    CHECK(parse("POST /cmd HTTP/1.1\r\nContent-Length: 99999999999\r\n\r\n", &q) == Parse::Bad);
    CHECK(parse("POST /cmd HTTP/1.1\r\nTransfer-Encoding: chunked\r\n\r\n", &q) == Parse::Bad);
    CHECK(parse("POST /cmd HTTP/1.1\r\nContent-Length: 4\r\n\r\nhe", &q) == Parse::Incomplete);
    CHECK(parse(std::string(5000, 'a'), &q) == Parse::Bad);

    // The page needs no key and holds no secret.
    Result r = run(req("GET", "/", "", ""));
    CHECK(status(r, 200) && !r.authorised && r.reply.find("<page>") != std::string::npos && r.reply.find(KEY) == std::string::npos);
    CHECK(r.reply.find("Content-Security-Policy") != std::string::npos);
    CHECK(r.reply.find("Access-Control-Allow") == std::string::npos);

    CHECK(status(run(req("GET", "/state", "", "")), 403));
    CHECK(status(run(req("GET", "/state", "", "wrong")), 403));
    CHECK(status(run(req("GET", "/state", "", KEY.substr(0, 23) + "x")), 403));
    CHECK(status(run(req("GET", "/state", "", KEY, "evil.example:8765")), 403));  // DNS rebinding
    CHECK(status(run(req("GET", "/", "", "", "evil.example")), 403));
    r = run(req("GET", "/state"));
    CHECK(status(r, 200) && r.authorised && r.reply.find("{\"fps\":30}") != std::string::npos);
    CHECK(status(run(req("GET", "/other")), 404));
    CHECK(status(run(req("GET", "/cmd")), 404));

    r = run(req("POST", "/cmd", "heal"));
    CHECK(status(r, 204) && r.hasCommand && r.command.cmd == Cmd::Heal);
    r = run(req("POST", "/cmd", "hour 23"));
    CHECK(r.hasCommand && r.command.cmd == Cmd::Hour && r.command.arg == 23);
    for (const char* bad : {"hour 24", "weather 11", "slow 4", "scene 8", "savescene 0", "heal 1", "hour -1", "hour ", "hour 1 2",
                            "hour 1x", "format c:", "HEAL"}) {
        r = run(req("POST", "/cmd", bad));
        CHECK(!r.hasCommand && status(r, 400));
    }
    r = run(req("POST", "/cmd", "heal", "wrong"));
    CHECK(!r.hasCommand && status(r, 403));
    r = run(req("OPTIONS", "/cmd"));
    CHECK(r.reply.empty());  // no CORS preflight is ever answered
    CHECK(!sameKey("", ""));

    CHECK(privateIPv4(0x0A000001) && privateIPv4(0xC0A80114) && privateIPv4(0xAC100001) && privateIPv4(0xAC1FFFFF) && privateIPv4(0x7F000001));
    CHECK(!privateIPv4(0x08080808) && !privateIPv4(0xAC200001) && !privateIPv4(0xAC0FFFFF) && !privateIPv4(0xC0A90001));
    CHECK(jsonString("a\"b\\c\n") == "\"a\\\"b\\\\c \"");

    // Camera path
    using cinemath::Pose;
    std::vector<Pose> p = {{0, 0, 0, 170, 0, 60}, {10, 0, 0, -170, 10, 40}, {10, 10, 5, -90, 0, 60}};
    auto near_ = [](float a, float b) { return std::fabs(a - b) < 0.01f; };
    Pose a = cinemath::sample(p, 0), b = cinemath::sample(p, 0.5f), c = cinemath::sample(p, 1);
    CHECK(near_(a.x, 0) && near_(a.yaw, 170) && near_(a.fov, 60));
    CHECK(near_(b.x, 10) && near_(b.yaw, -170) && near_(b.fov, 40));  // passes through the middle point
    CHECK(near_(c.x, 10) && near_(c.y, 10) && near_(c.z, 5) && near_(c.yaw, -90));
    // Never a jump, and 170 -> -170 turns the short way (20 degrees, not 340).
    float prevYaw = a.yaw, prevX = a.x, worstYaw = 0, worstX = 0;
    for (int i = 1; i <= 600; ++i) {
        const Pose s = cinemath::sample(p, i / 600.f);
        worstYaw = std::max(worstYaw, std::fabs(cinemath::nearAngle(prevYaw, s.yaw) - prevYaw));
        worstX = std::max(worstX, std::fabs(s.x - prevX));
        CHECK(std::isfinite(s.x) && s.fov >= 10 && s.fov <= 120 && std::fabs(s.pitch) <= 89);
        prevYaw = s.yaw;
        prevX = s.x;
    }
    CHECK(worstYaw < 2.f && worstX < 0.5f);
    CHECK(near_(cinemath::sample({p[1]}, 0.7f).x, 10));
    CHECK(near_(cinemath::sample({}, 0.7f).fov, 60));
    CHECK(near_(cinemath::sample(p, -3).x, 0) && near_(cinemath::sample(p, 9).y, 10));

    // ---- input edges (issues #162 and #165) ----
    {
        using inputcore::KeyEdge;
        CHECK(inputcore::windowClosePress(true, true, false));
        CHECK(!inputcore::windowClosePress(true, false, false));
        CHECK(!inputcore::windowClosePress(false, true, false));
        CHECK(!inputcore::windowClosePress(true, true, true));
        using inputcore::kKey;
        using inputcore::kPad;
        // should_count_one_press_when_two_sources_report_the_same_pad_press
        KeyEdge a;
        CHECK(a.onHandler(false, false, 1.000, kPad));   // XInput copy: press
        CHECK(!a.onHandler(false, false, 1.020, kPad));  // SDL copy of the same press: not a press
        CHECK(a.consume() && !a.consume());
        // should_not_count_auto_repeat_as_a_press
        KeyEdge k;
        CHECK(k.onHandler(false, false, 2.0, kKey));
        CHECK(!k.onHandler(false, true, 2.5, kKey) && !k.onHandler(false, true, 2.53, kKey));
        CHECK(k.consume() && !k.consume());
        // should_ignore_a_late_second_source_after_the_first_released
        KeyEdge l;
        CHECK(l.onHandler(false, false, 3.000, kPad));
        l.onHandler(true, false, 3.080, kPad);
        CHECK(!l.down());
        CHECK(!l.onHandler(false, false, 3.100, kPad));  // 20 ms after release, 100 ms after press
        CHECK(l.consume() && !l.consume());
        // should_count_two_presses_when_a_button_is_tapped_twice_normally
        KeyEdge t;
        CHECK(t.onHandler(false, false, 4.0, kPad));
        t.onHandler(true, false, 4.1, kPad);
        CHECK(t.onHandler(false, false, 4.3, kPad));
        CHECK(t.presses == 2);
        // should_count_a_fast_typists_double_letter_on_the_keyboard
        KeyEdge d;
        CHECK(d.onHandler(false, false, 5.00, kKey));
        d.onHandler(true, false, 5.04, kKey);
        CHECK(d.onHandler(false, false, 5.08, kKey));
        CHECK(d.presses == 2);
        // should_merge_poll_and_handler_into_one_press
        KeyEdge m;
        CHECK(m.onPoll(true, 6.0));
        CHECK(!m.onHandler(false, false, 6.01, kPad));
        CHECK(!m.onPoll(true, 6.04) && m.down());
        m.onHandler(true, false, 6.1, kPad);
        CHECK(m.down());  // the poll still holds it
        m.onPoll(false, 6.12);
        CHECK(!m.down());
        CHECK(m.consume() && !m.consume());
        // should_see_a_pad_press_from_the_poll_alone_when_the_handler_reports_nothing (#165)
        KeyEdge p;
        CHECK(p.onPoll(true, 7.0) && p.consume());
        CHECK(!p.onPoll(true, 7.05) && !p.consume());  // held: no new press
        p.onPoll(false, 7.2);
        CHECK(p.onPoll(true, 7.4) && p.consume());
    }
    std::printf("unit: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
