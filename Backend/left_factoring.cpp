#include "left_factoring.h"
#include <set>

using namespace std;

TransformResult leftFactor(const Grammar &in)
{
    TransformResult R;
    R.grammar = in;
    Grammar &g = R.grammar;

    int guard = 0;
    bool again = true;

    while (again && guard++ < 500)
    {
        again = false;

        for (size_t idx = 0; idx < g.order.size() && !again; idx++)
        {
            const string A = g.order[idx];
            vector<Prod> ps = g.prods[A];

            // prothom symbol onujayi group
            map<string, vector<size_t>> groups;
            for (size_t k = 0; k < ps.size(); k++)
                if (!ps[k].empty())
                    groups[ps[k][0]].push_back(k);

            for (auto &kv : groups)
            {
                if (kv.second.size() < 2)
                    continue;

                // longest common prefix
                Prod prefix = ps[kv.second[0]];
                for (size_t t = 1; t < kv.second.size(); t++)
                {
                    const Prod &q = ps[kv.second[t]];
                    size_t m = 0;
                    while (m < prefix.size() && m < q.size() && prefix[m] == q[m])
                        m++;
                    prefix.resize(m);
                }

                string Anew = uniqueName(g, A);
                set<size_t> inGroup(kv.second.begin(), kv.second.end());
                vector<Prod> keep, suffixes;
                vector<string> groupText;
                bool placed = false;

                for (size_t k = 0; k < ps.size(); k++)
                {
                    if (inGroup.count(k))
                    {
                        groupText.push_back(prodToString(ps[k]));
                        if (!placed)
                        {
                            Prod np = prefix;
                            np.push_back(Anew);
                            keep.push_back(np);
                            placed = true;
                        }
                        Prod suf(ps[k].begin() + prefix.size(), ps[k].end());
                        addUnique(suffixes, suf);
                    }
                    else
                    {
                        keep.push_back(ps[k]);
                    }
                }

                R.steps.push_back("[" + A + "] Common prefix \"" + joinStr(prefix, " ") +
                                  "\" found in:  " + joinStr(groupText, " | "));

                g.prods[A] = keep;
                g.prods[Anew] = suffixes;
                g.order.insert(g.order.begin() + idx + 1, Anew);

                R.steps.push_back("[" + A + "] Rewrite:  " + ruleToString(A, keep) +
                                  "   ;   " + ruleToString(Anew, suffixes));

                R.changed = true;
                again = true;
                break;
            }
        }
    }

    if (!R.changed)
        R.steps.push_back("No common prefix found. Grammar is already left-factored.");
    else
        R.steps.push_back("No more common prefixes. Done.");
    return R;
}