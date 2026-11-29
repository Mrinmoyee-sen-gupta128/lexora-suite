#pragma once
#include "first_follow.h"

struct LL1Result
{
    std::vector<std::string> terminals; // last e $
    std::vector<std::string> nonterminals;
    std::map<std::string, std::map<std::string, std::vector<Prod>>> table;
    std::vector<std::string> conflicts;
    bool isLL1 = true;
};

struct ParseStep
{
    std::string stack, input, action;
};

struct ParseResult
{
    bool accepted = false;
    std::vector<ParseStep> trace;
    std::string error;
};

LL1Result buildLL1(const Grammar &g, const FFResult &ff);
ParseResult parseString(const Grammar &g, const LL1Result &t, const std::vector<std::string> &input);