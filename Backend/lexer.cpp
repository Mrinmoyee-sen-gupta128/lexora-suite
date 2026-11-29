#include "lexer.h"
#include <set>
#include <cctype>

using namespace std;

static const set<string> KEYWORDS = {
    "auto", "break", "case", "char", "const", "continue", "default", "do", "double", "else",
    "enum", "extern", "float", "for", "goto", "if", "inline", "int", "long", "register",
    "return", "short", "signed", "sizeof", "static", "struct", "switch", "typedef", "union",
    "unsigned", "void", "volatile", "while", "bool", "class", "namespace", "using", "new",
    "delete", "this", "public", "private", "protected", "virtual", "template", "typename",
    "try", "catch", "throw", "true", "false", "nullptr", "friend", "operator", "constexpr"};

static const set<string> TYPE_KW = {
    "int", "float", "double", "char", "void", "long", "short", "unsigned", "signed",
    "bool", "auto", "string"};

static const vector<string> OPS3 = {"<<=", ">>=", "...", "->*"};
static const vector<string> OPS2 = {
    "==", "!=", "<=", ">=", "&&", "||", "++", "--", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=",
    "<<", ">>", "->", "::", ".*"};
static const string OPS1 = "+-*/%=<>!&|^~?:.";
static const string PUNCT = "(){}[];,";

static bool isIdStart(char c) { return isalpha((unsigned char)c) || c == '_'; }
static bool isIdChar(char c) { return isalnum((unsigned char)c) || c == '_'; }

// ---------- Symbol table builder ----------
static vector<Symbol> buildSymbols(const vector<Token> &t)
{
    vector<Symbol> syms;
    int braceDepth = 0, parenDepth = 0;
    string pendingFunc, currentFunc;
    bool declActive = false;
    string declType;
    int declParen = 0, declBrace = 0;

    auto scopeNow = [&]() -> string
    {
        if (braceDepth == 0)
        {
            if (!pendingFunc.empty() && parenDepth > 0)
                return pendingFunc;
            return "global";
        }
        return currentFunc.empty() ? "local" : currentFunc;
    };

    auto add = [&](const string &name, const string &type, const string &kind, int line)
    {
        string sc = scopeNow();
        for (auto &s : syms)
            if (s.name == name && s.scope == sc)
                return; // duplicate bad
        syms.push_back({name, type, kind, line, sc});
    };

    for (size_t i = 0; i < t.size(); i++)
    {
        const Token &tk = t[i];

        if (tk.type == "PUNCTUATOR" || tk.type == "OPERATOR")
        {
            const string &l = tk.lexeme;
            if (l == "{")
            {
                braceDepth++;
                if (braceDepth == 1 && !pendingFunc.empty())
                    currentFunc = pendingFunc;
                declActive = false;
            }
            else if (l == "}")
            {
                braceDepth--;
                if (braceDepth <= 0)
                {
                    braceDepth = 0;
                    currentFunc = "";
                    pendingFunc = "";
                }
            }
            else if (l == "(")
            {
                parenDepth++;
            }
            else if (l == ")")
            {
                parenDepth--;
                if (parenDepth < 0)
                    parenDepth = 0;
                if (parenDepth < declParen)
                    declActive = false;
            }
            else if (l == ";")
            {
                declActive = false;
                if (braceDepth == 0 && parenDepth == 0)
                    pendingFunc = "";
            }
            else if (l == ",")
            {
                // int a, b, c;  er jonno
                if (declActive && parenDepth == declParen && braceDepth == declBrace)
                {
                    size_t j = i + 1;
                    while (j < t.size() && (t[j].lexeme == "*" || t[j].lexeme == "&"))
                        j++;
                    if (j < t.size() && t[j].type == "IDENTIFIER")
                        add(t[j].lexeme, declType, "variable", t[j].line);
                }
            }
            continue;
        }

        if (TYPE_KW.count(tk.lexeme) && (tk.type == "KEYWORD" || tk.type == "IDENTIFIER"))
        {
            size_t j = i;
            string ty;
            while (j < t.size() && TYPE_KW.count(t[j].lexeme) &&
                   (t[j].type == "KEYWORD" || t[j].type == "IDENTIFIER"))
            {
                ty += (ty.empty() ? "" : " ") + t[j].lexeme;
                j++;
            }
            string base = ty;
            while (j < t.size() && (t[j].lexeme == "*" || t[j].lexeme == "&"))
            {
                ty += t[j].lexeme;
                j++;
            }
            if (j < t.size() && t[j].type == "IDENTIFIER")
            {
                bool isFunc = (j + 1 < t.size() && t[j + 1].lexeme == "(");
                add(t[j].lexeme, ty, isFunc ? "function" : "variable", t[j].line);
                if (isFunc && braceDepth == 0)
                    pendingFunc = t[j].lexeme;
                declActive = !isFunc;
                declType = base;
                declParen = parenDepth;
                declBrace = braceDepth;
                i = j;
            }
            else
            {
                i = j - 1;
            }
        }
    }
    return syms;
}

