#include "comment_remover.h"

std::string removeComments(const std::string &s)
{
    enum State
    {
        NORMAL,
        IN_STRING,
        IN_CHAR,
        SINGLE_LINE,
        MULTI_LINE
    };
    State st = NORMAL;
    std::string out;
    size_t n = s.size();

    for (size_t i = 0; i < n; i++)
    {
        char c = s[i];
        char nx = (i + 1 < n) ? s[i + 1] : '\0';

        switch (st)
        {
        case NORMAL:
            if (c == '/' && nx == '/')
            {
                st = SINGLE_LINE;
                i++;
            }
            else if (c == '/' && nx == '*')
            {
                st = MULTI_LINE;
                i++;
            }
            else if (c == '"')
            {
                st = IN_STRING;
                out += c;
            }
            else if (c == '\'')
            {
                st = IN_CHAR;
                out += c;
            }
            else
                out += c;
            break;

        case IN_STRING:
            out += c;
            if (c == '\\' && i + 1 < n)
            {
                out += nx;
                i++;
            } // escape: \"
            else if (c == '"')
                st = NORMAL;
            break;

        case IN_CHAR:
            out += c;
            if (c == '\\' && i + 1 < n)
            {
                out += nx;
                i++;
            }
            else if (c == '\'')
                st = NORMAL;
            break;

        case SINGLE_LINE:
            if (c == '\n')
            {
                out += c;
                st = NORMAL;
            }
            break;

        case MULTI_LINE:
            if (c == '*' && nx == '/')
            {
                st = NORMAL;
                i++;
                out += ' ';
            }
            else if (c == '\n')
                out += c; // line number thik rakhar jonno
            break;
        }
    }
    return out;
}