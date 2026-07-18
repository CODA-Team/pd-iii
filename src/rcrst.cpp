#include <algorithm>
#include <array>
#include <cassert>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <functional>
#include <iostream>
#include <limits>
#include <map>
#include <numeric>
#include <optional>
#include <queue>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include <boost/multiprecision/cpp_int.hpp>

namespace {

using i128 = __int128_t;
using u128 = __uint128_t;
using boost::multiprecision::cpp_int;

constexpr i128 INF = (i128{1} << 124);
#ifndef RCRST_QUALITY_EXHAUSTIVE_N
#define RCRST_QUALITY_EXHAUSTIVE_N 32
#endif
#ifndef RCRST_QUALITY_BASIN_TRIALS
#define RCRST_QUALITY_BASIN_TRIALS 96
#endif
#ifndef RCRST_BALANCED_BASIN_TRIALS
#define RCRST_BALANCED_BASIN_TRIALS 96
#endif
#ifndef RCRST_QUALITY_SEED_LIMIT
#define RCRST_QUALITY_SEED_LIMIT 48
#endif
#ifndef RCRST_QUALITY_REPARENT_LAYERS
#define RCRST_QUALITY_REPARENT_LAYERS 2
#endif
#ifndef RCRST_QUALITY_COMPONENT_ROUNDS
#define RCRST_QUALITY_COMPONENT_ROUNDS 2
#endif
#ifndef RCRST_QUALITY_COMPONENT_SEED_LIMIT
#define RCRST_QUALITY_COMPONENT_SEED_LIMIT 32
#endif
#ifndef RCRST_QUALITY_CAP_BEAM_WIDTH
#define RCRST_QUALITY_CAP_BEAM_WIDTH 8
#endif
#ifndef RCRST_QUALITY_CAP_BEAM_DEPTH
#define RCRST_QUALITY_CAP_BEAM_DEPTH 2
#endif
#ifndef RCRST_COMPANION_BASIN_TRIALS
#define RCRST_COMPANION_BASIN_TRIALS 32
#endif
#ifndef RCRST_COMPANION_SEED_LIMIT
#define RCRST_COMPANION_SEED_LIMIT 48
#endif
#ifndef RCRST_COMPANION_REPARENT_LAYERS
#define RCRST_COMPANION_REPARENT_LAYERS 2
#endif
#ifndef RCRST_COMPANION_COMPONENT_ROUNDS
#define RCRST_COMPANION_COMPONENT_ROUNDS 2
#endif
#ifndef RCRST_COMPANION_COMPONENT_SEED_LIMIT
#define RCRST_COMPANION_COMPONENT_SEED_LIMIT 32
#endif
#ifndef RCRST_COMPANION_CAP_BEAM_WIDTH
#define RCRST_COMPANION_CAP_BEAM_WIDTH 8
#endif
#ifndef RCRST_COMPANION_CAP_BEAM_DEPTH
#define RCRST_COMPANION_CAP_BEAM_DEPTH 2
#endif
#ifndef RCRST_COMPANION_CLUSTERED_BASIN_TRIALS
#define RCRST_COMPANION_CLUSTERED_BASIN_TRIALS 96
#endif
#ifndef RCRST_CLUSTER_EDGE_RATIO
#define RCRST_CLUSTER_EDGE_RATIO 8
#endif
#ifndef RCRST_COMPANION_DEEP_EDGE_RATIO
#define RCRST_COMPANION_DEEP_EDGE_RATIO 2
#endif
#ifndef RCRST_COMPANION_SHALLOW_SEED_LIMIT
#define RCRST_COMPANION_SHALLOW_SEED_LIMIT 32
#endif
#ifndef RCRST_COMPANION_SHALLOW_REPARENT_LAYERS
#define RCRST_COMPANION_SHALLOW_REPARENT_LAYERS 1
#endif
#ifndef RCRST_COMPANION_SHALLOW_COMPONENT_ROUNDS
#define RCRST_COMPANION_SHALLOW_COMPONENT_ROUNDS 1
#endif
#ifndef RCRST_COMPANION_SHALLOW_COMPONENT_SEED_LIMIT
#define RCRST_COMPANION_SHALLOW_COMPONENT_SEED_LIMIT 24
#endif
#ifndef RCRST_COMPANION_SHALLOW_CAP_BEAM_WIDTH
#define RCRST_COMPANION_SHALLOW_CAP_BEAM_WIDTH 6
#endif
#ifndef RCRST_COMPANION_SHALLOW_CAP_BEAM_DEPTH
#define RCRST_COMPANION_SHALLOW_CAP_BEAM_DEPTH 1
#endif
constexpr int QUALITY_EXHAUSTIVE_N = RCRST_QUALITY_EXHAUSTIVE_N;
#ifndef RCRST_MATRIX_THRESHOLD
#define RCRST_MATRIX_THRESHOLD 0
#endif
using SteadyClock = std::chrono::steady_clock;

double elapsed_ms(
    SteadyClock::time_point begin, SteadyClock::time_point end
) {
    return std::chrono::duration<double, std::milli>(end - begin).count();
}

struct Point {
    std::int64_t x = 0;
    std::int64_t y = 0;
};

struct Request {
    std::vector<Point> points;
    int max_trees = 64;
    bool wide_coordinate = false;
};

class JsonReader {
public:
    explicit JsonReader(std::string text) : text_(std::move(text)) {}

    Request request() {
        Request out;
        spaces();
        expect('{');
        bool got_terminals = false;
        while (true) {
            spaces();
            if (take('}')) break;
            const std::string key = string();
            spaces();
            expect(':');
            spaces();
            if (key == "terminals") {
                out.points = terminals(out.wide_coordinate);
                got_terminals = true;
            } else if (key == "max_trees") {
                const std::string token = integer_token();
                long long value = 64;
                const auto result = std::from_chars(token.data(), token.data() + token.size(), value);
                if (result.ec != std::errc{} || result.ptr != token.data() + token.size()) {
                    throw std::runtime_error("invalid max_trees");
                }
                out.max_trees = static_cast<int>(std::clamp<long long>(value, 1, 64));
            } else {
                skip_value();
            }
            spaces();
            if (take('}')) break;
            expect(',');
        }
        spaces();
        if (pos_ != text_.size()) throw std::runtime_error("trailing JSON");
        if (!got_terminals || out.points.empty()) throw std::runtime_error("terminals required");
        return out;
    }

private:
    std::string text_;
    std::size_t pos_ = 0;

    void spaces() {
        while (pos_ < text_.size() &&
               (text_[pos_] == ' ' || text_[pos_] == '\n' ||
                text_[pos_] == '\r' || text_[pos_] == '\t')) {
            ++pos_;
        }
    }

    bool take(char c) {
        if (pos_ < text_.size() && text_[pos_] == c) {
            ++pos_;
            return true;
        }
        return false;
    }

    void expect(char c) {
        if (!take(c)) throw std::runtime_error(std::string("expected ") + c);
    }

    std::string string() {
        expect('"');
        std::string out;
        while (pos_ < text_.size()) {
            char c = text_[pos_++];
            if (c == '"') return out;
            if (c == '\\') {
                if (pos_ >= text_.size()) throw std::runtime_error("bad escape");
                const char e = text_[pos_++];
                switch (e) {
                    case '"': out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/': out.push_back('/'); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    default: throw std::runtime_error("unsupported JSON escape");
                }
            } else {
                out.push_back(c);
            }
        }
        throw std::runtime_error("unterminated string");
    }

    std::string integer_token() {
        spaces();
        const std::size_t begin = pos_;
        if (pos_ < text_.size() && text_[pos_] == '-') ++pos_;
        const std::size_t digits = pos_;
        while (pos_ < text_.size() && text_[pos_] >= '0' && text_[pos_] <= '9') ++pos_;
        if (digits == pos_) throw std::runtime_error("expected integer");
        return text_.substr(begin, pos_ - begin);
    }

    std::int64_t coordinate(bool& wide) {
        const std::string token = integer_token();
        std::int64_t out = 0;
        const auto result = std::from_chars(token.data(), token.data() + token.size(), out);
        if (result.ec != std::errc{} || result.ptr != token.data() + token.size()) {
            wide = true;
            return 0;
        }
        return out;
    }

    std::vector<Point> terminals(bool& wide) {
        std::vector<Point> out;
        expect('[');
        spaces();
        if (take(']')) return out;
        while (true) {
            spaces();
            expect('[');
            spaces();
            Point p;
            p.x = coordinate(wide);
            spaces();
            expect(',');
            spaces();
            p.y = coordinate(wide);
            spaces();
            expect(']');
            out.push_back(p);
            spaces();
            if (take(']')) break;
            expect(',');
        }
        return out;
    }

    void skip_value() {
        spaces();
        if (pos_ >= text_.size()) throw std::runtime_error("missing value");
        if (text_[pos_] == '"') {
            (void)string();
            return;
        }
        if (text_[pos_] == '{' || text_[pos_] == '[') {
            const char open = text_[pos_++];
            const char close = open == '{' ? '}' : ']';
            int depth = 1;
            bool in_string = false;
            bool escaped = false;
            while (pos_ < text_.size() && depth > 0) {
                const char c = text_[pos_++];
                if (in_string) {
                    if (escaped) escaped = false;
                    else if (c == '\\') escaped = true;
                    else if (c == '"') in_string = false;
                } else {
                    if (c == '"') in_string = true;
                    else if (c == open) ++depth;
                    else if (c == close) --depth;
                }
            }
            if (depth != 0) throw std::runtime_error("unterminated value");
            return;
        }
        while (pos_ < text_.size() &&
               text_[pos_] != ',' && text_[pos_] != '}' &&
               text_[pos_] != ' ' && text_[pos_] != '\n' &&
               text_[pos_] != '\r' && text_[pos_] != '\t') {
            ++pos_;
        }
    }
};

std::string i128_string(i128 value) {
    if (value == 0) return "0";
    bool negative = value < 0;
    u128 x = negative ? u128(-(value + 1)) + 1 : u128(value);
    std::string out;
    while (x) {
        out.push_back(char('0' + x % 10));
        x /= 10;
    }
    if (negative) out.push_back('-');
    std::reverse(out.begin(), out.end());
    return out;
}

cpp_int big(i128 value) {
    return cpp_int(i128_string(value));
}

struct Metric {
    int n = 0;
    std::vector<Point> points;
#if RCRST_MATRIX_THRESHOLD > 0
    std::vector<i128> data;
#endif

