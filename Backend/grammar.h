#pragma once
#include <string>
#include <vector>
#include <map>

typedef std::vector<std::string> Prod; // empty vector = epsilon

struct Grammar
{
    std::vector<std::string> order; // nonterminal order
    std::map<std::string, std::vector<Prod>> prods;
    std::string error;
};

struct TransformResult
{
    Grammar grammar;
    std::vector<std::string> steps;
    bool changed = false;
};

Grammar parseGrammar(const std::string &text);
std::string joinStr(const std::vector<std::string> &v, const std::string &sep);
std::string prodToString(const Prod &p);
std::string ruleToString(const std::string &lhs, const std::vector<Prod> &ps);
std::string grammarToString(const Grammar &g);
std::string uniqueName(const Grammar &g, const std::string &base);
void addUnique(std::vector<Prod> &v, const Prod &p);