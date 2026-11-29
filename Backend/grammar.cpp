#include "grammar.h"
#include <sstream>
#include <cctype>

using namespace std;

string joinStr(const vector<string> &v, const string &sep)
{
    string s;
    for (size_t i = 0; i < v.size(); i++)
    {
        if (i)
            s += sep;
        s += v[i];
    }
    return s;
}

static string trim(const string &s)
{
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos)
        return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

static bool isEps(const string &s)
{
    return s == "ε" || s == "eps" || s == "epsilon" || s == "lambda" ||
           s == "@" || s == "#";
}

void addUnique(vector<Prod> &v, const Prod &p)
{
    for (auto &x : v)
        if (x == p)
            return;
    v.push_back(p);
}

string prodToString(const Prod &p)
{
    return p.empty() ? "ε" : joinStr(p, " ");
}

string ruleToString(const string &lhs, const vector<Prod> &ps)
{
    vector<string> parts;
    for (auto &p : ps)
        parts.push_back(prodToString(p));
    return lhs + " -> " + joinStr(parts, " | ");
}

string grammarToString(const Grammar &g)
{
    string s;
    for (auto &nt : g.order)
    {
        auto it = g.prods.find(nt);
        if (it == g.prods.end())
            continue;
        s += ruleToString(nt, it->second) + "\n";
    }
    return s;
}

string uniqueName(const Grammar &g, const string &base)
{
    string name = base + "'";
    while (g.prods.count(name))
        name += "'";
    return name;
}

// ek ta chunk (space chara ongsho) ke symbol e bhag kora
static Prod tokenizeChunk(const string &chunk, const vector<string> &nts)
{
    Prod out;
    size_t i = 0, n = chunk.size();
    while (i < n)
    {
        size_t best = 0;
        for (auto &nt : nts)
            if (nt.size() > best && chunk.compare(i, nt.size(), nt) == 0)
                best = nt.size();
        if (best)
        {
            out.push_back(chunk.substr(i, best));
            i += best;
            continue;
        }
        unsigned char c = chunk[i];
        if (isalnum(c) || c == '_')
        {
            size_t j = i;
            while (j < n && (isalnum((unsigned char)chunk[j]) || chunk[j] == '_'))
            {
                j++;
                bool ntHere = false;
                for (auto &s : nts)
                    if (chunk.compare(j, s.size(), s) == 0)
                    {
                        ntHere = true;
                        break;
                    }
                if (ntHere)
                    break;
            }
            out.push_back(chunk.substr(i, j - i));
            i = j;
        }
        else if (c >= 0x80)
        { // UTF-8 symbol
            size_t j = i + 1;
            while (j < n && (((unsigned char)chunk[j]) & 0xC0) == 0x80)
                j++;
            out.push_back(chunk.substr(i, j - i));
            i = j;
        }
        else
        {
            out.push_back(string(1, chunk[i]));
            i++;
        }
    }
    return out;
}

Grammar parseGrammar(const string &text)
{
    Grammar g;
    vector<pair<string, string>> rules;
    istringstream in(text);
    string line, last;
    int ln = 0;

    while (getline(in, line))
    {
        ln++;
        line = trim(line);
        if (line.empty() || line.compare(0, 2, "//") == 0)
            continue;

        size_t alen = 2;
        size_t pos = line.find("->");
        if (pos == string::npos)
        {
            pos = line.find("::=");
            alen = 3;
        }
        if (pos == string::npos)
        {
            pos = line.find("\xE2\x86\x92");
            alen = 3;
        } // →

        string lhs, rhs;
        if (pos == string::npos)
        {
            if (line[0] == '|' && !last.empty())
            {
                lhs = last;
                rhs = line.substr(1);
            }
            else
            {
                g.error = "Line " + to_string(ln) + ": '->' not found";
                return g;
            }
        }
        else
        {
            lhs = trim(line.substr(0, pos));
            rhs = line.substr(pos + alen);
            if (lhs.empty() || lhs.find_first_of(" \t") != string::npos)
            {
                g.error = "Line " + to_string(ln) + ": invalid left side";
                return g;
            }
            last = lhs;
        }
        if (!g.prods.count(lhs))
        {
            g.order.push_back(lhs);
            g.prods[lhs];
        }
        rules.push_back({lhs, rhs});
    }

    if (g.order.empty())
    {
        g.error = "No productions found";
        return g;
    }

    for (auto &r : rules)
    {
        vector<string> alts;
        string cur;
        for (char ch : r.second)
        {
            if (ch == '|')
            {
                alts.push_back(cur);
                cur.clear();
            }
            else
                cur += ch;
        }
        alts.push_back(cur);

        for (auto &alt : alts)
        {
            Prod prod;
            istringstream ss(alt);
            string chunk;
            while (ss >> chunk)
            {
                if (isEps(chunk))
                    continue;
                Prod t = tokenizeChunk(chunk, g.order);
                prod.insert(prod.end(), t.begin(), t.end());
            }
            addUnique(g.prods[r.first], prod);
        }
    }
    return g;
}