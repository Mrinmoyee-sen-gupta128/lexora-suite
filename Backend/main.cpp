#include "httplib.h"
#include "json.hpp"
#include "comment_remover.h"
#include "lexer.h"
#include "grammar.h"
#include "left_recursion.h"
#include "left_factoring.h"
#include "first_follow.h"
#include "ll1_table.h"
#include <iostream>
#include <map>
#include <sstream>

using json = nlohmann::json;

static void sendJson(httplib::Response &res, const json &j)
{
    res.set_content(j.dump(-1, ' ', false, json::error_handler_t::replace),
                    "application/json");
}

static void grammarRoute(const httplib::Request &req, httplib::Response &res, bool factoring)
{
    try
    {
        json in = json::parse(req.body);
        std::string text = in.value("grammar", "");
        Grammar g = parseGrammar(text);
        if (!g.error.empty())
        {
            sendJson(res, {{"error", g.error}});
            return;
        }
        TransformResult r = factoring ? leftFactor(g) : removeLeftRecursion(g);
        sendJson(res, {{"result", grammarToString(r.grammar)},
                       {"steps", r.steps},
                       {"changed", r.changed}});
    }
    catch (...)
    {
        res.status = 400;
        sendJson(res, {{"error", "Invalid request"}});
    }
}

static json setToJson(const std::set<std::string> &s)
{
    return json(std::vector<std::string>(s.begin(), s.end()));
}

static json tableToJson(const Grammar &g, const LL1Result &t)
{
    json table = json::object();
    for (auto &nt : t.nonterminals)
    {
        json row = json::object();
        auto it = t.table.find(nt);
        if (it != t.table.end())
        {
            for (auto &cell : it->second)
            {
                json arr = json::array();
                for (auto &p : cell.second)
                    arr.push_back(ruleToString(nt, std::vector<Prod>{p}));
                row[cell.first] = arr;
            }
        }
        table[nt] = row;
    }
    return table;
}

int main()
{
    httplib::Server svr;

    svr.set_mount_point("/", "../Frontend");

    // ---- Comment Remover ----
    svr.Post("/api/remove-comments",
             [](const httplib::Request &req, httplib::Response &res)
             {
                 try
                 {
                     json in = json::parse(req.body);
                     std::string code = in.value("code", "");
                     sendJson(res, {{"result", removeComments(code)}});
                 }
                 catch (...)
                 {
                     res.status = 400;
                     sendJson(res, {{"error", "Invalid request"}});
                 }
             });

    // ---- Lexer + Symbol Table ----
    svr.Post("/api/lexer",
             [](const httplib::Request &req, httplib::Response &res)
             {
                 try
                 {
                     json in = json::parse(req.body);
                     std::string code = in.value("code", "");
                     bool strip = in.value("removeComments", true);
                     if (strip)
                         code = removeComments(code);

                     LexResult r = tokenize(code);

                     json tokens = json::array(), errors = json::array(), symbols = json::array();
                     std::map<std::string, int> counts;

                     for (auto &t : r.tokens)
                     {
                         tokens.push_back({{"line", t.line}, {"lexeme", t.lexeme}, {"type", t.type}});
                         counts[t.type]++;
                     }
                     for (auto &e : r.errors)
                         errors.push_back({{"line", e.line}, {"message", e.message}});
                     for (auto &s : r.symbols)
                         symbols.push_back({{"name", s.name}, {"type", s.type}, {"kind", s.kind}, {"line", s.line}, {"scope", s.scope}});

                     json cj = json::object();
                     for (auto &kv : counts)
                         cj[kv.first] = kv.second;

                     sendJson(res, {{"tokens", tokens}, {"errors", errors}, {"symbols", symbols}, {"counts", cj}, {"total", (int)r.tokens.size()}});
                 }
                 catch (...)
                 {
                     res.status = 400;
                     sendJson(res, {{"error", "Invalid request"}});
                 }
             });

    // ---- Left Recursion ----
    svr.Post("/api/left-recursion",
             [](const httplib::Request &req, httplib::Response &res)
             {
                 grammarRoute(req, res, false);
             });

    // ---- Left Factoring ----
    svr.Post("/api/left-factoring",
             [](const httplib::Request &req, httplib::Response &res)
             {
                 grammarRoute(req, res, true);
             });

    // ---- FIRST & FOLLOW ----
    svr.Post("/api/first-follow",
             [](const httplib::Request &req, httplib::Response &res)
             {
                 try
                 {
                     json in = json::parse(req.body);
                     Grammar g = parseGrammar(in.value("grammar", ""));
                     if (!g.error.empty())
                     {
                         sendJson(res, {{"error", g.error}});
                         return;
                     }
                     FFResult ff = computeFirstFollow(g);

                     json rows = json::array();
                     for (auto &nt : g.order)
                         rows.push_back({{"nt", nt},
                                         {"nullable", ff.nullable.count(nt) > 0},
                                         {"first", setToJson(ff.first[nt])},
                                         {"follow", setToJson(ff.follow[nt])}});
                     sendJson(res, {{"rows", rows}, {"steps", ff.steps}, {"start", ff.startSymbol}});
                 }
                 catch (...)
                 {
                     res.status = 400;
                     sendJson(res, {{"error", "Invalid request"}});
                 }
             });

    // ---- LL(1) Table ----
    svr.Post("/api/ll1-table",
             [](const httplib::Request &req, httplib::Response &res)
             {
                 try
                 {
                     json in = json::parse(req.body);
                     Grammar g = parseGrammar(in.value("grammar", ""));
                     if (!g.error.empty())
                     {
                         sendJson(res, {{"error", g.error}});
                         return;
                     }
                     FFResult ff = computeFirstFollow(g);
                     LL1Result t = buildLL1(g, ff);
                     sendJson(res, {{"terminals", t.terminals},
                                    {"nonterminals", t.nonterminals},
                                    {"table", tableToJson(g, t)},
                                    {"isLL1", t.isLL1},
                                    {"conflicts", t.conflicts}});
                 }
                 catch (...)
                 {
                     res.status = 400;
                     sendJson(res, {{"error", "Invalid request"}});
                 }
             });

    // ---- String Parser (bonus) ----
    svr.Post("/api/parse-string",
             [](const httplib::Request &req, httplib::Response &res)
             {
                 try
                 {
                     json in = json::parse(req.body);
                     Grammar g = parseGrammar(in.value("grammar", ""));
                     if (!g.error.empty())
                     {
                         sendJson(res, {{"error", g.error}});
                         return;
                     }
                     FFResult ff = computeFirstFollow(g);
                     LL1Result t = buildLL1(g, ff);

                     std::vector<std::string> tokens;
                     std::istringstream ss(in.value("input", ""));
                     std::string w;
                     while (ss >> w)
                         tokens.push_back(w);

                     ParseResult pr = parseString(g, t, tokens);
                     json trace = json::array();
                     for (auto &s : pr.trace)
                         trace.push_back({{"stack", s.stack}, {"input", s.input}, {"action", s.action}});
                     sendJson(res, {{"accepted", pr.accepted}, {"trace", trace}, {"error", pr.error}, {"isLL1", t.isLL1}});
                 }
                 catch (...)
                 {
                     res.status = 400;
                     sendJson(res, {{"error", "Invalid request"}});
                 }
             });

    std::cout << "Lexora Suite running at http://localhost:8080\n";
    svr.listen("localhost", 8080);
}