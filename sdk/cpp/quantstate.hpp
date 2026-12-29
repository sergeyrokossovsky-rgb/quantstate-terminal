// QuantState Terminal API for C++. One header, C++17, no dependencies. Windows: links ws2_32 by itself in MSVC, add -lws2_32 for MinGW.
//
//   #include "quantstate.hpp"
//   struct EmaCross : qs::Strategy {
//       double fast = param("fast", 9, 2, 200), slow = param("slow", 21, 3, 400);
//       qs::Ema f{(int)fast}, s{(int)slow};
//       void on_bar(const qs::Bar& b) override {
//           f.add(b.close); s.add(b.close);
//           if (f.crossed_over(s)) buy({.sl = b.close * 0.99, .tp = b.close * 1.02});   // C++20 style, or: qs::Entry e; e.sl = ...; buy(e);
//           else if (f.crossed_under(s)) flat();
//           plot("fast", f.value); plot("slow", s.value);
//       }
//   };
//   int main() { return qs::run<EmaCross>("BTC", "M15"); }
//
// The same class runs on history (mode "test") and live (mode "live"). Orders are filled, checked and limited by the terminal,
// so every language gets the same fills, fees and risk limits.
#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <fstream>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#ifdef _MSC_VER
#pragma comment(lib, "ws2_32.lib")
#endif
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace qs {
inline constexpr double nan = std::numeric_limits<double>::quiet_NaN();
/// The terminal refused the request. what() says why.
struct Error : std::runtime_error { using std::runtime_error::runtime_error; };

/// A JSON value: just enough for the protocol.
class Json {
public:
    enum Kind { Null, Bool, Num, Str, Arr, Obj };
    Kind kind = Null; double n = 0; std::string s; std::vector<Json> a; std::vector<std::pair<std::string, Json>> o;
    Json() = default;
    Json(double v) : kind(std::isfinite(v) ? Num : Null), n(v) {}
    Json(int v) : kind(Num), n(v) {}
    Json(long long v) : kind(Num), n((double)v) {}
    Json(std::int64_t v, int) : kind(Num), n((double)v) {}
    Json(bool v) : kind(Bool), n(v) {}
    Json(const char* v) : kind(Str), s(v) {}
    Json(std::string v) : kind(Str), s(std::move(v)) {}
    static Json array(std::vector<Json> v = {}) { Json j; j.kind = Arr; j.a = std::move(v); return j; }
    static Json object() { Json j; j.kind = Obj; return j; }
    Json& set(const std::string& k, Json v) {
        kind = Obj;
        for (auto& p : o) if (p.first == k) { p.second = std::move(v); return *this; }
        o.emplace_back(k, std::move(v));
        return *this;
    }
    const Json& operator[](const std::string& k) const { static const Json none; for (auto& p : o) if (p.first == k) return p.second; return none; }
    bool has(const std::string& k) const { for (auto& p : o) if (p.first == k) return true; return false; }
    double num(double def = nan) const { return kind == Num || kind == Bool ? n : def; }
    std::int64_t i64(std::int64_t def = 0) const { return kind == Num ? (std::int64_t)n : def; }
    bool yes() const { return (kind == Bool || kind == Num) && n != 0; }
    std::string dump() const { std::string r; write(r); return r; }
    static Json parse(const std::string& t) { const char* p = t.c_str(); const char* e = p + t.size(); Json j = read(p, e, 0); return j; }

private:
    void write(std::string& r) const {
        char b[40];
        switch (kind) {
        case Null: r += "null"; break;
        case Bool: r += n != 0 ? "true" : "false"; break;
        case Num:
            if (n == std::floor(n) && std::fabs(n) < 9e15) std::snprintf(b, sizeof b, "%.0f", n); else std::snprintf(b, sizeof b, "%.17g", n);
            for (char* c = b; *c; ++c) if (*c == ',') *c = '.'; // some locales print a comma
            r += b; break;
        case Str: quote(r, s); break;
        case Arr: r += '['; for (size_t i = 0; i < a.size(); ++i) { if (i) r += ','; a[i].write(r); } r += ']'; break;
        case Obj: r += '{'; for (size_t i = 0; i < o.size(); ++i) { if (i) r += ','; quote(r, o[i].first); r += ':'; o[i].second.write(r); } r += '}'; break;
        }
    }
    static void quote(std::string& r, const std::string& t) {
        r += '"';
        for (unsigned char c : t) {
            if (c == '"' || c == '\\') { r += '\\'; r += (char)c; }
            else if (c < 32) { char b[8]; std::snprintf(b, sizeof b, "\\u%04x", c); r += b; }
            else r += (char)c;
        }
        r += '"';
    }
    static void ws(const char*& p, const char* e) { while (p < e && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) ++p; }
    static double number(const char*& p, const char* e) { // strtod depends on the locale, the protocol does not
        const char* q = p; bool neg = q < e && *q == '-'; if (neg) ++q;
        double v = 0; int exp = 0; while (q < e && *q >= '0' && *q <= '9') v = v * 10 + (*q++ - '0');
        std::string t(p, e - p < 64 ? e : p + 64); (void)t;
        if (q < e && *q == '.') { ++q; while (q < e && *q >= '0' && *q <= '9') { v = v * 10 + (*q++ - '0'); --exp; } }
        if (q < e && (*q == 'e' || *q == 'E')) { ++q; bool m = q < e && *q == '-'; if (q < e && (*q == '-' || *q == '+')) ++q; int x = 0; while (q < e && *q >= '0' && *q <= '9') x = x * 10 + (*q++ - '0'); exp += m ? -x : x; }
        std::istringstream f(std::string(p, q)); f.imbue(std::locale::classic()); double x; if (f >> x) v = x; else v = (neg ? -v : v) * std::pow(10.0, exp);
        p = q; return v;
    }
    static void utf8(std::string& r, unsigned c) {
        if (c < 0x80) r += (char)c;
        else if (c < 0x800) { r += (char)(0xC0 | c >> 6); r += (char)(0x80 | (c & 63)); }
        else if (c < 0x10000) { r += (char)(0xE0 | c >> 12); r += (char)(0x80 | (c >> 6 & 63)); r += (char)(0x80 | (c & 63)); }
        else { r += (char)(0xF0 | c >> 18); r += (char)(0x80 | (c >> 12 & 63)); r += (char)(0x80 | (c >> 6 & 63)); r += (char)(0x80 | (c & 63)); }
    }
    static std::string str(const char*& p, const char* e) {
        std::string r; ++p;
        auto hex = [&] { unsigned v = 0; for (int i = 0; i < 4 && p + 1 < e; ++i) { char c = *++p; v = v * 16 + (c <= '9' ? c - '0' : (c | 32) - 'a' + 10); } return v; };
        for (; p < e && *p != '"'; ++p) {
            if (*p != '\\') { r += *p; continue; }
            if (++p >= e) break;
            switch (*p) {
            case 'n': r += '\n'; break; case 't': r += '\t'; break; case 'r': r += '\r'; break; case 'b': r += '\b'; break; case 'f': r += '\f'; break;
            case 'u': { unsigned c = hex(); if (c >= 0xD800 && c < 0xDC00 && p + 2 < e && p[1] == '\\' && p[2] == 'u') { p += 2; c = 0x10000 + ((c - 0xD800) << 10) + (hex() - 0xDC00); } utf8(r, c); break; }
            default: r += *p;
            }
        }
        if (p < e) ++p;
        return r;
    }
    static Json read(const char*& p, const char* e, int depth) {
        ws(p, e);
        if (p >= e || depth > 32) throw Error("broken answer from the terminal");
        Json j;
        if (*p == '{') {
            j.kind = Obj; ++p; ws(p, e);
            while (p < e && *p != '}') { ws(p, e); std::string k = str(p, e); ws(p, e); if (p < e && *p == ':') ++p; j.o.emplace_back(std::move(k), read(p, e, depth + 1)); ws(p, e); if (p < e && *p == ',') { ++p; ws(p, e); } }
            if (p < e) ++p;
        } else if (*p == '[') {
            j.kind = Arr; ++p; ws(p, e);
            while (p < e && *p != ']') { j.a.push_back(read(p, e, depth + 1)); ws(p, e); if (p < e && *p == ',') { ++p; ws(p, e); } }
            if (p < e) ++p;
        } else if (*p == '"') { j.kind = Str; j.s = str(p, e); }
        else if (*p == 't') { j.kind = Bool; j.n = 1; p += 4; }
        else if (*p == 'f') { j.kind = Bool; p += 5; }
        else if (*p == 'n') p += 4;
        else { j.kind = Num; j.n = number(p, e); }
        return j;
    }
};

/// A bar. time is the open time in milliseconds UTC, buy is the volume of aggressive buyers (nan if the exchange does not report it).
struct Bar {
    std::int64_t time = 0; double open = nan, high = nan, low = nan, close = nan, volume = nan, buy = nan, trades = nan; bool closed = true;
    double delta() const { return 2 * buy - volume; }
};
struct Level { double price, qty; };
struct Book { std::vector<Level> bids, asks; double last = nan; std::int64_t time = 0; };
struct Trade { std::int64_t time; double price, qty; bool buy; };
struct Quote { double last = nan, bid = nan, ask = nan, mark = nan, funding = nan, oi = nan; std::int64_t time = 0; };
struct Fill { std::string id; bool buy = false; double qty = 0, price = 0; };

/// A connection to the terminal. Calls are synchronous; events come to the callbacks in a background thread.
class Terminal {
public:
    std::string name; Json info;
    explicit Terminal(std::string n = "program", const std::string& task = "") : name(std::move(n)) {
        Json a = find();
#ifdef _WIN32
        WSADATA w; WSAStartup(MAKEWORD(2, 2), &w);
#endif
        s_ = ::socket(AF_INET, SOCK_STREAM, 0);
        sockaddr_in ad{}; ad.sin_family = AF_INET; ad.sin_port = htons((unsigned short)a["port"].i64()); inet_pton(AF_INET, "127.0.0.1", &ad.sin_addr);
        if (::connect(s_, (sockaddr*)&ad, sizeof ad) != 0) { shut(); throw Error("QuantState Terminal is not answering: start it and try again"); }
        int one = 1; setsockopt(s_, IPPROTO_TCP, TCP_NODELAY, (const char*)&one, sizeof one);
        reader_ = std::thread([this] { read(); });
        caller_ = std::thread([this] { call_back(); }); // callbacks may call the terminal, so they do not run in the reading thread
        Json q; q.set("v", 1).set("token", a["token"].s).set("name", name).set("lang", "cpp").set("sdk", "1.0");
        if (!task.empty()) q.set("run", task);
        try { info = call("hello", q); } catch (...) { close(); throw; }
    }
    ~Terminal() { close(); }
    Terminal(const Terminal&) = delete; Terminal& operator=(const Terminal&) = delete;

    /// Any command of the protocol; throws Error with the reason if the terminal refuses.
    Json call(const std::string& what, Json q = Json::object(), int timeout_sec = 90) {
        std::unique_lock<std::mutex> l(m_);
        double id = ++n_;
        q.set("id", id).set("do", what);
        l.unlock();
        send(q);
        l.lock();
        if (!cv_.wait_for(l, std::chrono::seconds(timeout_sec), [&] { return closed_ || got_.count(id); })) throw Error(what + ": no answer");
        auto it = got_.find(id);
        if (it == got_.end()) throw Error("the connection to the terminal is closed");
        Json r = std::move(it->second); got_.erase(it);
        if (!r["ok"].yes()) throw Error(r["err"].s.empty() ? what : r["err"].s);
        return r;
    }
    void send(const Json& q) {
        std::string t = q.dump() + "\n";
        std::lock_guard<std::mutex> l(w_);
        for (size_t i = 0; i < t.size();) {
            auto k = ::send(s_, t.data() + i, (int)(t.size() - i), NoSig);
            if (k <= 0) throw Error("the connection to the terminal is closed");
            i += (size_t)k;
        }
    }
    void close() {
        shut();
        if (reader_.joinable()) reader_.join();
        if (caller_.joinable()) { if (caller_.get_id() == std::this_thread::get_id()) caller_.detach(); else caller_.join(); }
    }
    /// Keep the program alive until the terminal closes.
    void wait() { std::unique_lock<std::mutex> l(m_); cv_.wait(l, [&] { return closed_; }); }

    // --- market data
    Json assets() { return call("assets")["list"]; }
    /// Connect one more coin: any Binance USDT perpetual.
    void use(const std::string& asset) { call("use", of(asset)); }
    /// Up to 50 000 bars. The last one may still be forming: closed is false.
    std::vector<Bar> bars(const std::string& asset = "BTC", const std::string& tf = "M15", int n = 1000) {
        Json m = call("bars", of(asset, tf).set("n", n));
        auto &t = m["t"].a, &o = m["o"].a, &h = m["h"].a, &l = m["l"].a, &c = m["c"].a, &v = m["v"].a, &b = m["b"].a, &x = m["n"].a;
        std::vector<Bar> r(t.size());
        for (size_t i = 0; i < t.size(); ++i) r[i] = {t[i].i64(), o[i].num(), h[i].num(), l[i].num(), c[i].num(), v[i].num(), b[i].num(), x[i].num(), !(m["live"].yes() && i + 1 == t.size())};
        return r;
    }
    Quote quote(const std::string& asset = "BTC") { return to_quote(call("quote", of(asset))); }
    Book book(const std::string& asset = "BTC", int depth = 20) { return to_book(call("book", of(asset).set("depth", depth))); }
    std::int64_t on_trades(std::function<void(const std::vector<Trade>&)> f, const std::string& asset = "BTC") {
        return sub("trades", "trades", of(asset), [f, asset](const Json& m) {
            if (m["asset"].s != asset) return;
            std::vector<Trade> r; auto &t = m["t"].a, &p = m["p"].a, &q = m["q"].a, &b = m["b"].a;
            for (size_t i = 0; i < t.size(); ++i) r.push_back({t[i].i64(), p[i].num(), q[i].num(), b[i].yes()});
            f(r);
        });
    }
    std::int64_t on_quote(std::function<void(const Quote&)> f, const std::string& asset = "BTC", int ms = 200) { return sub("quote", "quote", of(asset).set("ms", ms), [f, asset](const Json& m) { if (m["asset"].s == asset) f(to_quote(m)); }); }
    std::int64_t on_book(std::function<void(const Book&)> f, const std::string& asset = "BTC", int depth = 20, int ms = 200) { return sub("book", "book", of(asset).set("ms", ms).set("depth", depth), [f, asset](const Json& m) { if (m["asset"].s == asset) f(to_book(m)); }); }
    /// Bars as they close; with closed_only = false also the forming one.
    std::int64_t on_bar(std::function<void(const Bar&)> f, const std::string& asset = "BTC", const std::string& tf = "M1", bool closed_only = true) {
        return sub("bars", "bar", of(asset, tf), [=](const Json& m) { if (m["asset"].s == asset && m["tf"].s == tf && (m["closed"].yes() || !closed_only)) f(to_bar(m, m["closed"].yes())); });
    }
    /// Fills of the orders of this program.
    void on_fill(std::function<void(const Json&)> f) { std::lock_guard<std::mutex> l(m_); subs_["fill"].push_back(std::move(f)); }

    // --- drawing on the chart
    /// A line over the bars. A point with the same time replaces the old one, so a live bar is updated by sending it again.
    void plot(const std::string& line, const std::vector<std::int64_t>& t, const std::vector<double>& v, const std::string& asset = "BTC", const std::string& tf = "M15", const std::string& color = "#2DD4BF", bool own_pane = false, bool hist = false, double width = 1.6) {
        for (size_t i = 0; i < std::max<size_t>(1, t.size()); i += 20000) {
            Json a = Json::array(), b = Json::array();
            for (size_t k = i; k < std::min(t.size(), i + 20000); ++k) { a.a.emplace_back((double)t[k]); b.a.emplace_back(v[k]); }
            call("plot", of(asset, tf).set("name", line).set("color", color).set("width", width).set("pane", own_pane ? "own" : "price").set("kind", hist ? "hist" : "line").set("t", a).set("v", b));
        }
    }
    void level(const std::string& id, double price, const std::string& asset = "BTC", const std::string& tf = "M15", const std::string& text = "", const std::string& color = "#C8A46A") { call("draw", of(asset, tf).set("kind", "level").set("name", id).set("p1", price).set("text", text).set("color", color)); }
    void zone(const std::string& id, std::int64_t t1, double low, std::int64_t t2, double high, const std::string& asset = "BTC", const std::string& tf = "M15", const std::string& text = "", const std::string& color = "#38BDF8") { call("draw", of(asset, tf).set("kind", "zone").set("name", id).set("t1", (double)t1).set("p1", high).set("t2", (double)t2).set("p2", low).set("text", text).set("color", color)); }
    /// shape: up, down, dot or text.
    void mark(const std::string& id, std::int64_t t, double price, const std::string& text = "", const std::string& shape = "dot", const std::string& asset = "BTC", const std::string& tf = "M15", const std::string& color = "#F59E0B") { call("draw", of(asset, tf).set("kind", shape).set("name", id).set("t1", (double)t).set("p1", price).set("text", text).set("color", color)); }
    void clear() { call("clear"); }

    // --- orders. Without acc they go to the paper account of the terminal
    struct Order { double qty = nan, usd = nan, limit = nan, stop = nan, sl = nan, tp = nan; bool reduce = false, post = false; std::string acc; };
    std::int64_t order(bool buy, const std::string& asset, const Order& r) {
        Json q = of(asset); auto put = [&](const char* k, double v) { if (std::isfinite(v)) q.set(k, v); };
        q.set("side", buy ? "buy" : "sell").set("type", std::isfinite(r.limit) ? "limit" : std::isfinite(r.stop) ? "stop" : "market");
        put("qty", r.qty); put("usd", r.usd); put("price", std::isfinite(r.limit) ? r.limit : r.stop); put("sl", r.sl); put("tp", r.tp);
        if (r.reduce) q.set("reduce", true);
        if (r.post) q.set("post", true);
        if (!r.acc.empty()) q.set("acc", r.acc);
        return call("place", q)["order"].i64();
    }
    Json account(const std::string& acc = "") { Json q; if (!acc.empty()) q.set("acc", acc); return call("account", q); }
    /// Signed size: above zero is long, below zero is short.
    double position(const std::string& asset = "BTC", const std::string& acc = "") { Json a = account(acc); for (auto& p : a["positions"].a) if (p["asset"].s == asset) return p["qty"].num(0); return 0; }
    void move(std::int64_t id, double price, const std::string& asset = "BTC") { call("move", of(asset).set("order", (double)id).set("price", price)); }
    void cancel(std::int64_t id = 0, const std::string& asset = "BTC") { Json q = of(asset); if (id > 0) q.set("order", (double)id); call("cancel", q); }
    void flat(const std::string& asset = "BTC", double share = 1) { call("close", of(asset).set("share", share)); }
    /// Move the stop and the target of the open position. 0 removes.
    void protect(const std::string& asset, double sl, double tp) { call("protect", of(asset).set("sl", sl).set("tp", tp)); }

    // --- the rest
    void alert(const std::string& text) { Json q; q.set("text", text); call("alert", q); }
    void log(const std::string& text) { Json q; q.set("do", "log").set("text", text); send(q); }
    /// For run(): the next step of the strategy; false when the connection is closed.
    bool step(Json& m) { std::unique_lock<std::mutex> l(m_); cv_.wait(l, [&] { return closed_ || !steps_.empty(); }); if (steps_.empty()) return false; m = std::move(steps_.front()); steps_.pop_front(); return true; }
    static Bar to_bar(const Json& m, bool closed = true) { return {m["t"].i64(), m["o"].num(), m["h"].num(), m["l"].num(), m["c"].num(), m["v"].num(), m["b"].num(), m["n"].num(), closed}; }

private:
#ifdef _WIN32
    using Sock = SOCKET; static constexpr int NoSig = 0;
#else
    using Sock = int; static constexpr int NoSig =
#ifdef MSG_NOSIGNAL
        MSG_NOSIGNAL;
#else
        0;
#endif
#endif
    Sock s_{}; std::thread reader_, caller_; std::mutex m_, w_; std::condition_variable cv_; double n_ = 0; bool closed_ = false, off_ = false;
    std::map<double, Json> got_; std::deque<Json> steps_, events_; std::map<std::string, std::vector<std::function<void(const Json&)>>> subs_;
    static Json of(const std::string& asset, const std::string& tf = "") { Json q; q.set("asset", asset); if (!tf.empty()) q.set("tf", tf); return q; }
    static Quote to_quote(const Json& m) { return {m["last"].num(), m["bid"].num(), m["ask"].num(), m["mark"].num(), m["funding"].num(), m["oi"].num(), m["t"].i64()}; }
    static Book to_book(const Json& m) { Book b; b.last = m["last"].num(); b.time = m["t"].i64(); for (auto& x : m["bids"].a) b.bids.push_back({x.a[0].num(), x.a[1].num()}); for (auto& x : m["asks"].a) b.asks.push_back({x.a[0].num(), x.a[1].num()}); return b; }
    std::int64_t sub(const char* what, const char* ev, Json q, std::function<void(const Json&)> f) { { std::lock_guard<std::mutex> l(m_); subs_[ev].push_back(std::move(f)); } return call("sub", q.set("what", what))["sub"].i64(); }
    static std::string env(const char* k) {
#ifdef _MSC_VER
        char* v = nullptr; size_t n = 0; _dupenv_s(&v, &n, k); std::string r = v ? v : ""; std::free(v); return r;
#else
        const char* v = std::getenv(k); return v ? v : "";
#endif
    }
    static Json find() {
        std::vector<std::string> p;
        if (auto e = env("QS_API"); !e.empty()) p = {e};
        else { if (auto a = env("APPDATA"); !a.empty()) p.push_back(a + "\\QuantState\\Terminal\\api.json"); if (auto h = env("HOME"); !h.empty()) { p.push_back(h + "/Library/Application Support/QuantState/Terminal/api.json"); p.push_back(h + "/.config/QuantState/Terminal/api.json"); } }
        for (auto& f : p) { std::ifstream i(f, std::ios::binary); if (!i) continue; std::stringstream b; b << i.rdbuf(); std::string t = b.str(); if (t.compare(0, 3, "\xEF\xBB\xBF") == 0) t.erase(0, 3); return Json::parse(t); }
        throw Error("QuantState Terminal is not running, or own code is switched off: Settings, Own code");
    }
    void shut() {
        { std::lock_guard<std::mutex> l(m_); if (off_) return; off_ = true; }
#ifdef _WIN32
        ::shutdown(s_, SD_BOTH); ::closesocket(s_);
#else
        ::shutdown(s_, SHUT_RDWR); ::close(s_);
#endif
    }
    void read() {
        std::string b; std::vector<char> t(1 << 16);
        for (;;) {
            auto k = ::recv(s_, t.data(), (int)t.size(), 0);
            if (k <= 0) break;
            b.append(t.data(), (size_t)k);
            size_t from = 0, at;
            while ((at = b.find('\n', from)) != std::string::npos) {
                try {
                    Json m = Json::parse(b.substr(from, at - from));
                    std::string ev = m["ev"].s;
                    std::lock_guard<std::mutex> l(m_);
                    if (ev.empty()) got_[m["id"].num(0)] = std::move(m);
                    else if (ev == "step" || ev == "report" || ev == "stop") steps_.push_back(std::move(m));
                    else events_.push_back(std::move(m));
                } catch (const Error&) {}
                cv_.notify_all();
                from = at + 1;
            }
            b.erase(0, from);
        }
        { std::lock_guard<std::mutex> l(m_); closed_ = true; }
        cv_.notify_all();
    }
    void call_back() {
        for (;;) {
            Json m; std::vector<std::function<void(const Json&)>> f;
            {
                std::unique_lock<std::mutex> l(m_);
                cv_.wait(l, [&] { return closed_ || !events_.empty(); });
                if (events_.empty()) return;
                m = std::move(events_.front()); events_.pop_front(); f = subs_[m["ev"].s];
            }
            for (auto& g : f) try { g(m); } catch (const std::exception& e) { std::fprintf(stderr, "%s: %s\n", m["ev"].s.c_str(), e.what()); } // a mistake in a callback must not stop the data
        }
    }
};

/// Indicators that keep their own state: add one value per bar.
struct Ind {
    double value = nan, prev = nan;
    bool crossed_over(const Ind& o) const { return prev <= o.prev && value > o.value; }
    bool crossed_under(const Ind& o) const { return prev >= o.prev && value < o.value; }
protected:
    double set(double v) { prev = value; return value = v; }
};
struct Sma : Ind {
    explicit Sma(int n) : n_(std::max(1, n)) {}
    double add(double x) { q_.push_back(x); s_ += x; if ((int)q_.size() > n_) { s_ -= q_.front(); q_.pop_front(); } return set((int)q_.size() == n_ ? s_ / n_ : nan); }
private: int n_; double s_ = 0; std::deque<double> q_;
};
/// Starts from the average of the first n values, like in the terminal.
struct Ema : Ind {
    explicit Ema(int n) : n_(std::max(1, n)) {}
    double add(double x) { if (++c_ > n_) return set(value + 2.0 / (n_ + 1) * (x - value)); s_ += x; return set(c_ == n_ ? s_ / n_ : nan); }
private: int n_, c_ = 0; double s_ = 0;
};
struct Rsi : Ind {
    explicit Rsi(int n = 14) : n_(std::max(1, n)) {}
    double add(double x) { if (std::isnan(x_)) { x_ = x; return set(nan); } double u = std::max(0.0, x - x_), d = std::max(0.0, x_ - x), k = std::min(++c_, n_); x_ = x; u_ += (u - u_) / k; d_ += (d - d_) / k; return set(c_ < n_ ? nan : d_ == 0 ? 100 : 100 - 100 / (1 + u_ / d_)); }
private: int n_, c_ = 0; double u_ = 0, d_ = 0, x_ = nan;
};
struct Atr : Ind {
    explicit Atr(int n = 14) : n_(std::max(1, n)) {}
    double add(const Bar& b) { double r = std::isnan(x_) ? b.high - b.low : std::max(b.high, x_) - std::min(b.low, x_); x_ = b.close; a_ += (r - a_) / std::min(++c_, n_); return set(c_ < n_ ? nan : a_); }
private: int n_, c_ = 0; double a_ = 0, x_ = nan;
};

struct Entry { double sl = nan, tp = nan, qty = nan, limit = nan, stop = nan, trail = nan; };
struct Report { int bars = 0, trades = 0; double net = nan, net_pct = nan, win_rate = nan, profit_factor = nan, avg = nan, ci_lo = nan, ci_hi = nan, max_dd_pct = nan, sharpe = nan, fees = nan, buy_hold_pct = nan; Json list; };
struct Job { std::string mode = "test"; int bars = 10000; double capital = 10000, qty = 100; std::string qty_type = "percent_of_equity"; double fee = 0.05, slip = 1; int pyramiding = 0; };

/// Derive from it and write on_bar. Orders given on a closed bar are filled at the open of the next one.
class Strategy {
public:
    /// Signed size of the open position, its average price, equity, number of the bar from zero.
    double position = 0, entry_price = nan, equity = nan; int index = -1; std::string asset, tf; bool live = false; Terminal* terminal = nullptr;
    virtual ~Strategy() = default;
    virtual void on_start() {}
    virtual void on_bar(const Bar& b) = 0;
    virtual void on_fill(const Fill&) {}
    virtual void on_stop(const Report*) {}
    static std::map<std::string, double>& settings() { static thread_local std::map<std::string, double> m; return m; } // filled before the constructor runs
    Json acts_ = Json::array();

protected:
    /// A setting of the strategy: use it as the initial value of a field, the terminal can change it.
    static double param(const std::string& k, double def, double lo, double hi) { auto it = settings().find(k); return std::min(hi, std::max(lo, it == settings().end() ? def : it->second)); }
    /// Go long: a short is closed first. sl and tp are prices, trail is a distance in price.
    void buy(const Entry& e = {}, const std::string& id = "L") { enter(id, 1, e); }
    /// Go short: a long is closed first.
    void sell(const Entry& e = {}, const std::string& id = "S") { enter(id, -1, e); }
    /// Change the stop and the target of the open position; id is the entry they belong to, empty for all.
    void exit(double sl, double tp = nan, double trail = nan, const std::string& id = "") { acts_.a.push_back(Json::array({"exit", "x" + id, id, sl, tp, trail})); }
    /// Close the position at the open of the next bar.
    void flat(const std::string& id = "", double share = 1) { acts_.a.push_back(Json::array({"close", id, share})); }
    void cancel(const std::string& id = "") { acts_.a.push_back(Json::array({"cancel", id})); }
    /// A value for this bar; the terminal draws the line on the chart after the run.
    void plot(const std::string& line, double v) { if (std::isfinite(v)) acts_.a.push_back(Json::array({"plot", line, v})); }
    void mark(const std::string& text, double price = nan) { acts_.a.push_back(Json::array({"mark", text, price})); }
    void log(const std::string& text) { terminal->log(text); }

private:
    void enter(const std::string& id, int side, const Entry& e) {
        acts_.a.push_back(Json::array({"entry", id, side, e.qty, e.limit, e.stop}));
        if (std::isfinite(e.sl) || std::isfinite(e.tp) || std::isfinite(e.trail)) exit(e.sl, e.tp, e.trail, id);
    }
};

/// Test on history, or trade live with job.mode = "live". fee is in percent of the turnover, slip is in ticks.
/// Started from the terminal, it takes the task from there. Returns 0, or 1 with the reason in stderr. out receives the report.
template <class T> int run(const std::string& asset = "BTC", const std::string& tf = "M15", const Job& job = {}, const std::map<std::string, double>& params = {}, const std::string& name = "Strategy", Report* out = nullptr, bool quiet = false) {
    try {
        const char* e = nullptr;
#ifdef _MSC_VER
        char* v = nullptr; size_t n = 0; _dupenv_s(&v, &n, "QS_RUN"); std::unique_ptr<char, void (*)(void*)> hold(v, std::free); e = v;
#else
        e = std::getenv("QS_RUN");
#endif
        std::string task = e ? e : "";
        Terminal t(name, task);
        Json q; q.set("mode", job.mode).set("asset", asset).set("tf", tf).set("bars", job.bars).set("capital", job.capital).set("qty", job.qty).set("qty_type", job.qty_type).set("fee", job.fee).set("slip", job.slip).set("pyramiding", job.pyramiding);
        Json r = task.empty() ? t.call("run", q)["run"] : t.info["run"];
        auto& set = Strategy::settings(); set.clear();
        for (auto& p : r["params"].o) set[p.first] = p.second.num();
        for (auto& p : params) set[p.first] = p.second;
        T s; s.terminal = &t; s.asset = r["asset"].s; s.tf = r["tf"].s; s.live = r["mode"].s == "live";
        Report rep; bool done = false, started = false; Json m;
        while (t.step(m)) {
            const std::string ev = m["ev"].s;
            if (ev == "stop") throw Error(m["err"].s);
            if (ev == "report") {
                rep.bars = (int)m["bars"].i64(); rep.trades = (int)m["trades"].i64(); rep.net = m["net"].num(); rep.net_pct = m["net_pct"].num(); rep.win_rate = m["win_rate"].num(); rep.profit_factor = m["profit_factor"].num(); rep.avg = m["avg"].num();
                rep.ci_lo = m["ci_lo"].num(); rep.ci_hi = m["ci_hi"].num(); rep.max_dd_pct = m["max_dd_pct"].num(); rep.sharpe = m["sharpe"].num(); rep.fees = m["fees"].num(); rep.buy_hold_pct = m["buy_hold_pct"].num(); rep.list = m["list"]; done = true; break;
            }
            if (!started) { started = true; s.on_start(); }
            s.index = (int)m["i"].i64(); s.position = m["pos"].num(0); s.entry_price = m["avg"].num(); s.equity = m["eq"].num(); s.acts_.a.clear();
            Json a;
            try { for (auto& f : m["fills"].a) s.on_fill({f["id"].s, f["buy"].yes(), f["q"].num(), f["p"].num()}); s.on_bar(Terminal::to_bar(m)); }
            catch (const std::exception& x) { a.set("do", "next").set("err", x.what()); t.send(a); throw; }
            t.send(a.set("do", "next").set("a", s.acts_));
        }
        s.on_stop(done ? &rep : nullptr);
        if (done && out) *out = rep;
        if (done && !quiet) std::printf("%s  %s %s  %d bars\nnet %.2f $ (%.2f %%)   buy and hold %.2f %%   trades %d   win rate %.0f %%\nprofit factor %.2f   max drawdown %.2f %%   Sharpe %.2f   fees %.2f $\naverage trade %.2f $, 95 %% interval from %.2f to %.2f $\n", name.c_str(), s.asset.c_str(), s.tf.c_str(), rep.bars, rep.net, rep.net_pct, rep.buy_hold_pct, rep.trades, rep.win_rate, rep.profit_factor, rep.max_dd_pct, rep.sharpe, rep.fees, rep.avg, rep.ci_lo, rep.ci_hi);
        return 0;
    } catch (const std::exception& e) { std::fprintf(stderr, "%s\n", e.what()); return 1; }
}
} // namespace qs
