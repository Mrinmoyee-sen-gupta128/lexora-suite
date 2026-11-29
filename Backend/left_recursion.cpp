#include "left_recursion.h"

using namespace std;

static string listToString(const vector<Prod> &v)
{
    vector<string> parts;
    for (auto &p : v)
        parts.push_back(prodToString(p));
    return "{ " + joinStr(parts, ", ") + " }";
}

TransformResult removeLeftRecursion(const Grammar &in)
{
    TransformResult R;
    R.grammar = in;
    Grammar &g = R.grammar;

    const vector<string> original = in.order;
    size_t n = original.size();
    R.steps.push_back("Nonterminal order: " + joinStr(original, ", "));

    for (size_t i = 0; i < n; i++)
    {
        const string Ai = original[i];

        // ---- Step 1: Aj (j < i) substitute kora ----
        for (size_t j = 0; j < i; j++)
        {
            const string Aj = original[j];
            vector<Prod> newP;
            bool did = false;
            for (auto &p : g.prods[Ai])
            {
                if (!p.empty() && p[0] == Aj)
                {
                    did = true;
                    for (auto &d : g.prods[Aj])
                    {
                        Prod np = d;
                        np.insert(np.end(), p.begin() + 1, p.end());
                        addUnique(newP, np);
                    }
                }
                else
                {
                    addUnique(newP, p);
                }
            }
            if (did)
            {
                g.prods[Ai] = newP;
                R.changed = true;
                R.steps.push_back("[" + Ai + "] Substitute " + Aj + " into " + Ai +
                                  ":  " + ruleToString(Ai, newP));
            }
        }

        // ---- Step 2: direct left recursion remove ----
        vector<Prod> alphas, betas;
        bool selfLoop = false;
        for (auto &p : g.prods[Ai])
        {
            if (!p.empty() && p[0] == Ai)
            {
                if (p.size() > 1)
                    alphas.push_back(Prod(p.begin() + 1, p.end()));
                else
                    selfLoop = true; // A -> A (useless)
            }
            else
            {
                betas.push_back(p);
            }
        }

        if (alphas.empty())
        {
            if (selfLoop)
            {
                g.prods[Ai] = betas;
                R.changed = true;
                R.steps.push_back("[" + Ai + "] Removed useless production " + Ai + " -> " + Ai);
            }
            else
            {
                R.steps.push_back("[" + Ai + "] No left recursion");
            }
            continue;
        }

        if (betas.empty())
        {
            R.steps.push_back("[" + Ai + "] Only left-recursive productions exist, cannot eliminate (skipped)");
            continue;
        }

        R.steps.push_back("[" + Ai + "] Direct left recursion found: " + Ai + " -> " + Ai +
                          " α | β   with   α = " + listToString(alphas) +
                          ",  β = " + listToString(betas));

        string Anew = uniqueName(g, Ai);
        vector<Prod> A1, A2;
        for (auto &b : betas)
        {
            Prod np = b;
            np.push_back(Anew);
            addUnique(A1, np);
        }
        for (auto &a : alphas)
        {
            Prod np = a;
            np.push_back(Anew);
            addUnique(A2, np);
        }
        A2.push_back(Prod()); // epsilon

        g.prods[Ai] = A1;
        g.prods[Anew] = A2;
        for (size_t k = 0; k < g.order.size(); k++)
            if (g.order[k] == Ai)
            {
                g.order.insert(g.order.begin() + k + 1, Anew);
                break;
            }

        R.changed = true;
        R.steps.push_back("[" + Ai + "] Rewrite:  " + ruleToString(Ai, A1) + "   ;   " +
                          ruleToString(Anew, A2));
    }

    if (!R.changed)
        R.steps.push_back("Grammar has no left recursion.");
    return R;
}