#include "first_follow.h"

using namespace std;

static bool isNT(const Grammar &g, const string &s) { return g.prods.count(s) > 0; }

static string setStr(const set<string> &s)
{
    vector<string> v(s.begin(), s.end());
    return "{ " + joinStr(v, ", ") + " }";
}

set<string> firstOfSeq(const Prod &seq, size_t from, const Grammar &g,
                       const map<string, set<string>> &first)
{
    set<string> res;
    bool allNullable = true;
    for (size_t i = from; i < seq.size(); i++)
    {
        const string &X = seq[i];
        if (!isNT(g, X))
        { // terminal
            res.insert(X);
            allNullable = false;
            break;
        }
        bool hasEps = false;
        auto it = first.find(X);
        if (it != first.end())
        {
            for (auto &s : it->second)
            {
                if (s == EPS_SYM)
                    hasEps = true;
                else
                    res.insert(s);
            }
        }
        if (!hasEps)
        {
            allNullable = false;
            break;
        }
    }
    if (allNullable)
        res.insert(EPS_SYM);
    return res;
}

FFResult computeFirstFollow(const Grammar &g)
{
    FFResult R;
    R.startSymbol = g.order[0];
    for (auto &nt : g.order)
    {
        R.first[nt];
        R.follow[nt];
    }

    R.steps.push_back("FIRST rule: terminal a hole FIRST(a) = {a}. A -> ε hole ε add hobe. "
                      "A -> X1 X2 ... hole FIRST(X1) (ε bade) add hobe, X1 nullable hole X2 er FIRST o, "
                      "shob nullable hole ε.");

    // ---------- FIRST ----------
    bool changed = true;
    int pass = 0;
    while (changed)
    {
        changed = false;
        pass++;
        for (auto &A : g.order)
            for (auto &p : g.prods.at(A))
            {
                set<string> f = firstOfSeq(p, 0, g, R.first);
                for (auto &s : f)
                    if (R.first[A].insert(s).second)
                        changed = true;
            }
        vector<string> parts;
        for (auto &A : g.order)
            parts.push_back("FIRST(" + A + ") = " + setStr(R.first[A]));
        R.steps.push_back("FIRST pass " + to_string(pass) + (changed ? "" : " (no change, FIRST done)") +
                          ":  " + joinStr(parts, " ; "));
    }

    for (auto &A : g.order)
        if (R.first[A].count(EPS_SYM))
            R.nullable.insert(A);

    // ---------- FOLLOW ----------
    R.steps.push_back("FOLLOW rule: start symbol " + R.startSymbol + " e $ thake. "
                                                                     "A -> α B β hole FIRST(β) (ε bade) FOLLOW(B) e jay. "
                                                                     "β nullable (ba khali) hole FOLLOW(A) o FOLLOW(B) e jay.");
    R.follow[R.startSymbol].insert(END_SYM);

    changed = true;
    pass = 0;
    while (changed)
    {
        changed = false;
        pass++;
        for (auto &A : g.order)
            for (auto &p : g.prods.at(A))
                for (size_t i = 0; i < p.size(); i++)
                {
                    const string &B = p[i];
                    if (!isNT(g, B))
                        continue;
                    set<string> f = firstOfSeq(p, i + 1, g, R.first);
                    bool betaNullable = false;
                    for (auto &s : f)
                    {
                        if (s == EPS_SYM)
                            betaNullable = true;
                        else if (R.follow[B].insert(s).second)
                            changed = true;
                    }
                    if (betaNullable)
                    {
                        set<string> fa = R.follow[A]; // copy (A == B hole safe)
                        for (auto &s : fa)
                            if (R.follow[B].insert(s).second)
                                changed = true;
                    }
                }
        vector<string> parts;
        for (auto &A : g.order)
            parts.push_back("FOLLOW(" + A + ") = " + setStr(R.follow[A]));
        R.steps.push_back("FOLLOW pass " + to_string(pass) + (changed ? "" : " (no change, FOLLOW done)") +
                          ":  " + joinStr(parts, " ; "));
    }
    return R;
}