// ---------- Tokenizer ----------
LexResult tokenize(const string &code)
{
    LexResult R;
    size_t n = code.size(), i = 0;
    int line = 1;
    bool lineStart = true;

    while (i < n)
    {
        char c = code[i];

        if (c == '\n')
        {
            line++;
            lineStart = true;
            i++;
            continue;
        }
        if (isspace((unsigned char)c))
        {
            i++;
            continue;
        }

        // Preprocessor: line er shurute #
        if (lineStart && c == '#')
        {
            int startLine = line;
            size_t j = i;
            while (j < n && code[j] != '\n')
            {
                if (code[j] == '\\' && j + 1 < n && code[j + 1] == '\n')
                {
                    line++;
                    j += 2;
                    continue;
                }
                j++;
            }
            string lex = code.substr(i, j - i);
            while (!lex.empty() && isspace((unsigned char)lex.back()))
                lex.pop_back();
            R.tokens.push_back({startLine, lex, "PREPROCESSOR"});
            i = j;
            continue;
        }
        lineStart = false;

        // Identifier / Keyword
        if (isIdStart(c))
        {
            size_t j = i;
            while (j < n && isIdChar(code[j]))
                j++;
            string w = code.substr(i, j - i);
            R.tokens.push_back({line, w, KEYWORDS.count(w) ? "KEYWORD" : "IDENTIFIER"});
            i = j;
            continue;
        }

        // Number
        if (isdigit((unsigned char)c) || (c == '.' && isdigit((unsigned char)code[i + 1])))
        {
            size_t j = i;
            if (c == '0' && (code[i + 1] == 'x' || code[i + 1] == 'X'))
            {
                j += 2;
                while (j < n && isxdigit((unsigned char)code[j]))
                    j++;
            }
            else
            {
                while (j < n && isdigit((unsigned char)code[j]))
                    j++;
                if (code[j] == '.')
                {
                    j++;
                    while (j < n && isdigit((unsigned char)code[j]))
                        j++;
                }
                if (code[j] == 'e' || code[j] == 'E')
                {
                    size_t k = j + 1;
                    if (code[k] == '+' || code[k] == '-')
                        k++;
                    if (isdigit((unsigned char)code[k]))
                    {
                        j = k;
                        while (j < n && isdigit((unsigned char)code[j]))
                            j++;
                    }
                }
            }
            size_t numEnd = j;
            while (j < n && isIdChar(code[j]))
                j++; // suffix ba bhul identifier
            string suffix = code.substr(numEnd, j - numEnd);
            bool ok = true;
            for (char ch : suffix)
                if (string("uUlLfF").find(ch) == string::npos)
                    ok = false;
            string lex = code.substr(i, j - i);
            if (ok)
                R.tokens.push_back({line, lex, "NUMBER"});
            else
                R.errors.push_back({line, "Invalid number or identifier '" + lex + "'"});
            i = j;
            continue;
        }

        // String literal
        if (c == '"')
        {
            int startLine = line;
            size_t j = i + 1;
            bool closed = false;
            while (j < n)
            {
                if (code[j] == '\\' && j + 1 < n)
                {
                    if (code[j + 1] == '\n')
                        line++;
                    j += 2;
                    continue;
                }
                if (code[j] == '"')
                {
                    closed = true;
                    j++;
                    break;
                }
                if (code[j] == '\n')
                    break;
                j++;
            }
            if (closed)
                R.tokens.push_back({startLine, code.substr(i, j - i), "STRING"});
            else
                R.errors.push_back({startLine, "Unterminated string literal"});
            i = j;
            continue;
        }

        // Char literal
        if (c == '\'')
        {
            size_t j = i + 1;
            bool closed = false;
            while (j < n)
            {
                if (code[j] == '\\' && j + 1 < n)
                {
                    j += 2;
                    continue;
                }
                if (code[j] == '\'')
                {
                    closed = true;
                    j++;
                    break;
                }
                if (code[j] == '\n')
                    break;
                j++;
            }
            if (!closed)
                R.errors.push_back({line, "Unterminated character literal"});
            else if (j - i == 2)
                R.errors.push_back({line, "Empty character literal"});
            else
                R.tokens.push_back({line, code.substr(i, j - i), "CHAR"});
            i = j;
            continue;
        }

        // Operators (maximal munch: 3 -> 2 -> 1)
        bool matched = false;
        for (auto &op : OPS3)
            if (code.compare(i, 3, op) == 0)
            {
                R.tokens.push_back({line, op, "OPERATOR"});
                i += 3;
                matched = true;
                break;
            }
        if (matched)
            continue;
        for (auto &op : OPS2)
            if (code.compare(i, 2, op) == 0)
            {
                R.tokens.push_back({line, op, "OPERATOR"});
                i += 2;
                matched = true;
                break;
            }
        if (matched)
            continue;

        if (PUNCT.find(c) != string::npos)
        {
            R.tokens.push_back({line, string(1, c), "PUNCTUATOR"});
            i++;
            continue;
        }
        if (OPS1.find(c) != string::npos)
        {
            R.tokens.push_back({line, string(1, c), "OPERATOR"});
            i++;
            continue;
        }

        // Invalid character
        if ((unsigned char)c > 127)
            R.errors.push_back({line, "Invalid non-ASCII character"});
        else
            R.errors.push_back({line, string("Invalid character '") + c + "'"});
        i++;
    }

    R.symbols = buildSymbols(R.tokens);
    return R;
}