    explicit Metric(const std::vector<Point>& points)
        : n(static_cast<int>(points.size())), points(points) {
#if RCRST_MATRIX_THRESHOLD > 0
        if (n <= RCRST_MATRIX_THRESHOLD) {
            data.resize(std::size_t(n) * n);
            for (int i = 0; i < n; ++i) {
                for (int j = 0; j < i; ++j) {
                    const i128 dx = i128(points[i].x) - i128(points[j].x);
                    const i128 dy = i128(points[i].y) - i128(points[j].y);
                    const i128 d =
                        (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
                    data[std::size_t(i) * n + j] = d;
                    data[std::size_t(j) * n + i] = d;
                }
            }
        }
#endif
    }

    i128 operator()(int a, int b) const {
#if RCRST_MATRIX_THRESHOLD > 0
        if (!data.empty()) return data[std::size_t(a) * n + b];
#endif
        const i128 dx = i128(points[a].x) - i128(points[b].x);
        const i128 dy = i128(points[a].y) - i128(points[b].y);
        return (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
    }

    i128 root_eccentricity() const {
        i128 result = 0;
        for (int v = 1; v < n; ++v) result = std::max(result, (*this)(0, v));
        return result;
    }
};

using Parent = std::vector<int>;

struct TreeInfo {
    i128 length = 0;
    i128 radius = 0;
    std::vector<i128> depth;
    std::vector<std::vector<int>> children;
};

TreeInfo tree_info(const Parent& parent, const Metric& w) {
    const int n = static_cast<int>(parent.size());
    if (n != w.n || n == 0 || parent[0] != -1) {
        throw std::runtime_error("invalid root");
    }
    TreeInfo out;
    out.depth.assign(n, -1);
    out.children.assign(n, {});
    for (int v = 1; v < n; ++v) {
        const int p = parent[v];
        if (p < 0 || p >= n || p == v) throw std::runtime_error("invalid parent");
        out.children[p].push_back(v);
        out.length += w(p, v);
    }
    out.depth[0] = 0;
    std::vector<int> stack{0};
    int seen = 0;
    while (!stack.empty()) {
        const int u = stack.back();
        stack.pop_back();
        ++seen;
        out.radius = std::max(out.radius, out.depth[u]);
        for (int v : out.children[u]) {
            if (out.depth[v] >= 0) throw std::runtime_error("cycle");
            out.depth[v] = out.depth[u] + w(u, v);
            stack.push_back(v);
        }
    }
    if (seen != n) throw std::runtime_error("disconnected parent array");
    return out;
}

Parent star_tree(int n) {
    Parent p(n, 0);
    p[0] = -1;
    return p;
}

Parent orient_edges(int n, const std::vector<std::pair<int, int>>& edges) {
    if (n == 1) return Parent{-1};
    if (static_cast<int>(edges.size()) != n - 1) throw std::runtime_error("edge count");
    std::vector<std::vector<int>> adj(n);
    for (auto [a, b] : edges) {
        adj[a].push_back(b);
        adj[b].push_back(a);
    }
    for (auto& row : adj) std::sort(row.begin(), row.end());
    Parent parent(n, -2);
    parent[0] = -1;
    std::deque<int> queue{0};
    while (!queue.empty()) {
        const int u = queue.front();
        queue.pop_front();
        for (int v : adj[u]) {
            if (parent[v] == -2) {
                parent[v] = u;
                queue.push_back(v);
            }
        }
    }
    if (std::find(parent.begin(), parent.end(), -2) != parent.end()) {
        throw std::runtime_error("disconnected edges");
    }
    return parent;
}

Parent prim_mst(const Metric& w, int tie_mode = 0) {
    const int n = w.n;
    if (n == 1) return Parent{-1};
    std::vector<i128> best(n, INF), attach_depth(n, INF), depth(n, 0);
    std::vector<int> pre(n, -1);
    std::vector<char> used(n, false);
    best[0] = attach_depth[0] = 0;
    for (int step = 0; step < n; ++step) {
        int u = -1;
        for (int v = 0; v < n; ++v) {
            if (used[v]) continue;
            if (u < 0) {
                u = v;
                continue;
            }
            bool better = false;
            if (best[v] != best[u]) better = best[v] < best[u];
            else if (tie_mode == 1 && attach_depth[v] != attach_depth[u]) {
                better = attach_depth[v] < attach_depth[u];
            } else if (tie_mode == 2 && attach_depth[v] != attach_depth[u]) {
                better = attach_depth[v] > attach_depth[u];
            } else {
                better = v < u;
            }
            if (better) u = v;
        }
        if (u < 0 || best[u] == INF) throw std::runtime_error("Prim failed");
        used[u] = true;
        if (u != 0) depth[u] = depth[pre[u]] + w(pre[u], u);
        for (int v = 0; v < n; ++v) {
            if (used[v] || v == u) continue;
            const i128 edge = w(u, v);
            const i128 nd = depth[u] + edge;
            bool replace = edge < best[v];
            if (edge == best[v]) {
                if (tie_mode == 1) replace = std::pair(nd, u) < std::pair(attach_depth[v], pre[v]);
                else if (tie_mode == 2) replace = std::pair(-nd, u) < std::pair(-attach_depth[v], pre[v]);
            }
            if (replace) {
                best[v] = edge;
                pre[v] = u;
                attach_depth[v] = nd;
            }
        }
    }
    return pre;
}

struct DSU {
    std::vector<int> p, size;
    explicit DSU(int n) : p(n), size(n, 1) { std::iota(p.begin(), p.end(), 0); }
    int find(int x) {
        while (p[x] != x) {
            p[x] = p[p[x]];
            x = p[x];
        }
        return x;
    }
    bool unite(int a, int b) {
        a = find(a); b = find(b);
        if (a == b) return false;
        if (size[a] < size[b]) std::swap(a, b);
        p[b] = a;
        size[a] += size[b];
        return true;
    }
};

Parent kruskal_mst(const Metric& w, int tie_mode) {
    struct Edge {
        i128 length;
        std::array<i128, 4> tie{};
        int a = 0, b = 0;
    };
    std::vector<Edge> edges;
    edges.reserve(std::size_t(w.n) * (w.n - 1) / 2);
    for (int i = 0; i < w.n; ++i) {
        for (int j = i + 1; j < w.n; ++j) {
            Edge e;
            e.length = w(i, j);
            e.a = i; e.b = j;
            if (tie_mode == 0) e.tie = {i, j, 0, 0};
            else if (tie_mode == 1) {
                e.tie = {std::min(w(0, i), w(0, j)), std::max(w(0, i), w(0, j)), i, j};
            } else {
                e.tie = {-std::max(w(0, i), w(0, j)), -std::min(w(0, i), w(0, j)), i, j};
            }
            edges.push_back(e);
        }
    }
    std::sort(edges.begin(), edges.end(), [](const Edge& a, const Edge& b) {
        return std::tie(a.length, a.tie, a.a, a.b) < std::tie(b.length, b.tie, b.a, b.b);
    });
    DSU dsu(w.n);
    std::vector<std::pair<int, int>> chosen;
    for (const auto& e : edges) {
        if (dsu.unite(e.a, e.b)) {
            chosen.emplace_back(e.a, e.b);
            if (static_cast<int>(chosen.size()) == w.n - 1) break;
        }
    }
    return orient_edges(w.n, chosen);
}

Parent pd_tree(const Metric& w, long long eps_num, long long eps_den) {
    const int n = w.n;
    if (n == 1) return Parent{-1};
    std::vector<char> visited(n, false);
    std::vector<i128> depth(n, 0), key1(n, INF), key2(n, INF);
    Parent parent(n, 0);
    parent[0] = -1;
    key1[0] = key2[0] = 0;
    for (int step = 0; step < n; ++step) {
        int cur = -1;
        for (int v = 0; v < n; ++v) {
            if (visited[v]) continue;
            if (cur < 0 || std::tie(key1[v], key2[v], v) <
                           std::tie(key1[cur], key2[cur], cur)) cur = v;
        }
        if (cur < 0) throw std::runtime_error("PD failed");
        visited[cur] = true;
        if (cur) depth[cur] = depth[parent[cur]] + w(parent[cur], cur);
        for (int v = 0; v < n; ++v) {
            if (visited[v] || v == cur) continue;
            const i128 edge = w(cur, v);
            const i128 a = i128(eps_den) * depth[cur] + i128(eps_den + eps_num) * edge;
            if (std::pair(a, edge) < std::pair(key1[v], key2[v])) {
                key1[v] = a;
                key2[v] = edge;
                parent[v] = cur;
            }
        }
    }
    return parent;
}

Parent pd_alpha_tree(const Metric& w, long long alpha_num, long long alpha_den) {
    const int n = w.n;
    if (n == 1) return Parent{-1};
    std::vector<char> visited(n, false);
    std::vector<i128> depth(n, 0), key1(n, INF), key2(n, INF);
    Parent parent(n, 0);
    parent[0] = -1;
    key1[0] = key2[0] = 0;
    for (int step = 0; step < n; ++step) {
        int cur = -1;
        for (int v = 0; v < n; ++v) {
            if (visited[v]) continue;
            if (cur < 0 || std::tie(key1[v], key2[v], v) <
                           std::tie(key1[cur], key2[cur], cur)) cur = v;
        }
        visited[cur] = true;
        if (cur) depth[cur] = depth[parent[cur]] + w(parent[cur], cur);
        for (int v = 0; v < n; ++v) {
            if (visited[v] || v == cur) continue;
            const i128 edge = w(cur, v);
            const i128 a = i128(alpha_num) * depth[cur] + i128(alpha_den) * edge;
            if (std::pair(a, edge) < std::pair(key1[v], key2[v])) {
                key1[v] = a;
                key2[v] = edge;
                parent[v] = cur;
            }
        }
    }
    return parent;
}

Parent last_tree(const Metric& w, const Parent& mst, long long alpha_num, long long alpha_den) {
    const TreeInfo info = tree_info(mst, w);
    std::vector<i128> estimate(w.n, INF);
    Parent parent(w.n, 0);
    estimate[0] = 0;
    parent[0] = -1;
    struct Event { int kind, u, v; };
    std::vector<Event> stack{{0, 0, -1}};
    while (!stack.empty()) {
        Event event = stack.back();
        stack.pop_back();
        if (event.kind == 1) {
            const i128 nd = estimate[event.u] + w(event.u, event.v);
            if (nd < estimate[event.v]) {
                estimate[event.v] = nd;
                parent[event.v] = event.u;
            }
            continue;
        }
        const int u = event.u;
        if (estimate[u] * alpha_den > i128(alpha_num) * w(0, u)) {
            estimate[u] = w(0, u);
            parent[u] = 0;
        }
        for (auto it = info.children[u].rbegin(); it != info.children[u].rend(); ++it) {
            const int v = *it;
            stack.push_back({1, v, u});
            stack.push_back({0, v, -1});
            stack.push_back({1, u, v});
        }
    }
    (void)tree_info(parent, w);
    return parent;
}

std::vector<int> preorder(const Parent& tree, const Metric& w) {
    const TreeInfo info = tree_info(tree, w);
    std::vector<int> order, stack{0};
    while (!stack.empty()) {
        const int u = stack.back();
        stack.pop_back();
        order.push_back(u);
        for (auto it = info.children[u].rbegin(); it != info.children[u].rend(); ++it) {
            stack.push_back(*it);
        }
    }
    return order;
}

Parent min_cost_spt_on_edges(
    const Metric& w, const std::set<std::pair<int, int>>& undirected_edges
) {
    std::vector<std::vector<int>> adj(w.n);
    for (auto [a, b] : undirected_edges) {
        if (a == b) continue;
        adj[a].push_back(b);
        adj[b].push_back(a);
    }
    std::vector<i128> distance(w.n, INF);
    distance[0] = 0;
    using State = std::pair<i128, int>;
    std::priority_queue<State, std::vector<State>, std::greater<State>> heap;
    heap.push({0, 0});
    while (!heap.empty()) {
        auto [du, u] = heap.top();
        heap.pop();
        if (du != distance[u]) continue;
        for (int v : adj[u]) {
            const i128 nd = du + w(u, v);
            if (nd < distance[v]) {
                distance[v] = nd;
                heap.push({nd, v});
            }
        }
    }
    Parent parent(w.n, -1);
    for (int v = 1; v < w.n; ++v) {
        std::pair<i128, int> best{INF, -1};
        for (int u : adj[v]) {
            if (distance[u] + w(u, v) == distance[v]) {
                best = std::min(best, std::pair(w(u, v), u));
            }
        }
        if (best.second < 0) throw std::runtime_error("SPT predecessor missing");
        parent[v] = best.second;
    }
    return parent;
}

Parent brbc_tree(
    const Metric& w, const Parent& mst, long long eps_num, long long eps_den
) {
    std::set<std::pair<int, int>> edges;
    for (int v = 1; v < w.n; ++v) edges.emplace(std::min(v, mst[v]), std::max(v, mst[v]));
    const auto order = preorder(mst, w);
    i128 cur_dist = 0;
    int prev = 0;
    for (std::size_t index = 1; index < order.size(); ++index) {
        const int v = order[index];
        cur_dist += w(prev, v);
        if (cur_dist * eps_den > i128(eps_num) * w(0, v)) {
            cur_dist = 0;
            edges.emplace(0, v);
        }
        prev = v;
    }
    return min_cost_spt_on_edges(w, edges);
}

Parent radial_label_tree(const Metric& w, long long alpha_num, long long alpha_den) {
    if (alpha_num < alpha_den || alpha_den <= 0) {
        throw std::runtime_error("radial alpha below one");
    }
    std::vector<i128> labels(w.n);
    for (int v = 0; v < w.n; ++v) labels[v] = i128(alpha_num) * w(0, v);
    Parent parent(w.n, -1);
    for (int v = 1; v < w.n; ++v) {
        std::tuple<i128, i128, int> best{INF, INF, -1};
        for (int u = 0; u < w.n; ++u) {
            if (u == v) continue;
            if (labels[u] + i128(alpha_den) * w(u, v) <= labels[v]) {
                best = std::min(best, std::tuple(w(u, v), labels[u], u));
            }
        }
        if (std::get<2>(best) < 0) throw std::runtime_error("radial parent missing");
        parent[v] = std::get<2>(best);
    }
    const TreeInfo info = tree_info(parent, w);
    for (int v = 0; v < w.n; ++v) {
        if (i128(alpha_den) * info.depth[v] > labels[v]) {
            throw std::runtime_error("radial depth invariant");
        }
    }
    return parent;
}

Parent depth_label_compress(Parent parent, const Metric& w, int rounds = 4) {
    std::set<Parent> seen{parent};
    Parent best_parent = parent;
    TreeInfo best_info = tree_info(parent, w);
    for (int round = 0; round < rounds; ++round) {
        const TreeInfo old = tree_info(parent, w);
        Parent next(w.n, -1);
        for (int v = 1; v < w.n; ++v) {
            std::tuple<i128, i128, int> best{INF, INF, -1};
            for (int u = 0; u < w.n; ++u) {
                if (u != v && old.depth[u] + w(u, v) <= old.depth[v]) {
                    best = std::min(best, std::tuple(w(u, v), old.depth[u], u));
                }
            }
            if (std::get<2>(best) < 0) throw std::runtime_error("depth label parent missing");
            next[v] = std::get<2>(best);
        }
        const TreeInfo trial = tree_info(next, w);
        if (trial.length > old.length || trial.radius > old.radius) {
            throw std::runtime_error("depth compression monotonicity");
        }
        if (std::pair(trial.length, trial.radius) <
            std::pair(best_info.length, best_info.radius)) {
            best_parent = next;
            best_info = trial;
        }
        if (next == parent || seen.count(next)) break;
        seen.insert(next);
        parent = std::move(next);
    }
    return best_parent;
}

Parent global_cap_last_tree(const Metric& w, const Parent& mst, i128 cap) {
    const TreeInfo info = tree_info(mst, w);
    std::vector<i128> estimate(w.n, INF);
    Parent parent(w.n, 0);
    estimate[0] = 0;
    parent[0] = -1;
    struct Event { int kind, u, v; };
    std::vector<Event> stack{{0, 0, -1}};
    while (!stack.empty()) {
        const Event event = stack.back();
        stack.pop_back();
        if (event.kind == 1) {
            const i128 nd = estimate[event.u] + w(event.u, event.v);
            if (nd < estimate[event.v]) {
                estimate[event.v] = nd;
                parent[event.v] = event.u;
            }
            continue;
        }
        const int u = event.u;
        if (estimate[u] > cap) {
            estimate[u] = w(0, u);
            parent[u] = 0;
        }
        for (auto it = info.children[u].rbegin(); it != info.children[u].rend(); ++it) {
            const int v = *it;
            stack.push_back({1, v, u});
            stack.push_back({0, v, -1});
            stack.push_back({1, u, v});
        }
    }
    return parent;
}

Parent height_partition_tree(const Metric& w, const Parent& mst, i128 height) {
    if (w.n == 1) return Parent{-1};
    if (height <= 0) {
        throw std::runtime_error("height partition requires positive height");
    }
    const TreeInfo info = tree_info(mst, w);
    const i128 mst_length = info.length;
    const i128 delta = w.root_eccentricity();
    std::vector<int> order, stack{0};
    while (!stack.empty()) {
        const int u = stack.back();
        stack.pop_back();
        order.push_back(u);
        for (int v : info.children[u]) stack.push_back(v);
    }
    std::vector<i128> residual(w.n, 0);
    std::vector<i128> residual_weight(w.n, 0);
    Parent parent = mst;
    i128 net_addition = 0;
    i128 charged_mst_weight = 0;
    for (auto it = order.rbegin(); it != order.rend(); ++it) {
        const int u = *it;
        for (int v : info.children[u]) {
            const i128 edge = w(u, v);
            if (edge > delta) {
                throw std::runtime_error(
                    "height partition MST-edge certificate failed"
                );
            }
            if (edge + residual[v] <= height) {
                residual[u] = std::max(
                    residual[u], edge + residual[v]
                );
                residual_weight[u] += edge + residual_weight[v];
            } else {
                const i128 addition = w(0, v) - edge;
                const i128 resource = edge + residual_weight[v];
                if (
                    residual[v] > residual_weight[v] ||
                    big(addition) * big(height) >
                        big(delta) * big(resource)
                ) {
                    throw std::runtime_error(
                        "height partition shortcut certificate failed"
                    );
                }
                parent[v] = 0;
                net_addition += addition;
                charged_mst_weight += resource;
            }
        }
    }
    if (charged_mst_weight > mst_length) {
        throw std::runtime_error(
            "height partition disjoint-charge certificate failed"
        );
    }
    const TreeInfo result = tree_info(parent, w);
    if (
        result.length != mst_length + net_addition ||
        big(result.length - mst_length) * big(height) >
            big(mst_length) * big(delta) ||
        result.radius > delta + height
    ) {
        throw std::runtime_error(
            "height partition global certificate failed"
        );
    }
    return parent;
}

Parent optimal_centered_mst_partition_tree(
    const Metric& w, const Parent& mst, i128 radius_limit
) {
    if (w.n == 1) return Parent{-1};
    const TreeInfo mst_info = tree_info(mst, w);
    std::vector<std::vector<std::pair<int, i128>>> adjacency(w.n);
    for (int v = 1; v < w.n; ++v) {
        adjacency[v].push_back({mst[v], w(v, mst[v])});
        adjacency[mst[v]].push_back({v, w(v, mst[v])});
    }
    std::vector<int> tin(w.n), tout(w.n), order;
    struct DfsEvent { int u; bool leaving; };
    std::vector<DfsEvent> events{{0, false}};
    int timer = 0;
    while (!events.empty()) {
        const auto [u, leaving] = events.back();
        events.pop_back();
        if (leaving) {
            tout[u] = timer;
            continue;
        }
        tin[u] = timer++;
        order.push_back(u);
        events.push_back({u, true});
        for (auto it = mst_info.children[u].rbegin(); it != mst_info.children[u].rend(); ++it) {
            events.push_back({*it, false});
        }
    }
    auto in_subtree = [&](int vertex, int root) {
        return tin[root] <= tin[vertex] && tin[vertex] < tout[root];
    };
    std::vector<i128> open_cost(std::size_t(w.n) * w.n, INF);
    auto open = [&](int u, int center) -> i128& {
        return open_cost[std::size_t(u) * w.n + center];
    };
    std::vector<i128> closed_cost(w.n, INF);
    std::vector<int> closed_center(w.n, -1);
    for (auto iterator = order.rbegin(); iterator != order.rend(); ++iterator) {
        const int u = *iterator;
        std::vector<i128> distance(w.n, -1);
        distance[u] = 0;
        std::vector<int> stack{u};
        while (!stack.empty()) {
            const int x = stack.back();
            stack.pop_back();
            for (auto [y, edge] : adjacency[x]) {
                if (distance[y] >= 0) continue;
                distance[y] = distance[x] + edge;
                stack.push_back(y);
            }
        }
        for (int center = 0; center < w.n; ++center) {
            const i128 allowance = radius_limit - w(0, center);
            if (allowance < 0 || distance[center] > allowance) continue;
            i128 total = 0;
            bool feasible = true;
            for (int v : mst_info.children[u]) {
                i128 value = INF;
                if (in_subtree(center, v)) {
                    value = open(v, center);
                } else {
                    const i128 cut_value = closed_cost[v] - w(u, v);
                    value = std::min(open(v, center), cut_value);
                }
                if (value == INF) {
                    feasible = false;
                    break;
                }
                total += value;
            }
            if (feasible) open(u, center) = total;
        }
        for (int center = 0; center < w.n; ++center) {
            if (!in_subtree(center, u) || open(u, center) == INF) continue;
            const i128 value = w(0, center) + open(u, center);
            if (std::pair(value, center) < std::pair(closed_cost[u], closed_center[u])) {
                closed_cost[u] = value;
                closed_center[u] = center;
            }
        }
        if (closed_center[u] < 0) throw std::runtime_error("centered state missing");
    }
    if (open(0, 0) == INF) throw std::runtime_error("centered root state missing");
    std::vector<std::pair<int, int>> output_edges;
    std::vector<std::tuple<bool, int, int>> pending{{false, 0, 0}};
    while (!pending.empty()) {
        auto [closed, u, center] = pending.back();
        pending.pop_back();
        if (closed) {
            center = closed_center[u];
            output_edges.emplace_back(0, center);
        }
        for (int v : mst_info.children[u]) {
            bool keep = false;
            if (in_subtree(center, v)) {
                keep = true;
            } else {
                const i128 cut_value = closed_cost[v] - w(u, v);
                keep = open(v, center) != INF && open(v, center) <= cut_value;
            }
            if (keep) {
                output_edges.emplace_back(u, v);
                pending.emplace_back(false, v, center);
            } else {
                pending.emplace_back(true, v, -1);
            }
        }
    }
    Parent result = orient_edges(w.n, output_edges);
    const TreeInfo checked = tree_info(result, w);
    if (checked.length != mst_info.length + open(0, 0) ||
        checked.radius > radius_limit) {
        throw std::runtime_error("centered reconstruction mismatch");
    }
    return result;
}

enum class MoveObjective {
    Length,
    Scalar,
    Symmetric
};

struct Objective {
    MoveObjective kind = MoveObjective::Length;
    i128 cap = INF;
    long long lambda_num = 0;
    long long lambda_den = 1;
    i128 lower_length = 1;
    i128 lower_radius = 1;
    bool dynamic_length_scale = false;
};

int compare_ratio_max(
    i128 l1, i128 r1, i128 l2, i128 r2, i128 lower_l, i128 lower_r
) {
    const cpp_int a1 = std::max(big(l1) * big(lower_r), big(r1) * big(lower_l));
    const cpp_int a2 = std::max(big(l2) * big(lower_r), big(r2) * big(lower_l));
    const cpp_int common = big(lower_l) * big(lower_r);
    (void)common;
    if (a1 < a2) return -1;
    if (a1 > a2) return 1;
    return 0;
}

bool better_metrics(
    i128 nl, i128 nr, i128 ol, i128 oradius, const Objective& objective
) {
    if (nr > objective.cap) return false;
    if (objective.kind == MoveObjective::Length) return nl < ol;
    if (objective.kind == MoveObjective::Scalar) {
        const i128 length_scale = objective.dynamic_length_scale
            ? std::max<i128>(1, ol)
            : objective.lower_length;
        const cpp_int left = big(nl) * objective.lambda_den * big(objective.lower_radius)
            + big(nr) * objective.lambda_num * big(length_scale);
        const cpp_int right = big(ol) * objective.lambda_den * big(objective.lower_radius)
            + big(oradius) * objective.lambda_num * big(length_scale);
        return left < right;
    }
    return compare_ratio_max(
        nl, nr, ol, oradius, objective.lower_length, objective.lower_radius
    ) < 0;
}

Parent reparent_descent(Parent parent, const Metric& w, const Objective& objective, int limit) {
    for (int iteration = 0; iteration < limit; ++iteration) {
        const TreeInfo info = tree_info(parent, w);
        std::vector<int> euler, tin(w.n), tout(w.n), stack{0}, next_child(w.n, 0);
        while (!stack.empty()) {
            const int u = stack.back();
            if (next_child[u] == 0) {
                tin[u] = static_cast<int>(euler.size());
                euler.push_back(u);
            }
            if (next_child[u] < static_cast<int>(info.children[u].size())) {
                stack.push_back(info.children[u][next_child[u]++]);
            } else {
                tout[u] = static_cast<int>(euler.size());
                stack.pop_back();
            }
        }
        std::vector<i128> prefix(w.n + 1, -1), suffix(w.n + 1, -1), subtree = info.depth;
        for (int i = 0; i < w.n; ++i) prefix[i + 1] = std::max(prefix[i], info.depth[euler[i]]);
        for (int i = w.n - 1; i >= 0; --i) suffix[i] = std::max(suffix[i + 1], info.depth[euler[i]]);
        for (auto it = euler.rbegin(); it != euler.rend(); ++it) {
            const int v = *it;
            if (v) subtree[parent[v]] = std::max(subtree[parent[v]], subtree[v]);
        }
        bool found = false;
        Parent best_parent;
        i128 best_l = 0, best_r = 0;
        std::tuple<i128, i128, int, int> best_tie{};
        for (int v = 1; v < w.n; ++v) {
            for (int u = 0; u < w.n; ++u) {
                if ((tin[v] <= tin[u] && tin[u] < tout[v]) || u == parent[v]) continue;
                const i128 shift = info.depth[u] + w(u, v) - info.depth[v];
                const i128 nl = info.length + w(u, v) - w(parent[v], v);
                const i128 outside = std::max({prefix[tin[v]], suffix[tout[v]], i128{0}});
                const i128 nr = std::max(outside, subtree[v] + shift);
                if (!better_metrics(nl, nr, info.length, info.radius, objective)) continue;
                const auto tie = std::tuple(nl, nr, u, v);
                bool take = !found;
                if (found) {
                    if (objective.kind == MoveObjective::Length) take = tie < best_tie;
                    else if (objective.kind == MoveObjective::Scalar) {
                        const i128 length_scale = objective.dynamic_length_scale
                            ? std::max<i128>(1, info.length)
                            : objective.lower_length;
                        const cpp_int lhs = big(nl) * objective.lambda_den * big(objective.lower_radius)
                            + big(nr) * objective.lambda_num * big(length_scale);
                        const cpp_int rhs = big(best_l) * objective.lambda_den * big(objective.lower_radius)
                            + big(best_r) * objective.lambda_num * big(length_scale);
                        take = lhs < rhs || (lhs == rhs && tie < best_tie);
                    } else {
                        const int cmp = compare_ratio_max(
                            nl, nr, best_l, best_r,
                            objective.lower_length, objective.lower_radius
                        );
                        take = cmp < 0 || (cmp == 0 && tie < best_tie);
                    }
                }
                if (take) {
                    found = true;
                    best_parent = parent;
                    best_parent[v] = u;
                    best_l = nl;
                    best_r = nr;
                    best_tie = tie;
                }
            }
        }
        if (!found) break;
        parent = std::move(best_parent);
    }
    return parent;
}

Parent component_exchange_descent(
    Parent parent, const Metric& w, const Objective& objective, int limit
) {
#ifdef RCRST_ABLATE_COMPONENT_EXCHANGE
    (void)w;
    (void)objective;
    (void)limit;
    return parent;
#else
    if (w.n <= 2) return parent;
    for (int iteration = 0; iteration < limit; ++iteration) {
        const TreeInfo info = tree_info(parent, w);
        std::vector<std::vector<std::pair<int, i128>>> adj(w.n);
        for (int v = 1; v < w.n; ++v) {
            adj[v].push_back({parent[v], w(v, parent[v])});
            adj[parent[v]].push_back({v, w(v, parent[v])});
        }
        std::vector<std::vector<i128>> td(w.n, std::vector<i128>(w.n, 0));
        for (int source = 0; source < w.n; ++source) {
            std::vector<std::tuple<int, int, i128>> stack{{source, -1, 0}};
            while (!stack.empty()) {
                auto [u, p, d] = stack.back();
                stack.pop_back();
                td[source][u] = d;
                for (auto [v, edge] : adj[u]) if (v != p) {
                    stack.emplace_back(v, u, d + edge);
                }
            }
        }
        std::vector<int> euler, tin(w.n), tout(w.n), stack{0}, next_child(w.n, 0);
        while (!stack.empty()) {
            const int u = stack.back();
            if (next_child[u] == 0) {
                tin[u] = static_cast<int>(euler.size());
                euler.push_back(u);
            }
            if (next_child[u] < static_cast<int>(info.children[u].size())) {
                stack.push_back(info.children[u][next_child[u]++]);
            } else {
                tout[u] = static_cast<int>(euler.size());
                stack.pop_back();
            }
        }
        std::vector<i128> prefix(w.n + 1, -1), suffix(w.n + 1, -1);
        for (int i = 0; i < w.n; ++i) prefix[i + 1] = std::max(prefix[i], info.depth[euler[i]]);
        for (int i = w.n - 1; i >= 0; --i) suffix[i] = std::max(suffix[i + 1], info.depth[euler[i]]);

        bool found = false;
        std::tuple<i128, i128, int, int, int> best_tie{};
        i128 best_l = 0, best_r = 0;
        Parent best_parent;
        for (int cut = 1; cut < w.n; ++cut) {
            std::vector<int> inside(euler.begin() + tin[cut], euler.begin() + tout[cut]);
            std::vector<int> outside;
            outside.reserve(w.n - static_cast<int>(inside.size()));
            outside.insert(outside.end(), euler.begin(), euler.begin() + tin[cut]);
            outside.insert(outside.end(), euler.begin() + tout[cut], euler.end());
            const i128 outside_radius = std::max({prefix[tin[cut]], suffix[tout[cut]], i128{0}});
            const int anchor = inside.front();
            const int diameter_a = *std::max_element(inside.begin(), inside.end(), [&](int a, int b) {
                return std::pair(td[anchor][a], -a) < std::pair(td[anchor][b], -b);
            });
            const int diameter_b = *std::max_element(inside.begin(), inside.end(), [&](int a, int b) {
                return std::pair(td[diameter_a][a], -a) < std::pair(td[diameter_a][b], -b);
            });
            const i128 old_edge = w(parent[cut], cut);
            for (int b : inside) {
                const i128 eccentricity = std::max(td[b][diameter_a], td[b][diameter_b]);
                for (int a : outside) {
                    if (a == parent[cut] && b == cut) continue;
                    const i128 nl = info.length - old_edge + w(a, b);
                    const i128 nr = std::max(
                        outside_radius, info.depth[a] + w(a, b) + eccentricity
                    );
                    if (!better_metrics(nl, nr, info.length, info.radius, objective)) continue;
                    const auto tie = std::tuple(nl, nr, a, b, cut);
                    bool take = !found;
                    if (found) {
                        if (objective.kind == MoveObjective::Length) take = tie < best_tie;
                        else if (objective.kind == MoveObjective::Scalar) {
                            const i128 length_scale = objective.dynamic_length_scale
                                ? std::max<i128>(1, info.length)
                                : objective.lower_length;
                            const cpp_int lhs = big(nl) * objective.lambda_den * big(objective.lower_radius)
                                + big(nr) * objective.lambda_num * big(length_scale);
                            const cpp_int rhs = big(best_l) * objective.lambda_den * big(objective.lower_radius)
                                + big(best_r) * objective.lambda_num * big(length_scale);
                            take = lhs < rhs || (lhs == rhs && tie < best_tie);
                        } else {
                            const int cmp = compare_ratio_max(
                                nl, nr, best_l, best_r,
                                objective.lower_length, objective.lower_radius
                            );
                            take = cmp < 0 || (cmp == 0 && tie < best_tie);
                        }
                    }
                    if (take) {
                        std::vector<std::pair<int, int>> edges;
                        edges.reserve(w.n - 1);
                        for (int v = 1; v < w.n; ++v) if (v != cut) {
                            edges.emplace_back(v, parent[v]);
                        }
                        edges.emplace_back(a, b);
                        best_parent = orient_edges(w.n, edges);
                        best_l = nl;
                        best_r = nr;
                        best_tie = tie;
                        found = true;
                    }
                }
            }
        }
        if (!found) break;
        const auto checked = tree_info(best_parent, w);
        if (checked.length != best_l || checked.radius != best_r) {
            throw std::runtime_error("component exchange formula mismatch");
        }
        parent = std::move(best_parent);
    }
    return parent;
#endif
}

Parent detour_exchange_descent(
    Parent parent,
    const Metric& w,
    long long alpha_num,
    long long alpha_den,
    int limit
) {
    if (alpha_num < 0 || alpha_num > alpha_den || alpha_den <= 0) {
        throw std::runtime_error("invalid detour alpha");
    }
    for (int iteration = 0; iteration < limit && w.n > 2; ++iteration) {
        const TreeInfo info = tree_info(parent, w);
        const i128 old_sum = std::accumulate(info.depth.begin(), info.depth.end(), i128{0});
        const cpp_int old_objective =
            big(old_sum) * alpha_num + big(info.length) * (alpha_den - alpha_num);
        std::vector<std::vector<std::pair<int, i128>>> adjacency(w.n);
        for (int v = 1; v < w.n; ++v) {
            adjacency[v].push_back({parent[v], w(v, parent[v])});
            adjacency[parent[v]].push_back({v, w(v, parent[v])});
        }
        std::vector<std::vector<i128>> td(w.n, std::vector<i128>(w.n));
        for (int source = 0; source < w.n; ++source) {
            std::vector<std::tuple<int, int, i128>> stack{{source, -1, 0}};
            while (!stack.empty()) {
                const auto [u, p, distance] = stack.back();
                stack.pop_back();
                td[source][u] = distance;
                for (auto [v, edge] : adjacency[u]) {
                    if (v != p) stack.emplace_back(v, u, distance + edge);
                }
            }
        }
        std::vector<int> euler, tin(w.n), tout(w.n), stack{0}, next_child(w.n);
        while (!stack.empty()) {
            const int u = stack.back();
            if (next_child[u] == 0) {
                tin[u] = static_cast<int>(euler.size());
                euler.push_back(u);
            }
            if (next_child[u] < static_cast<int>(info.children[u].size())) {
                stack.push_back(info.children[u][next_child[u]++]);
            } else {
                tout[u] = static_cast<int>(euler.size());
                stack.pop_back();
            }
        }
        std::vector<i128> depth_prefix(w.n + 1);
        for (int i = 0; i < w.n; ++i) {
            depth_prefix[i + 1] = depth_prefix[i] + info.depth[euler[i]];
        }

        bool found = false;
        cpp_int best_objective;
        std::tuple<i128, i128, int, int, int> best_key{};
        Parent best_parent;
        for (int cut = 1; cut < w.n; ++cut) {
            std::vector<int> inside(euler.begin() + tin[cut], euler.begin() + tout[cut]);
            std::vector<int> outside;
            outside.insert(outside.end(), euler.begin(), euler.begin() + tin[cut]);
            outside.insert(outside.end(), euler.begin() + tout[cut], euler.end());
            const int inside_count = static_cast<int>(inside.size());
            const i128 outside_sum =
                old_sum - (depth_prefix[tout[cut]] - depth_prefix[tin[cut]]);
            std::vector<i128> internal_sums(w.n);
            internal_sums[cut] = 0;
            for (int vertex : inside) internal_sums[cut] += td[cut][vertex];
            std::vector<int> reroot_stack{cut};
            while (!reroot_stack.empty()) {
                const int u = reroot_stack.back();
                reroot_stack.pop_back();
                for (int v : info.children[u]) {
                    const int side_size = tout[v] - tin[v];
                    internal_sums[v] = internal_sums[u]
                        + i128(inside_count - 2 * side_size) * w(u, v);
                    reroot_stack.push_back(v);
                }
            }
            const i128 old_edge = w(parent[cut], cut);
            for (int b : inside) {
                const i128 fixed_sum = outside_sum + internal_sums[b];
                for (int a : outside) {
                    if (a == parent[cut] && b == cut) continue;
                    const i128 edge = w(a, b);
                    const i128 new_length = info.length - old_edge + edge;
                    const i128 new_sum = fixed_sum + i128(inside_count) * (info.depth[a] + edge);
                    const cpp_int objective =
                        big(new_sum) * alpha_num + big(new_length) * (alpha_den - alpha_num);
                    if (objective >= old_objective) continue;
                    const auto key = std::tuple(new_length, new_sum, a, b, cut);
                    if (!found || objective < best_objective ||
                        (objective == best_objective && key < best_key)) {
                        std::vector<std::pair<int, int>> edges;
                        for (int v = 1; v < w.n; ++v) {
                            if (v != cut) edges.emplace_back(v, parent[v]);
                        }
                        edges.emplace_back(a, b);
                        best_parent = orient_edges(w.n, edges);
                        best_objective = objective;
                        best_key = key;
                        found = true;
                    }
                }
            }
        }
        if (!found) break;
        const TreeInfo checked = tree_info(best_parent, w);
        const i128 checked_sum =
            std::accumulate(checked.depth.begin(), checked.depth.end(), i128{0});
        const cpp_int checked_objective =
            big(checked_sum) * alpha_num + big(checked.length) * (alpha_den - alpha_num);
        if (checked_objective >= old_objective) {
            throw std::runtime_error("detour exchange failed to improve");
        }
        parent = std::move(best_parent);
    }
    return parent;
}

struct XorShift64 {
    std::uint64_t state;
    explicit XorShift64(std::uint64_t seed) : state(seed ? seed : 0x9e3779b97f4a7c15ULL) {}
    std::uint64_t next() {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        return state;
    }
    std::size_t index(std::size_t n) { return n ? next() % n : 0; }
};

Parent perturb_parent(Parent parent, const Metric& w, XorShift64& rng, int steps) {
    for (int step = 0; step < steps; ++step) {
        const TreeInfo info = tree_info(parent, w);
        std::vector<std::pair<int, int>> moves;
        for (int v = 1; v < w.n; ++v) {
            std::vector<char> inside(w.n, false);
            std::vector<int> stack{v};
            while (!stack.empty()) {
                int u = stack.back();
                stack.pop_back();
                inside[u] = true;
                for (int child : info.children[u]) stack.push_back(child);
            }
            for (int u = 0; u < w.n; ++u) {
                if (!inside[u] && u != parent[v]) moves.emplace_back(v, u);
            }
        }
        if (moves.empty()) break;
        std::pair<int, int> chosen = moves[rng.index(moves.size())];
        i128 chosen_score = INF;
        const int sample_count = std::min<int>(16, moves.size());
        for (int k = 0; k < sample_count; ++k) {
            const auto move = moves[rng.index(moves.size())];
            const i128 score = w(move.first, move.second) * 1000003
                + i128(rng.next() % 1000003) * std::max<i128>(1, w(parent[move.first], move.first));
            if (std::pair(score, move) < std::pair(chosen_score, chosen)) {
                chosen_score = score;
                chosen = move;
            }
        }
        parent[chosen.first] = chosen.second;
        (void)tree_info(parent, w);
    }
    return parent;
}

struct Candidate {
    std::string tag;
    Parent parent;
    i128 length = 0;
    i128 radius = 0;
    bool essential = false;
};

std::vector<Parent> reparent_neighbors(const Parent& parent, const Metric& w) {
    const TreeInfo info = tree_info(parent, w);
    std::vector<int> tin(w.n), tout(w.n), stack{0}, next_child(w.n);
    int timer = 0;
    while (!stack.empty()) {
        const int u = stack.back();
        if (next_child[u] == 0) tin[u] = timer++;
        if (next_child[u] < static_cast<int>(info.children[u].size())) {
            stack.push_back(info.children[u][next_child[u]++]);
        } else {
            tout[u] = timer;
            stack.pop_back();
        }
    }
    std::vector<Parent> result;
    result.reserve(std::size_t(w.n - 1) * std::max(0, w.n - 2));
    for (int v = 1; v < w.n; ++v) {
        for (int u = 0; u < w.n; ++u) {
            if (u == parent[v] || (tin[v] <= tin[u] && tin[u] < tout[v])) continue;
            Parent trial = parent;
            trial[v] = u;
            result.push_back(std::move(trial));
        }
    }
    return result;
}

std::vector<Parent> component_neighbor_frontier(
    const std::vector<Parent>& seeds,
    const Metric& w,
    const std::vector<Candidate>& incumbent_frontier
) {
    struct Local {
        Parent parent;
        i128 length;
        i128 radius;
    };
    std::vector<Local> best;
    auto dominated_by_incumbent = [&](i128 length, i128 radius) {
        return std::any_of(
            incumbent_frontier.begin(), incumbent_frontier.end(),
            [&](const Candidate& candidate) {
                return candidate.length <= length && candidate.radius <= radius;
            }
        );
    };
    for (const Parent& seed : seeds) {
        const TreeInfo info = tree_info(seed, w);
        std::vector<int> euler, tin(w.n), tout(w.n), stack{0}, next_child(w.n);
        while (!stack.empty()) {
            const int u = stack.back();
            if (next_child[u] == 0) {
                tin[u] = static_cast<int>(euler.size());
                euler.push_back(u);
            }
            if (next_child[u] < static_cast<int>(info.children[u].size())) {
                stack.push_back(info.children[u][next_child[u]++]);
            } else {
                tout[u] = static_cast<int>(euler.size());
                stack.pop_back();
            }
        }
        for (int cut = 1; cut < w.n; ++cut) {
            std::vector<int> inside(euler.begin() + tin[cut], euler.begin() + tout[cut]);
            std::vector<int> outside;
            outside.insert(outside.end(), euler.begin(), euler.begin() + tin[cut]);
            outside.insert(outside.end(), euler.begin() + tout[cut], euler.end());
            std::vector<std::pair<int, int>> retained;
            retained.reserve(w.n - 1);
            for (int v = 1; v < w.n; ++v) {
                if (v != cut) retained.emplace_back(v, seed[v]);
            }
            for (int b : inside) {
                for (int a : outside) {
                    if (a == seed[cut] && b == cut) continue;
                    auto edges = retained;
                    edges.emplace_back(a, b);
                    Parent trial = orient_edges(w.n, edges);
                    const TreeInfo measured = tree_info(trial, w);
                    if (dominated_by_incumbent(measured.length, measured.radius)) continue;
                    bool dominated = false;
                    for (const Local& local : best) {
                        if (local.length <= measured.length &&
                            local.radius <= measured.radius) {
                            dominated = true;
                            break;
                        }
                    }
                    if (dominated) continue;
                    best.erase(
                        std::remove_if(
                            best.begin(), best.end(),
                            [&](const Local& local) {
                                return measured.length <= local.length &&
                                       measured.radius <= local.radius;
                            }
                        ),
                        best.end()
                    );
                    best.push_back({std::move(trial), measured.length, measured.radius});
                }
            }
        }
    }
    std::sort(best.begin(), best.end(), [](const Local& a, const Local& b) {
        return std::tie(a.length, a.radius, a.parent) <
               std::tie(b.length, b.radius, b.parent);
    });
    std::vector<Parent> result;
    result.reserve(best.size());
    for (Local& local : best) result.push_back(std::move(local.parent));
    return result;
}

std::vector<Parent> component_neighbors_all(const Parent& seed, const Metric& w) {
    const TreeInfo info = tree_info(seed, w);
    std::vector<int> euler, tin(w.n), tout(w.n), stack{0}, next_child(w.n);
    while (!stack.empty()) {
        const int u = stack.back();
        if (next_child[u] == 0) {
            tin[u] = static_cast<int>(euler.size());
            euler.push_back(u);
        }
        if (next_child[u] < static_cast<int>(info.children[u].size())) {
            stack.push_back(info.children[u][next_child[u]++]);
        } else {
            tout[u] = static_cast<int>(euler.size());
            stack.pop_back();
        }
    }
    std::vector<Parent> result;
    for (int cut = 1; cut < w.n; ++cut) {
        std::vector<int> inside(euler.begin() + tin[cut], euler.begin() + tout[cut]);
        std::vector<int> outside;
        outside.insert(outside.end(), euler.begin(), euler.begin() + tin[cut]);
        outside.insert(outside.end(), euler.begin() + tout[cut], euler.end());
        std::vector<std::pair<int, int>> retained;
        retained.reserve(w.n - 1);
        for (int v = 1; v < w.n; ++v) {
            if (v != cut) retained.emplace_back(v, seed[v]);
        }
        for (int b : inside) {
            for (int a : outside) {
                if (a == seed[cut] && b == cut) continue;
                auto edges = retained;
                edges.emplace_back(a, b);
                result.push_back(orient_edges(w.n, edges));
            }
        }
    }
    return result;
}

std::string parent_key(const Parent& parent);

std::vector<Parent> cap_component_beam(
    const std::vector<Parent>& starts,
    const Metric& w,
    i128 cap,
    int width,
    int depth_limit
) {
    struct BeamNode {
        Parent parent;
        i128 length;
        i128 radius;
    };
    auto order = [](const BeamNode& a, const BeamNode& b) {
        return std::tie(a.length, a.radius, a.parent) <
               std::tie(b.length, b.radius, b.parent);
    };
    std::vector<BeamNode> beam;
    for (const Parent& parent : starts) {
        const TreeInfo info = tree_info(parent, w);
        if (info.radius <= cap) beam.push_back({parent, info.length, info.radius});
    }
    std::sort(beam.begin(), beam.end(), order);
    beam.erase(
        std::unique(
            beam.begin(), beam.end(),
            [](const BeamNode& a, const BeamNode& b) { return a.parent == b.parent; }
        ),
        beam.end()
    );
    if (static_cast<int>(beam.size()) > width) beam.resize(width);
    std::vector<Parent> output;
    for (const BeamNode& node : beam) output.push_back(node.parent);
    for (int depth = 0; depth < depth_limit && !beam.empty(); ++depth) {
        std::vector<BeamNode> pool = beam;
        for (const BeamNode& node : beam) {
            for (Parent neighbor : component_neighbors_all(node.parent, w)) {
                const TreeInfo info = tree_info(neighbor, w);
                if (info.radius <= cap) {
                    pool.push_back({std::move(neighbor), info.length, info.radius});
                }
            }
        }
        std::sort(pool.begin(), pool.end(), order);
        std::unordered_set<std::string> keys;
        std::vector<BeamNode> next;
        next.reserve(width);
        for (BeamNode& node : pool) {
            if (!keys.insert(parent_key(node.parent)).second) continue;
            output.push_back(node.parent);
            next.push_back(std::move(node));
            if (static_cast<int>(next.size()) == width) break;
        }
        beam = std::move(next);
    }
    return output;
}

std::vector<Parent> cut_diverse_cap_mutations(
    const Parent& seed,
    const Metric& w,
    i128 cap,
    int per_cut
) {
    struct Node {
        Parent parent;
        i128 length;
        i128 radius;
    };
    const TreeInfo info = tree_info(seed, w);
    std::vector<int> euler, tin(w.n), tout(w.n), stack{0}, next_child(w.n);
    while (!stack.empty()) {
        const int u = stack.back();
        if (next_child[u] == 0) {
            tin[u] = static_cast<int>(euler.size());
            euler.push_back(u);
        }
        if (next_child[u] < static_cast<int>(info.children[u].size())) {
            stack.push_back(info.children[u][next_child[u]++]);
        } else {
            tout[u] = static_cast<int>(euler.size());
            stack.pop_back();
        }
    }
    std::vector<Parent> output;
    for (int cut = 1; cut < w.n; ++cut) {
        std::vector<int> inside(euler.begin() + tin[cut], euler.begin() + tout[cut]);
        std::vector<int> outside;
        outside.insert(outside.end(), euler.begin(), euler.begin() + tin[cut]);
        outside.insert(outside.end(), euler.begin() + tout[cut], euler.end());
        std::vector<std::pair<int, int>> retained;
        for (int v = 1; v < w.n; ++v) {
            if (v != cut) retained.emplace_back(v, seed[v]);
        }
        std::vector<Node> local;
        for (int b : inside) {
            for (int a : outside) {
                if (a == seed[cut] && b == cut) continue;
                auto edges = retained;
                edges.emplace_back(a, b);
                Parent trial = orient_edges(w.n, edges);
                const TreeInfo measured = tree_info(trial, w);
                if (measured.radius <= cap) {
                    local.push_back({
                        std::move(trial), measured.length, measured.radius
                    });
                }
            }
        }
        std::sort(local.begin(), local.end(), [](const Node& a, const Node& b) {
            return std::tie(a.length, a.radius, a.parent) <
                   std::tie(b.length, b.radius, b.parent);
        });
        for (int i = 0; i < std::min<int>(per_cut, local.size()); ++i) {
            output.push_back(local[i].parent);
        }
        if (!local.empty()) {
            const auto shallow = std::min_element(
                local.begin(), local.end(),
                [](const Node& a, const Node& b) {
                    return std::tie(a.radius, a.length, a.parent) <
                           std::tie(b.radius, b.length, b.parent);
                }
            );
            if (shallow != local.end()) output.push_back(shallow->parent);
        }
    }
    return output;
}

std::string parent_key(const Parent& parent) {
    std::string out;
    out.reserve(parent.size() * 4);
    for (int value : parent) {
        out.append(reinterpret_cast<const char*>(&value), sizeof(value));
    }
    return out;
}

void add_candidate(
    std::vector<Candidate>& candidates,
    std::unordered_map<std::string, std::size_t>& seen,
    std::string tag,
    Parent parent,
    const Metric& w,
    bool essential = false
) {
    const std::string key = parent_key(parent);
    auto found = seen.find(key);
    if (found != seen.end()) {
        if (essential) candidates[found->second].essential = true;
        return;
    }
    const TreeInfo info = tree_info(parent, w);
    seen.emplace(key, candidates.size());
    candidates.push_back({std::move(tag), std::move(parent), info.length, info.radius, essential});
}

std::vector<Candidate> nondominated(const std::vector<Candidate>& candidates) {
    std::vector<Candidate> ordered = candidates;
    std::sort(ordered.begin(), ordered.end(), [](const Candidate& a, const Candidate& b) {
        return std::tie(a.length, a.radius, a.parent) < std::tie(b.length, b.radius, b.parent);
    });
    std::vector<Candidate> points;
    for (const auto& candidate : ordered) {
        if (!points.empty() && candidate.length == points.back().length &&
            candidate.radius == points.back().radius) {
            if (candidate.essential) points.back().essential = true;
            continue;
        }
        points.push_back(candidate);
    }
    std::vector<Candidate> frontier;
    i128 best_radius = INF;
    for (auto& candidate : points) {
        if (candidate.radius < best_radius) {
            frontier.push_back(std::move(candidate));
            best_radius = frontier.back().radius;
        }
    }
    return frontier;
}

std::vector<Candidate> select_portfolio(
    const std::vector<Candidate>& candidates, int limit
) {
    auto front = nondominated(candidates);
    if (limit <= 1) return {std::move(front.front())};
    if (static_cast<int>(front.size()) <= limit) return front;
    std::set<int> chosen{0, static_cast<int>(front.size()) - 1};
    for (const auto& base : candidates) {
        if (!base.essential) continue;
        int best = -1;
        cpp_int best_slack;
        for (int i = 0; i < static_cast<int>(front.size()); ++i) {
            if (front[i].length <= base.length && front[i].radius <= base.radius) {
                const cpp_int slack = big(base.length - front[i].length) + big(base.radius - front[i].radius);
                if (best < 0 || slack < best_slack) {
                    best = i;
                    best_slack = slack;
                }
            }
        }
        if (best >= 0) chosen.insert(best);
    }
    if (static_cast<int>(chosen.size()) > limit) {
        std::set<int> keep{0, static_cast<int>(front.size()) - 1};
        for (int index : chosen) {
            if (static_cast<int>(keep.size()) >= limit) break;
            keep.insert(index);
        }
        chosen = std::move(keep);
    }
    while (static_cast<int>(chosen.size()) < limit) {
        int best_index = -1;
        cpp_int best_area = -1;
        const std::vector<int> selected(chosen.begin(), chosen.end());
        for (std::size_t k = 1; k < selected.size(); ++k) {
            const int a = selected[k - 1], b = selected[k];
            for (int i = a + 1; i < b; ++i) {
                const cpp_int area = boost::multiprecision::abs(
                    big(front[b].length - front[a].length) * big(front[i].radius - front[a].radius)
                    - big(front[i].length - front[a].length) * big(front[b].radius - front[a].radius)
                );
                if (best_index < 0 || area > best_area) {
                    best_area = area;
                    best_index = i;
                }
            }
        }
        if (best_index < 0) {
            for (int i = 0; i < static_cast<int>(front.size()); ++i) {
                if (!chosen.count(i)) {
                    best_index = i;
                    break;
                }
            }
        }
        if (best_index < 0) break;
        chosen.insert(best_index);
    }
    std::vector<Candidate> out;
    for (int index : chosen) out.push_back(std::move(front[index]));
    return out;
}

std::vector<Candidate> select_certified_portfolio(
    const std::vector<Candidate>& candidates,
    const Candidate& factor_two_certificate,
    int limit
) {
    if (!factor_two_certificate.essential) {
        throw std::runtime_error("factor-two certificate is not essential");
    }
    if (limit <= 1) return {factor_two_certificate};

    auto front = nondominated(candidates);
    int certificate_dominator = -1;
    cpp_int best_slack;
    for (int i = 0; i < static_cast<int>(front.size()); ++i) {
        if (
            front[i].length <= factor_two_certificate.length &&
            front[i].radius <= factor_two_certificate.radius
        ) {
            const cpp_int slack =
                big(factor_two_certificate.length - front[i].length) +
                big(factor_two_certificate.radius - front[i].radius);
            if (
                certificate_dominator < 0 || slack < best_slack ||
                (slack == best_slack &&
                 front[i].parent < front[certificate_dominator].parent)
            ) {
                certificate_dominator = i;
                best_slack = slack;
            }
        }
    }
    if (certificate_dominator < 0) {
        throw std::runtime_error("factor-two certificate dominator missing");
    }
    front[certificate_dominator].essential = true;
    if (static_cast<int>(front.size()) <= limit) return front;

    std::set<int> chosen{certificate_dominator};
    if (static_cast<int>(chosen.size()) < limit) chosen.insert(0);
    if (static_cast<int>(chosen.size()) < limit) {
        chosen.insert(static_cast<int>(front.size()) - 1);
    }
    while (static_cast<int>(chosen.size()) < limit) {
        int best_index = -1;
        cpp_int best_area = -1;
        const std::vector<int> selected(chosen.begin(), chosen.end());
        for (std::size_t k = 1; k < selected.size(); ++k) {
            const int a = selected[k - 1], b = selected[k];
            for (int i = a + 1; i < b; ++i) {
                const cpp_int area = boost::multiprecision::abs(
                    big(front[b].length - front[a].length) *
                        big(front[i].radius - front[a].radius) -
                    big(front[i].length - front[a].length) *
                        big(front[b].radius - front[a].radius)
                );
                if (
                    best_index < 0 || area > best_area ||
                    (area == best_area && i < best_index)
                ) {
                    best_area = area;
                    best_index = i;
                }
            }
        }
        if (best_index < 0) {
            for (int i = 0; i < static_cast<int>(front.size()); ++i) {
                if (!chosen.count(i)) {
                    best_index = i;
                    break;
                }
            }
        }
        if (best_index < 0) break;
        chosen.insert(best_index);
    }
    if (!chosen.count(certificate_dominator)) {
        throw std::runtime_error("factor-two certificate was truncated");
    }
    std::vector<Candidate> out;
    for (int index : chosen) out.push_back(std::move(front[index]));
    return out;
}

std::vector<Parent> prufer_frontier(const Metric& w) {
    const int n = w.n;
    if (n == 1) return {Parent{-1}};
    const std::uint64_t count = [&] {
        std::uint64_t value = 1;
        for (int i = 0; i < n - 2; ++i) value *= n;
        return value;
    }();
    std::map<std::pair<i128, i128>, Parent> best;
    std::vector<int> sequence(std::max(0, n - 2), 0);
    for (std::uint64_t code = 0; code < count; ++code) {
        std::uint64_t value = code;
        for (int i = 0; i < n - 2; ++i) {
            sequence[i] = value % n;
            value /= n;
        }
        std::vector<int> degree(n, 1);
        for (int x : sequence) ++degree[x];
        std::priority_queue<int, std::vector<int>, std::greater<int>> leaves;
        for (int i = 0; i < n; ++i) if (degree[i] == 1) leaves.push(i);
        std::vector<std::pair<int, int>> edges;
        for (int x : sequence) {
            const int leaf = leaves.top();
            leaves.pop();
            edges.emplace_back(leaf, x);
            if (--degree[x] == 1) leaves.push(x);
        }
        const int first = leaves.top();
        leaves.pop();
        const int second = leaves.top();
        edges.emplace_back(first, second);
        Parent parent = orient_edges(n, edges);
        const TreeInfo info = tree_info(parent, w);
        best.try_emplace(std::pair(info.length, info.radius), std::move(parent));
    }
    std::vector<Parent> out;
    i128 best_radius = INF;
    for (auto& [metric, parent] : best) {
        if (metric.second < best_radius) {
            out.push_back(std::move(parent));
            best_radius = metric.second;
        }
    }
    return out;
}

std::uint64_t coordinate_seed(const std::vector<Point>& points) {
    std::uint64_t hash = 1469598103934665603ULL;
    auto mix = [&](std::uint64_t value) {
        for (int byte = 0; byte < 8; ++byte) {
            hash ^= (value >> (byte * 8)) & 255U;
            hash *= 1099511628211ULL;
        }
    };
    for (const auto& point : points) {
        mix(static_cast<std::uint64_t>(point.x));
        mix(static_cast<std::uint64_t>(point.y));
    }
    return hash;
}

enum class Mode { Fast, Balanced, Quality, ProvablyGood };

struct PhaseTimings {
    double preprocessing_ms = 0;
    double anchors_ms = 0;
    double search_ms = 0;
    double filtering_ms = 0;
    std::size_t raw_candidates = 0;
    std::size_t returned_trees = 0;
};

std::vector<Candidate> solve_provably_good(
    const std::vector<Point>& points, int max_trees,
    PhaseTimings* timings = nullptr
) {
    const auto preprocessing_started = SteadyClock::now();
    const Metric w(points);
    const auto preprocessing_done = SteadyClock::now();
    const Parent mst = prim_mst(w, 0);
    const TreeInfo mst_info = tree_info(mst, w);
    const i128 delta = w.root_eccentricity();

    std::vector<Candidate> candidates;
    std::unordered_map<std::string, std::size_t> seen;
    add_candidate(
        candidates, seen, "provably-good-mst", mst, w
    );
    add_candidate(
        candidates, seen, "provably-good-star", star_tree(w.n), w
    );

    Candidate certificate;
    if (w.n == 1) {
        certificate = {
            "provably-good-factor-two", Parent{-1}, 0, 0, true
        };
        add_candidate(
            candidates, seen, certificate.tag, certificate.parent, w, true
        );
    } else {
        const std::array<std::pair<long long, long long>, 5> heights{{
            {1, 4}, {1, 2}, {1, 1}, {2, 1}, {4, 1}
        }};
        for (auto [num, den] : heights) {
            const i128 height = std::max<i128>(
                1, delta * i128(num) / i128(den)
            );
            Parent parent = height_partition_tree(w, mst, height);
            const TreeInfo info = tree_info(parent, w);
            const bool factor_two = num == 1 && den == 1;
            std::string tag = factor_two
                ? "provably-good-factor-two"
                : "provably-good-height-" + std::to_string(num) +
                    "/" + std::to_string(den);
            add_candidate(
                candidates, seen, tag, parent, w, factor_two
            );
            if (factor_two) {
                certificate = {
                    std::move(tag), std::move(parent),
                    info.length, info.radius, true
                };
            }
        }
    }
    if (
        certificate.parent.empty() ||
        certificate.length > 2 * mst_info.length ||
        certificate.radius > 2 * delta
    ) {
        throw std::runtime_error("factor-two certificate verification failed");
    }
    const auto anchors_done = SteadyClock::now();
    auto portfolio = select_certified_portfolio(
        candidates, certificate, max_trees
    );
    const auto filtering_done = SteadyClock::now();
    if (timings) {
        timings->preprocessing_ms =
            elapsed_ms(preprocessing_started, preprocessing_done);
        timings->anchors_ms =
            elapsed_ms(preprocessing_done, anchors_done);
        timings->search_ms = 0;
        timings->filtering_ms =
            elapsed_ms(anchors_done, filtering_done);
        timings->raw_candidates = candidates.size();
        timings->returned_trees = portfolio.size();
    }
    return portfolio;
}

void verify_provably_good_portfolio(
    const std::vector<Point>& points,
    const std::vector<Candidate>& portfolio,
    int max_trees
) {
    const Metric w(points);
    const Parent mst = prim_mst(w, 0);
    const TreeInfo mst_info = tree_info(mst, w);
    const i128 delta = w.root_eccentricity();
    const Parent certificate_parent =
        w.n == 1
            ? Parent{-1}
            : height_partition_tree(w, mst, delta);
    const TreeInfo certificate = tree_info(certificate_parent, w);
    if (
        certificate.length > 2 * mst_info.length ||
        certificate.radius > 2 * delta
    ) {
        throw std::runtime_error(
            "pre-serialization factor-two inequality failed"
        );
    }
    bool contains_certificate_or_dominator = false;
    for (const Candidate& candidate : portfolio) {
        const TreeInfo measured = tree_info(candidate.parent, w);
        if (
            measured.length != candidate.length ||
            measured.radius != candidate.radius
        ) {
            throw std::runtime_error(
                "pre-serialization certified metric mismatch"
            );
        }
        contains_certificate_or_dominator =
            contains_certificate_or_dominator ||
            (
                measured.length <= certificate.length &&
                measured.radius <= certificate.radius
            );
    }
    if (!contains_certificate_or_dominator) {
        throw std::runtime_error(
            "pre-serialization certificate dominator missing"
        );
    }
    if (
        max_trees <= 1 &&
        (
            portfolio.size() != 1 ||
            portfolio.front().parent != certificate_parent
        )
    ) {
        throw std::runtime_error(
            "max_trees=1 did not preserve exact factor-two certificate"
        );
    }
}

std::vector<Candidate> solve(
    const std::vector<Point>& points, int max_trees, Mode mode,
    PhaseTimings* timings = nullptr, bool centered_enabled = true,
    int multibasin_trial_budget = RCRST_QUALITY_BASIN_TRIALS,
    bool companion_enabled = true
) {
    const auto preprocessing_started = SteadyClock::now();
    const Metric w(points);
    const auto preprocessing_done = SteadyClock::now();
    const int n = w.n;
    std::vector<Candidate> candidates;
    std::unordered_map<std::string, std::size_t> seen;
    const Parent star = star_tree(n);
    add_candidate(candidates, seen, "star", star, w, true);

    std::vector<Parent> msts;
    const int mst_modes = mode == Mode::Fast || n > 512 ? 1 : 3;
    for (int tie = 0; tie < mst_modes; ++tie) {
        Parent tree = prim_mst(w, tie);
        msts.push_back(tree);
        add_candidate(candidates, seen, "prim-" + std::to_string(tie), tree, w, tie == 0);
    }
    if (mode != Mode::Fast && n <= 256) {
        for (int tie = 0; tie < 3; ++tie) {
            Parent tree = kruskal_mst(w, tie);
            msts.push_back(tree);
            add_candidate(candidates, seen, "kruskal-" + std::to_string(tie), tree, w);
        }
    }
    const Parent canonical_mst = msts.front();
    const TreeInfo mst_info = tree_info(canonical_mst, w);
    const i128 delta = w.root_eccentricity();
    std::vector<i128> canonical_edge_lengths;
    canonical_edge_lengths.reserve(std::max(0, n - 1));
    for (int v = 1; v < n; ++v) {
        canonical_edge_lengths.push_back(w(v, canonical_mst[v]));
    }
    std::sort(canonical_edge_lengths.begin(), canonical_edge_lengths.end());
    const bool clustered_geometry = !canonical_edge_lengths.empty() &&
        canonical_edge_lengths.back() >=
            i128(RCRST_CLUSTER_EDGE_RATIO) *
            canonical_edge_lengths[canonical_edge_lengths.size() / 2];
    const bool deep_companion_geometry = !canonical_edge_lengths.empty() &&
        canonical_edge_lengths.back() >=
            i128(RCRST_COMPANION_DEEP_EDGE_RATIO) *
            canonical_edge_lengths[canonical_edge_lengths.size() / 2];

    std::vector<Parent> baseline_starts{star, canonical_mst};
#ifndef RCRST_ABLATE_PD_LAST
    const std::vector<std::pair<long long, long long>> eps_grid{
        {1, 10}, {1, 4}, {1, 2}, {1, 1}, {2, 1}, {4, 1}
    };
    const int eps_count = mode == Mode::Fast ? 3 : 6;
    for (int index = 0; index < eps_count; ++index) {
        auto [num, den] = eps_grid[index];
        Parent pd = pd_tree(w, num, den);
        add_candidate(candidates, seen, "pd-" + std::to_string(index), pd, w, true);
        baseline_starts.push_back(pd);
        if (mode != Mode::Fast && n <= 512) {
            Parent brbc = brbc_tree(w, canonical_mst, num, den);
            add_candidate(candidates, seen, "brbc-" + std::to_string(index), brbc, w, true);
            baseline_starts.push_back(brbc);
        }
        Parent kry = last_tree(w, canonical_mst, den + num, den);
        add_candidate(candidates, seen, "kry-" + std::to_string(index), kry, w, true);
        baseline_starts.push_back(kry);
    }

    const std::vector<std::pair<long long, long long>> alpha_grid{
        {11, 10}, {5, 4}, {3, 2}, {2, 1}, {12, 5}, {3, 1}, {4, 1}, {6, 1}, {10, 1}
    };
    const int alpha_count = mode == Mode::Fast ? 3 : mode == Mode::Balanced ? 6 : 9;
    const int last_msts = mode == Mode::Quality && n <= 128 ? std::min<int>(4, msts.size()) : 1;
    for (int mi = 0; mi < last_msts; ++mi) {
        for (int i = 0; i < alpha_count; ++i) {
            auto [num, den] = alpha_grid[i];
            add_candidate(
                candidates, seen,
                "last-" + std::to_string(num) + "/" + std::to_string(den),
                last_tree(w, msts[mi], num, den), w
            );
        }
    }
#endif

    if (n > 1) {
        add_candidate(candidates, seen, "height-2", height_partition_tree(w, canonical_mst, delta), w);
#ifndef RCRST_ABLATE_CENTERED
        if (centered_enabled &&
            mode == Mode::Quality && n <= QUALITY_EXHAUSTIVE_N) {
            std::vector<std::vector<std::pair<int, i128>>> mst_adjacency(n);
            for (int v = 1; v < n; ++v) {
                mst_adjacency[v].push_back({canonical_mst[v], w(v, canonical_mst[v])});
                mst_adjacency[canonical_mst[v]].push_back({v, w(v, canonical_mst[v])});
            }
            std::set<i128> critical_heights;
            for (int source = 0; source < n; ++source) {
                std::vector<std::tuple<int, int, i128>> stack{{source, -1, 0}};
                while (!stack.empty()) {
                    const auto [u, parent, distance] = stack.back();
                    stack.pop_back();
                    if (distance > 0) critical_heights.insert(distance);
                    for (auto [v, edge] : mst_adjacency[u]) {
                        if (v != parent) stack.emplace_back(v, u, distance + edge);
                    }
                }
            }
            for (i128 height : critical_heights) {
                add_candidate(
                    candidates, seen, "height-critical",
                    height_partition_tree(w, canonical_mst, height), w
                );
            }
        }
#endif
#ifndef RCRST_ABLATE_RADIAL
        const std::array<std::pair<long long, long long>, 12> radial_grid{{
            {1, 1}, {11, 10}, {5, 4}, {3, 2}, {7, 4}, {2, 1},
            {12, 5}, {5, 2}, {3, 1}, {7, 2}, {5, 1}, {8, 1}
        }};
        const int radial_count = mode == Mode::Fast ? 3 : mode == Mode::Balanced ? 7 : 12;
        for (int i = 0; i < radial_count; ++i) {
            add_candidate(
                candidates, seen, "radial-" + std::to_string(i),
                radial_label_tree(w, radial_grid[i].first, radial_grid[i].second), w
            );
        }
#endif
#ifndef RCRST_ABLATE_CENTERED
        if (centered_enabled && mode != Mode::Fast && n <= 128) {
            const std::array<std::pair<long long, long long>, 4> heights{{
                {7, 10}, {3, 4}, {4, 5}, {1, 1}
            }};
            for (auto [num, den] : heights) {
                const i128 height = std::max<i128>(1, delta * num / den);
                add_candidate(
                    candidates, seen, "centered-mst",
                    optimal_centered_mst_partition_tree(
                        w, canonical_mst, delta + height
                    ),
                    w
                );
            }
        }
#endif
    }

    const auto anchors_done = SteadyClock::now();

#ifndef RCRST_ABLATE_ALL_SEARCH
    // Preserve lower-mode coverage when a caller requests a truncated
    // portfolio.  The full 64-tree evaluator needs explicit inheritance only
    // in the quality transition band, where the intensive tier stops at 32.
    std::optional<Mode> inherited_mode;
    if (max_trees < 64 && mode == Mode::Balanced) {
        inherited_mode = Mode::Fast;
    } else if (
        mode == Mode::Quality &&
        (max_trees < 64 || (n > QUALITY_EXHAUSTIVE_N && n <= 40))
    ) {
        inherited_mode = Mode::Balanced;
    }
    if (inherited_mode) {
        for (Candidate inherited : solve(points, max_trees, *inherited_mode)) {
            add_candidate(
                candidates, seen, "lower-mode-inherited",
                std::move(inherited.parent), w, true
            );
        }
    }

    if (mode != Mode::Fast &&
        n <= (mode == Mode::Quality ? QUALITY_EXHAUSTIVE_N : 40)) {
        std::set<Parent> unique_starts(baseline_starts.begin(), baseline_starts.end());
        std::vector<Parent> repair_starts(unique_starts.begin(), unique_starts.end());
        const int reparent_limit =
            mode == Mode::Quality ? 2 * n + 8 : 8;
        const int component_limit =
            mode == Mode::Quality ? std::min(16, n + 3) : 3;
        for (const Parent& start : repair_starts) {
            const TreeInfo start_info = tree_info(start, w);
            const Objective cap_objective{MoveObjective::Length, start_info.radius};
            Parent repaired = reparent_descent(start, w, cap_objective, reparent_limit);
            add_candidate(candidates, seen, "baseline-reparent-repair", std::move(repaired), w);
            if (mode == Mode::Quality && n <= QUALITY_EXHAUSTIVE_N) {
                Parent rerooted = component_exchange_descent(
                    start, w, cap_objective, component_limit
                );
                add_candidate(
                    candidates, seen, "baseline-reroot-repair",
                    depth_label_compress(std::move(rerooted), w), w
                );
            }
        }
    }

    if (mode != Mode::Fast && n <= (mode == Mode::Balanced ? 128 : 256)) {
        std::set<i128> caps{delta, mst_info.radius};
        for (const auto& candidate : candidates) caps.insert(candidate.radius);
        if (mst_info.radius > delta) {
            const int count = mode == Mode::Quality
                ? (n <= QUALITY_EXHAUSTIVE_N ? 20 : n <= 128 ? 8 : 4)
                : 8;
            for (int i = 1; i <= count; ++i) {
                caps.insert(delta + (mst_info.radius - delta) * i / count);
            }
        }
        std::vector<i128> cap_list(caps.begin(), caps.end());
        const int cap_limit = mode == Mode::Quality
            ? (n <= QUALITY_EXHAUSTIVE_N ? 24 : n <= 128 ? 8 : 5)
            : 8;
        if (static_cast<int>(cap_list.size()) > cap_limit) {
            std::vector<i128> sampled;
            for (int i = 0; i < cap_limit; ++i) {
                sampled.push_back(cap_list[std::size_t(i) * (cap_list.size() - 1) / (cap_limit - 1)]);
            }
            cap_list = std::move(sampled);
        }
        const int reparent_limit = mode == Mode::Quality
            ? (n <= QUALITY_EXHAUSTIVE_N
                   ? std::min(80, 3 * n + 12)
                   : n <= 128 ? 10 : 5)
            : 8;
        const int component_limit = mode == Mode::Quality
            ? (n <= QUALITY_EXHAUSTIVE_N ? std::min(28, n + 8) : 5)
            : 4;
        for (i128 cap : cap_list) {
            Objective objective{MoveObjective::Length, cap};
            Parent from_star = reparent_descent(star, w, objective, reparent_limit);
            add_candidate(candidates, seen, "cap-reparent", from_star, w);
            if (mode == Mode::Quality && n <= QUALITY_EXHAUSTIVE_N) {
                Parent reroot = component_exchange_descent(star, w, objective, component_limit);
                reroot = depth_label_compress(std::move(reroot), w);
                add_candidate(candidates, seen, "cap-reroot", std::move(reroot), w);
                Parent glast = global_cap_last_tree(w, canonical_mst, cap);
                glast = component_exchange_descent(std::move(glast), w, objective, component_limit);
                add_candidate(candidates, seen, "cap-last-reroot", depth_label_compress(std::move(glast), w), w);
            }
        }
    }

    if (mode != Mode::Fast &&
        n <= (mode == Mode::Quality ? QUALITY_EXHAUSTIVE_N : 40)) {
        const std::vector<std::pair<long long, long long>> legacy_lambdas{
            {3, 100}, {8, 100}, {1, 5}, {1, 2}, {1, 1},
            {2, 1}, {5, 1}, {12, 1}, {30, 1}
        };
        std::vector<Parent> reparent_starts{canonical_mst, star};
        reparent_starts.insert(
            reparent_starts.end(), baseline_starts.begin(), baseline_starts.end()
        );
        for (const Candidate& candidate : nondominated(candidates)) {
            reparent_starts.push_back(candidate.parent);
        }
        std::set<Parent> reparent_seen;
        std::vector<Parent> unique_reparent_starts;
        for (const Parent& parent : reparent_starts) {
            if (reparent_seen.insert(parent).second) unique_reparent_starts.push_back(parent);
        }
        const int reparent_start_limit =
            mode == Mode::Quality ? 28 : 6;
        if (static_cast<int>(unique_reparent_starts.size()) > reparent_start_limit) {
            std::vector<Parent> sampled;
            for (int i = 0; i < reparent_start_limit; ++i) {
                sampled.push_back(
                    unique_reparent_starts[
                        std::size_t(i) * (unique_reparent_starts.size() - 1)
                        / (reparent_start_limit - 1)
                    ]
                );
            }
            unique_reparent_starts = std::move(sampled);
        }
        for (auto [num, den] : legacy_lambdas) {
            Objective objective{
                MoveObjective::Scalar, INF, num, den,
                std::max<i128>(1, mst_info.length), std::max<i128>(1, delta), true
            };
            for (const Parent& start : unique_reparent_starts) {
                Parent tree = reparent_descent(
                    start, w, objective,
                    mode == Mode::Quality ? 2 * n + 8 : 6
                );
                add_candidate(candidates, seen, "scalar-reparent", std::move(tree), w);
            }
        }

        const std::vector<std::pair<long long, long long>> lambdas =
            mode == Mode::Quality
                ? std::vector<std::pair<long long, long long>>{
                    {1, 100}, {3, 100}, {8, 100}, {12, 100}, {1, 5}, {7, 20},
                    {1, 2}, {4, 5}, {1, 1}, {6, 5}, {2, 1}, {7, 2}, {5, 1},
                    {10, 1}, {20, 1}, {30, 1}, {80, 1}
                  }
                : std::vector<std::pair<long long, long long>>{{1, 5}, {1, 1}, {5, 1}};
        auto starts = nondominated(candidates);
        const int start_count =
            mode == Mode::Quality ? 14 : 4;
        if (static_cast<int>(starts.size()) > start_count) {
            std::vector<Candidate> sampled;
            const int count = start_count;
            for (int i = 0; i < count; ++i) {
                sampled.push_back(starts[std::size_t(i) * (starts.size() - 1) / (count - 1)]);
            }
            starts = std::move(sampled);
        }
        const int limit = mode == Mode::Quality
            ? std::min(36, n + 12)
            : 5;
        for (auto [num, den] : lambdas) {
            Objective objective{
                MoveObjective::Scalar, INF, num, den,
                std::max<i128>(1, mst_info.length), std::max<i128>(1, delta), true
            };
            for (const auto& start : starts) {
                Parent tree = component_exchange_descent(start.parent, w, objective, limit);
                tree = depth_label_compress(std::move(tree), w);
                add_candidate(candidates, seen, "scalar-reroot", std::move(tree), w);
            }
        }
    }

    if (mode != Mode::Fast && n <= 128) {
        const std::vector<Candidate> snapshot = candidates;
        for (const Candidate& candidate : snapshot) {
            add_candidate(
                candidates, seen, "label-compress",
                depth_label_compress(candidate.parent, w), w
            );
        }
    }

    if (
        multibasin_trial_budget >= 0 && mode == Mode::Quality &&
        n <= QUALITY_EXHAUSTIVE_N && n > 1
    ) {
        std::vector<long long> pd_steps;
        for (long long step = 1; step < 20; ++step) pd_steps.push_back(step);
        for (long long step : pd_steps) {
            const long long num = step;
            const long long den = 20;
            Parent base = pd_alpha_tree(w, num, den);
            add_candidate(candidates, seen, "paper-pd", base, w);
            Parent improved = detour_exchange_descent(
                base, w, num, den, std::min(18, n + 6)
            );
            add_candidate(
                candidates, seen, "paper-pd2-detour",
                depth_label_compress(std::move(improved), w), w
            );
        }

        auto basin = nondominated(candidates);
        const int basin_count = std::min<int>(16, basin.size());
        XorShift64 rng(coordinate_seed(points));
        const std::array<std::pair<long long, long long>, 9> search_lambdas{{
            {1, 50}, {2, 25}, {3, 25}, {7, 20}, {4, 5},
            {6, 5}, {7, 2}, {10, 1}, {30, 1}
        }};
        const int trials = centered_enabled
            ? std::min(
                  multibasin_trial_budget,
                  RCRST_QUALITY_BASIN_TRIALS
              )
            : std::min(
                  clustered_geometry
                      ? RCRST_COMPANION_CLUSTERED_BASIN_TRIALS
                      : RCRST_COMPANION_BASIN_TRIALS,
                  std::min(
                      multibasin_trial_budget,
                      RCRST_QUALITY_BASIN_TRIALS
                  )
              );
        for (int trial = 0; trial < trials; ++trial) {
            Parent tree = basin[trial % basin_count].parent;
            tree = perturb_parent(std::move(tree), w, rng, 1 + trial % 5);
            auto [num, den] = search_lambdas[trial % search_lambdas.size()];
            Objective objective{
                MoveObjective::Scalar, INF, num, den,
                std::max<i128>(1, mst_info.length), std::max<i128>(1, delta)
            };
            tree = component_exchange_descent(
                std::move(tree), w, objective,
                std::min(30, n + 10)
            );
            tree = depth_label_compress(std::move(tree), w);
            add_candidate(candidates, seen, "multibasin", std::move(tree), w);
        }

        auto ratio_starts = nondominated(candidates);
        std::sort(ratio_starts.begin(), ratio_starts.end(), [&](const Candidate& a, const Candidate& b) {
            const int cmp = compare_ratio_max(
                a.length, a.radius, b.length, b.radius,
                std::max<i128>(1, mst_info.length), std::max<i128>(1, delta)
            );
            return cmp < 0 || (cmp == 0 && std::tie(a.length, a.radius, a.parent) <
                                            std::tie(b.length, b.radius, b.parent));
        });
        Objective ratio{
            MoveObjective::Symmetric, INF, 0, 1,
            std::max<i128>(1, mst_info.length), std::max<i128>(1, delta)
        };
        const int ratio_count = 8;
        const int ratio_limit = std::min(36, n + 12);
        for (int i = 0; i < std::min<int>(ratio_count, ratio_starts.size()); ++i) {
            Parent tree = component_exchange_descent(
                ratio_starts[i].parent, w, ratio, ratio_limit
            );
            add_candidate(candidates, seen, "ratio-reroot", depth_label_compress(std::move(tree), w), w);
        }
    }

    if (mode == Mode::Quality && n <= QUALITY_EXHAUSTIVE_N && n > 1) {
#ifndef RCRST_ABLATE_DEEP_SEARCH
        std::vector<Parent> neighborhood_seeds = baseline_starts;
        for (const Candidate& candidate : nondominated(candidates)) {
            neighborhood_seeds.push_back(candidate.parent);
        }
        std::set<Parent> unique;
        std::vector<Parent> seeds;
        for (const Parent& parent : neighborhood_seeds) {
            if (unique.insert(parent).second) seeds.push_back(parent);
        }
        const int seed_limit = centered_enabled
            ? RCRST_QUALITY_SEED_LIMIT
            : std::min(
                  deep_companion_geometry
                      ? RCRST_COMPANION_SEED_LIMIT
                      : RCRST_COMPANION_SHALLOW_SEED_LIMIT,
                  RCRST_QUALITY_SEED_LIMIT
              );
        if (static_cast<int>(seeds.size()) > seed_limit) {
            std::vector<Parent> sampled;
            for (int i = 0; i < seed_limit; ++i) {
                sampled.push_back(
                    seeds[
                        std::size_t(i) * (seeds.size() - 1)
                        / std::max(1, seed_limit - 1)
                    ]
                );
            }
            seeds = std::move(sampled);
        }
        for (const Parent& seed : seeds) {
            for (Parent neighbor : reparent_neighbors(seed, w)) {
                add_candidate(candidates, seen, "one-reparent-neighbor", std::move(neighbor), w);
            }
        }
        const std::vector<Candidate> neighbor_frontier = nondominated(candidates);
        for (const Candidate& candidate : neighbor_frontier) {
            add_candidate(
                candidates, seen, "neighbor-label-compress",
                depth_label_compress(candidate.parent, w), w
            );
        }
        const std::vector<Candidate> second_layer_seeds = nondominated(candidates);
        for (const Candidate& seed : second_layer_seeds) {
            for (Parent neighbor : reparent_neighbors(seed.parent, w)) {
                add_candidate(
                    candidates, seen, "two-reparent-neighbor",
                    std::move(neighbor), w
                );
            }
        }
        const std::vector<Candidate> second_frontier = nondominated(candidates);
        for (const Candidate& candidate : second_frontier) {
            add_candidate(
                candidates, seen, "two-neighbor-label-compress",
                depth_label_compress(candidate.parent, w), w
            );
        }
        const int reparent_layers = centered_enabled
            ? RCRST_QUALITY_REPARENT_LAYERS
            : std::min(
                  deep_companion_geometry
                      ? RCRST_COMPANION_REPARENT_LAYERS
                      : RCRST_COMPANION_SHALLOW_REPARENT_LAYERS,
                  RCRST_QUALITY_REPARENT_LAYERS
              );
        for (int layer = 0; layer < reparent_layers; ++layer) {
            const std::vector<Candidate> layer_seeds = nondominated(candidates);
            for (const Candidate& seed : layer_seeds) {
                for (Parent neighbor : reparent_neighbors(seed.parent, w)) {
                    add_candidate(
                        candidates, seen, "deep-reparent-neighbor",
                        std::move(neighbor), w
                    );
                }
            }
        }
        const int component_rounds = centered_enabled
            ? RCRST_QUALITY_COMPONENT_ROUNDS
            : std::min(
                  deep_companion_geometry
                      ? RCRST_COMPANION_COMPONENT_ROUNDS
                      : RCRST_COMPANION_SHALLOW_COMPONENT_ROUNDS,
                  RCRST_QUALITY_COMPONENT_ROUNDS
              );
        for (int round = 0; round < component_rounds; ++round) {
            const std::vector<Candidate> incumbent = nondominated(candidates);
            std::vector<Parent> component_seeds;
            component_seeds.reserve(incumbent.size());
            for (const Candidate& candidate : incumbent) {
                component_seeds.push_back(candidate.parent);
            }
            const int component_seed_limit = centered_enabled
                ? RCRST_QUALITY_COMPONENT_SEED_LIMIT
                : std::min(
                      deep_companion_geometry
                          ? RCRST_COMPANION_COMPONENT_SEED_LIMIT
                          : RCRST_COMPANION_SHALLOW_COMPONENT_SEED_LIMIT,
                      RCRST_QUALITY_COMPONENT_SEED_LIMIT
                  );
            if (static_cast<int>(component_seeds.size()) >
                component_seed_limit) {
                std::vector<Parent> sampled;
                for (int i = 0; i < component_seed_limit; ++i) {
                    sampled.push_back(
                        component_seeds[
                            std::size_t(i) * (component_seeds.size() - 1)
                            / std::max(
                                1, component_seed_limit - 1
                            )
                        ]
                    );
                }
                component_seeds = std::move(sampled);
            }
            for (Parent neighbor : component_neighbor_frontier(
                     component_seeds, w, incumbent
                 )) {
                add_candidate(
                    candidates, seen, "component-neighborhood",
                    std::move(neighbor), w
                );
            }
        }
        const std::vector<Candidate> deep_frontier = nondominated(candidates);
        for (const Candidate& candidate : deep_frontier) {
            add_candidate(
                candidates, seen, "deep-neighbor-label-compress",
                depth_label_compress(candidate.parent, w), w
            );
        }
        const std::vector<Candidate> cap_seed_frontier = nondominated(candidates);
        std::set<i128> intensified_caps;
        for (std::size_t i = 1; i < cap_seed_frontier.size(); ++i) {
            const i128 low = cap_seed_frontier[i].radius;
            const i128 high = cap_seed_frontier[i - 1].radius;
            if (high <= low) continue;
            for (int step = 1; step < 6; ++step) {
                intensified_caps.insert(low + (high - low) * step / 6);
            }
        }
        for (i128 cap : intensified_caps) {
            std::vector<const Candidate*> feasible;
            for (const Candidate& candidate : cap_seed_frontier) {
                if (candidate.radius <= cap) feasible.push_back(&candidate);
            }
            if (feasible.empty()) continue;
            std::vector<const Candidate*> starts;
            const int count = std::min<int>(6, feasible.size());
            for (int i = 0; i < count; ++i) {
                starts.push_back(
                    feasible[
                        std::size_t(i) * (feasible.size() - 1)
                        / std::max(1, count - 1)
                    ]
                );
            }
            const Objective objective{MoveObjective::Length, cap};
            for (const Candidate* start : starts) {
                Parent tree = component_exchange_descent(
                    start->parent, w, objective, std::min(24, n + 4)
                );
                tree = reparent_descent(
                    std::move(tree), w, objective, std::min(48, 2 * n)
                );
                add_candidate(
                    candidates, seen, "cap-intensification",
                    depth_label_compress(std::move(tree), w), w
                );
            }
        }
        std::set<i128> beam_caps;
        for (std::size_t i = 1; i < cap_seed_frontier.size(); ++i) {
            const i128 low = cap_seed_frontier[i].radius;
            const i128 high = cap_seed_frontier[i - 1].radius;
            if (high <= low) continue;
            beam_caps.insert(low + (high - low) / 3);
            beam_caps.insert(low + (high - low) * 2 / 3);
        }
        std::vector<Parent> beam_starts;
        for (const Candidate& candidate : cap_seed_frontier) {
            beam_starts.push_back(candidate.parent);
        }
        for (i128 cap : beam_caps) {
            for (Parent tree : cap_component_beam(
                     beam_starts, w, cap,
                     centered_enabled
                         ? RCRST_QUALITY_CAP_BEAM_WIDTH
                         : std::min(
                               deep_companion_geometry
                                   ? RCRST_COMPANION_CAP_BEAM_WIDTH
                                   : RCRST_COMPANION_SHALLOW_CAP_BEAM_WIDTH,
                               RCRST_QUALITY_CAP_BEAM_WIDTH
                           ),
                     centered_enabled
                         ? RCRST_QUALITY_CAP_BEAM_DEPTH
                         : std::min(
                               deep_companion_geometry
                                   ? RCRST_COMPANION_CAP_BEAM_DEPTH
                                   : RCRST_COMPANION_SHALLOW_CAP_BEAM_DEPTH,
                               RCRST_QUALITY_CAP_BEAM_DEPTH
                           )
                 )) {
                add_candidate(
                    candidates, seen, "cap-component-beam",
                    std::move(tree), w
                );
            }
            std::vector<const Candidate*> feasible;
            for (const Candidate& candidate : cap_seed_frontier) {
                if (candidate.radius <= cap) feasible.push_back(&candidate);
            }
            std::sort(
                feasible.begin(), feasible.end(),
                [&](const Candidate* a, const Candidate* b) {
                    return std::make_tuple(
                               cap - a->radius, a->length, a->radius, a->parent
                           ) <
                           std::make_tuple(
                               cap - b->radius, b->length, b->radius, b->parent
                           );
                }
            );
            if (feasible.size() > 4) feasible.resize(4);
            const Objective objective{MoveObjective::Length, cap};
            for (const Candidate* seed : feasible) {
                for (Parent mutation : cut_diverse_cap_mutations(
                         seed->parent, w, cap, 2
                     )) {
                    Parent tree = component_exchange_descent(
                        std::move(mutation), w, objective, std::min(18, n + 2)
                    );
                    tree = reparent_descent(
                        std::move(tree), w, objective, std::min(32, n + 2)
                    );
                    add_candidate(
                        candidates, seen, "cut-diverse-cap-repair",
                        depth_label_compress(std::move(tree), w), w
                    );
                }
            }
        }
#endif
    }

#ifndef RCRST_ABLATE_EXACT_SMALL
    if (mode == Mode::Quality && n <= 8) {
        for (Parent parent : prufer_frontier(w)) {
            add_candidate(candidates, seen, "exact-prufer", std::move(parent), w);
        }
    }
#endif

#ifndef RCRST_ABLATE_CENTERED
    // Centered candidates are valuable for coverage, but their presence also
    // changes which nondominated seeds receive deep search.  For the moderate
    // small tier, union a complete centerless basin while remaining below the
    // per-instance quality budget.  The recursive branch cannot recurse again.
    if (
        companion_enabled && mode == Mode::Quality &&
        centered_enabled && n >= 26 && n <= 30
    ) {
        for (Candidate alternative :
             solve(
                 points, max_trees, mode, nullptr, false,
                 multibasin_trial_budget, companion_enabled
             )) {
            add_candidate(
                candidates, seen, "centerless-basin",
                std::move(alternative.parent), w
            );
        }
    }
#endif
#endif

    const auto search_done = SteadyClock::now();
    auto portfolio = select_portfolio(candidates, max_trees);
    const auto filtering_done = SteadyClock::now();
    if (timings) {
        timings->preprocessing_ms =
            elapsed_ms(preprocessing_started, preprocessing_done);
        timings->anchors_ms = elapsed_ms(preprocessing_done, anchors_done);
        timings->search_ms = elapsed_ms(anchors_done, search_done);
        timings->filtering_ms = elapsed_ms(search_done, filtering_done);
        timings->raw_candidates = candidates.size();
        timings->returned_trees = portfolio.size();
    }
    return portfolio;
}

Mode parse_mode(int argc, char** argv) {
    Mode mode = Mode::Balanced;
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::string_view(argv[i]) != "--mode") continue;
        const std::string_view value(argv[++i]);
        if (value == "fast") mode = Mode::Fast;
        else if (value == "balanced") mode = Mode::Balanced;
        else if (value == "quality") mode = Mode::Quality;
        else if (value == "provably-good") mode = Mode::ProvablyGood;
        else throw std::runtime_error("invalid mode");
    }
    return mode;
}

void write_output(const std::vector<Candidate>& portfolio) {
    std::cout << "{\"trees\":[";
    for (std::size_t i = 0; i < portfolio.size(); ++i) {
        if (i) std::cout << ',';
        std::cout << "{\"tag\":\"" << portfolio[i].tag << "\",\"parent\":[";
        for (std::size_t v = 0; v < portfolio[i].parent.size(); ++v) {
            if (v) std::cout << ',';
            std::cout << portfolio[i].parent[v];
        }
        std::cout << "]}";
    }
    std::cout << "]}\n";
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const Mode mode = parse_mode(argc, argv);
        bool diagnostics = false;
        for (int i = 1; i < argc; ++i) {
            diagnostics =
                diagnostics || std::string_view(argv[i]) == "--diagnostics";
        }
        const auto parsing_started = SteadyClock::now();
        std::ostringstream buffer;
        buffer << std::cin.rdbuf();
        Request request = JsonReader(buffer.str()).request();
        const auto parsing_done = SteadyClock::now();
        if (request.wide_coordinate) {
            if (mode == Mode::ProvablyGood) {
                throw std::runtime_error(
                    "provably-good requires signed-64-bit coordinates"
                );
            }
            Candidate fallback;
            fallback.tag = "wide-coordinate-star";
            fallback.parent = star_tree(static_cast<int>(request.points.size()));
            const auto serialization_started = SteadyClock::now();
            write_output({fallback});
            const auto serialization_done = SteadyClock::now();
            if (diagnostics) {
                std::cerr
                    << "{\"n\":" << request.points.size()
                    << ",\"parsing_ms\":"
                    << elapsed_ms(parsing_started, parsing_done)
                    << ",\"preprocessing_ms\":0,\"anchors_ms\":0"
                    << ",\"search_ms\":0,\"filtering_ms\":0"
                    << ",\"serialization_ms\":"
                    << elapsed_ms(serialization_started, serialization_done)
                    << ",\"raw_candidates\":1,\"returned_trees\":1}\n";
            }
            return 0;
        }
        std::set<std::pair<std::int64_t, std::int64_t>> distinct;
        for (const Point& point : request.points) {
            if (!distinct.emplace(point.x, point.y).second) {
                throw std::runtime_error("duplicate terminal");
            }
        }
        PhaseTimings timings;
        std::vector<Candidate> portfolio;
        if (mode == Mode::ProvablyGood) {
            portfolio = solve_provably_good(
                request.points, request.max_trees,
                diagnostics ? &timings : nullptr
            );
        } else if (mode == Mode::Fast) {
            // The former balanced policy stayed well below the latency target
            // while strictly covering the old public fast policy, so expose
            // it as the production fast tier.
            portfolio = solve(
                request.points, request.max_trees, Mode::Balanced,
                diagnostics ? &timings : nullptr
            );
        } else if (mode == Mode::Balanced) {
            if (
                request.points.size() <=
                static_cast<std::size_t>(QUALITY_EXHAUSTIVE_N)
            ) {
                portfolio = solve(
                    request.points, request.max_trees, Mode::Quality,
                    diagnostics ? &timings : nullptr,
                    true, RCRST_BALANCED_BASIN_TRIALS, false
                );
            } else {
                portfolio = solve(
                    request.points, request.max_trees, Mode::Balanced,
                    diagnostics ? &timings : nullptr
                );
            }
        } else {
            portfolio = solve(
                request.points, request.max_trees, mode,
                diagnostics ? &timings : nullptr
            );
        }
        if (portfolio.empty()) throw std::runtime_error("empty portfolio");
        if (mode == Mode::ProvablyGood) {
            verify_provably_good_portfolio(
                request.points, portfolio, request.max_trees
            );
        }
        const auto serialization_started = SteadyClock::now();
        write_output(portfolio);
        const auto serialization_done = SteadyClock::now();
        if (diagnostics) {
            std::cerr
                << "{\"n\":" << request.points.size()
                << ",\"parsing_ms\":" << elapsed_ms(parsing_started, parsing_done)
                << ",\"preprocessing_ms\":" << timings.preprocessing_ms
                << ",\"anchors_ms\":" << timings.anchors_ms
                << ",\"search_ms\":" << timings.search_ms
                << ",\"filtering_ms\":" << timings.filtering_ms
                << ",\"serialization_ms\":"
                << elapsed_ms(serialization_started, serialization_done)
                << ",\"raw_candidates\":" << timings.raw_candidates
                << ",\"returned_trees\":" << timings.returned_trees
                << "}\n";
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "rcrst: " << error.what() << '\n';
        return 2;
    }
}
