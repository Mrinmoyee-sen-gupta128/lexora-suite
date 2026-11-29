#include "ll1_table.h"
#include <set>

using namespace std;

LL1Result buildLL1(const Grammar &g, const FFResult &ff)
{
    LL1Result R;
    R.nonterminals = g.order;

    set<string> terms;
    for (auto &A : g.order)
        for (auto &p : g.prods.at(A))
            for (auto &s : p)
                if (!g.prods.count(s))
                    terms.insert(s);
    R.terminals.assign(terms.begin(), terms.end());
    R.terminals.push_back(END_SYM);

    for (auto &A : g.order)
        for (auto &p : g.prods.at(A))
        {
            set<string> f = firstOfSeq(p, 0, g, ff.first);
            bool eps = false;
            for (auto &a : f)
            {
                if (a == EPS_SYM)
                {
                    eps = true;
                    continue;
                }
                addUnique(R.table[A][a], p);
            }
            if (eps)
            {
                for (auto &b : ff.follow.at(A))
                    addUnique(R.table[A][b], p);
            }
        }

    for (auto &A : g.order)
    {
        auto it = R.table.find(A);
        if (it == R.table.end())
            continue;
        for (auto &cell : it->second)
        {
            if (cell.second.size() > 1)
            {
                R.isLL1 = false;
                vector<string> ps;
                for (auto &p : cell.second)
                    ps.push_back(ruleToString(A, vector<Prod>{p}));
                R.conflicts.push_back("M[" + A + ", " + cell.first + "] : " + joinStr(ps, "   vs   "));
            }
        }
    }
    return R;
}

static string stackStr(const vector<string> &st)
{ // top bamdike
    string s;
    for (int i = (int)st.size() - 1; i >= 0; i--)
    {
        if (!s.empty())
            s += " ";
        s += st[i];
    }
    return s;
}

static string inputStr(const vector<string> &in, size_t pos)
{
    string s;
    for (size_t i = pos; i < in.size(); i++)
    {
        if (!s.empty())
            s += " ";
        s += in[i];
    }
    return s;
}

ParseResult parseString(const Grammar &g, const LL1Result &t, const vector<string> &tokens)
{
    ParseResult R;
    vector<string> in = tokens;
    in.push_back(END_SYM);
    vector<string> st = {END_SYM, g.order[0]};
    size_t pos = 0;
    int guard = 0;

    while (guard++ < 5000)
    {
        string X = st.back();
        string a = in[pos];
        ParseStep step{stackStr(st), inputStr(in, pos), ""};

        if (X == END_SYM)
        {
            if (a == END_SYM)
            {
                step.action = "Accept";
                R.accepted = true;
            }
            else
            {
                step.action = "Error: input ekhono baki ache";
                R.error = "Extra input '" + a + "'";
            }
            R.trace.push_back(step);
            return R;
        }

        if (!g.prods.count(X))
        { // terminal
            if (X == a)
            {
                step.action = "Match " + X;
                R.trace.push_back(step);
                st.pop_back();
                pos++;
            }
            else
            {
                step.action = "Error: expected '" + X + "' but found '" + a + "'";
                R.error = "Expected '" + X + "' but found '" + a + "'";
                R.trace.push_back(step);
                return R;
            }
            continue;
        }

        // nonterminal
        auto it = t.table.find(X);
        const vector<Prod> *cell = nullptr;
        if (it != t.table.end())
        {
            auto c = it->second.find(a);
            if (c != it->second.end() && !c->second.empty())
                cell = &c->second;
        }
        if (!cell)
        {
            step.action = "Error: M[" + X + ", " + a + "] khali";
            R.error = "No table entry M[" + X + ", " + a + "]";
            R.trace.push_back(step);
            return R;
        }

        Prod p = (*cell)[0];
        step.action = "Output " + ruleToString(X, vector<Prod>{p}) +
                      (cell->size() > 1 ? "   (conflict, prothom production nilam)" : "");
        R.trace.push_back(step);
        st.pop_back();
        for (int i = (int)p.size() - 1; i >= 0; i--)
            st.push_back(p[i]);
    }

    R.error = "Step limit exceeded";
    return R;
}