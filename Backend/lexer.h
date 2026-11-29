#pragma once
#include <string>
#include <vector>

struct Token
{
    int line;
    std::string lexeme;
    std::string type;
};
struct LexError
{
    int line;
    std::string message;
};
struct Symbol
{
    std::string name, type, kind;
    int line;
    std::string scope;
};

struct LexResult
{
    std::vector<Token> tokens;
    std::vector<LexError> errors;
    std::vector<Symbol> symbols;
};

LexResult tokenize(const std::string &code);