#pragma once
#include "grammar.h"
#include <set>
#include <map>
#include <string>
#include <vector>

static const std::string EPS_SYM = "ε";
static const std::string END_SYM = "$";

struct FFResult
{
    std::map<std::string, std::set<std::string>> first, follow;
    std::set<std::string> nullable;
    std::vector<std::string> steps;
    std::string startSymbol;
};

FFResult computeFirstFollow(const Grammar &g);

// production er ekta ongsho (from index theke) er FIRST. Sob nullable hole ε thakbe.
std::set<std::string> firstOfSeq(const Prod &seq, size_t from, const Grammar &g,
                                 const std::map<std::string, std::set<std::string>> &first);