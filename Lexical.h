#ifndef LEXICAL
#define LEXICAL

#include <string>
#include <vector>
#include <cctype>
#include <sstream>
#include <cstring>
#include <stdexcept>
#include <variant>
#include "Unordered_Map.h"

#define LEX_ERR(ch) std::string("неожиданный символ '") + ch + std::string("' ")

using namespace std;

class lex_error : public exception
{
    string _err;
    size_t _posy;

public:
    explicit lex_error(const string &_Message, const size_t posx, const size_t posy) : _posy(posy)
    {
        _err = "Лексическая ошибка: на позиции (" + to_string(posy) + ":" + to_string(posx) + ") " + _Message;
    }
    const char *what() const noexcept override
    {
        return _err.c_str();
    }
    size_t where() const noexcept
    {
        return _posy;
    }
};

enum ELexType
{
    LLet,
    LIf,
    LThen,
    LElse,
    LEndIf,
    LNot,
    LPrint,
    LInput,
    LFor,
    LTo,
    LStep,
    LDo,
    LEnd,
    LAnd,
    LOr,
    LRel,
    LAs,
    LAo,
    LVar,
    LConst
};

enum EState
{
    S,
    Ai,
    Ac,
    Ac1,
    Af,
    As,
    A1s,
    Bs,
    Cs,
    Ds,
    D1s,
    Gs,
    E,
    F
};

enum SymbolType
{
    VAR,
    CONST
};
using Value = variant<int, double>;

struct Symbol
{
    string name;
    SymbolType s_type;
    bool is_declared;
    Value value;
};

struct Lex
{
    ELexType type;
    Symbol *symbol;
    int index;
    int pos;
    Lex *next;
    Lex *prev;
    int posx;
    int posy;
};

struct Terminal
{
    int index;
    const char *symbol;
    ELexType type;
};

const Terminal terminals[] = {
    {0, "LET", LLet},
    {1, "IF", LIf},
    {2, "THEN", LThen},
    {3, "ELSE", LElse},
    {4, "ENDIF", LEndIf},
    {5, "PRINT", LPrint},
    {6, "INPUT", LInput},
    {7, "FOR", LFor},
    {8, "DO", LDo},
    {9, "END", LEnd},
    {10, "NOT", LNot},
    {11, "AND", LAnd},
    {12, "OR", LOr},
    {13, "<", LRel},
    {14, "<=", LRel},
    {15, ">", LRel},
    {16, ">=", LRel},
    {17, "<>", LRel},
    {18, "==", LRel},
    {19, "=", LAs},
    {20, "+", LAo},
    {21, "-", LAo},
    {22, "*", LAo},
    {23, "/", LAo},
    {24, "TO", LTo},
    {25, "STEP", LStep}
};

class Lexical
{

    UnorderedMap<string, Symbol> symbol_table;

    Lex *p_first = nullptr;
    Lex *p_last = nullptr;

    friend class Syntax;

    Symbol *add_symbol(const string &name)
    {
        auto it = symbol_table.find(name);
        if (it != symbol_table.end())
        {
            return &(it->value);
        }

        auto result = symbol_table.insert(name, Symbol{name, VAR, false, (int)0});
        return &(result.first->value);
    }
    Symbol *add_const(const string &text, bool is_double = false)
    {
        auto it = symbol_table.find(text);
        if (it != symbol_table.end())
            return &(it->value);

        Symbol sym;
        sym.name = text;
        sym.s_type = CONST;
        sym.is_declared = true;

        if (is_double)
        {
            sym.value = stod(text);
        }
        else
        {
            sym.value = stoi(text);
        }

        symbol_table[text] = sym;
        return &(symbol_table[text]);
    }

    void add_lex(EState state, const string &text, int start, int end, int posx, int posy)
    {
        string lex = text.substr(start, end - start);
        Lex *node = new Lex;
        node->next = nullptr;
        node->prev = nullptr;
        node->pos = start;
        node->posx = posx;
        node->posy = posy;

        if (state == Ai)
        {
            bool is_keyword = false;
            for (const auto &t : terminals)
            {
                if (t.type == LFor || t.type == LTo || t.type == LStep ||
                    t.type == LDo || t.type == LEnd ||
                    t.type == LAnd || t.type == LOr || t.type == LLet ||
                    t.type == LIf || t.type == LThen || t.type == LElse ||
                    t.type == LEndIf || t.type == LNot ||
                    t.type == LPrint || t.type == LInput)
                {
                    if (lex == t.symbol)
                    {
                        node->type = t.type;
                        node->index = t.index;
                        is_keyword = true;
                        break;
                    }
                }
            }
            if (!is_keyword)
            {
                node->type = LVar;
                node->index = -1;
                node->symbol = add_symbol(lex);
            }
        }
        else if (state == Ac)
        {
            node->type = LConst;
            node->index = -1;
            node->symbol = add_const(lex);
        }
        else if (state == Ac1)
        {
            node->type = LConst;
            node->index = -1;
            node->symbol = add_const(lex, true);
        }
        else if (state == As)
        {
            node->type = LRel;
            if (lex == "<")
                node->index = 13;
            else if (lex == "<=")
                node->index = 14;
            else if (lex == "<>")
                node->index = 17;
        }
        else if (state == A1s)
        {
            node->type = LRel;
            if (lex == ">")
                node->index = 15;
            else if (lex == ">=")
                node->index = 16;
            else if (lex == "<>")
                node->index = 17;
        }
        else if (state == Bs)
        {
            node->type = LAs;
            node->index = 19;
        }
        else if (state == Ds)
        {
            node->type = LRel;
            if (lex == "<=")
                node->index = 14;
            else if (lex == "<>")
                node->index = 17;
        }
        else if (state == D1s)
        {
            node->type = LRel;
            if (lex == ">=")
                node->index = 16;
            else if (lex == "<>")
                node->index = 17;
        }
        else if (state == Gs)
        {
            node->type = LRel;
            node->index = 18;
        }
        else if (state == Cs)
        {
            node->type = LAo;
            if (lex == "+")
                node->index = 20;
            else if (lex == "-")
                node->index = 21;
            else if (lex == "*")
                node->index = 22;
            else if (lex == "/")
                node->index = 23;
        }

        if (!p_first)
        {
            p_first = p_last = node;
        }
        else
        {
            p_last->next = node;
            node->prev = p_last;
            p_last = node;
        }
    }

public:
    Lexical() = default;

    bool lex_analysis(const string &text)
    {
        EState state = S, prev_state;
        int lexstart = 0;
        bool add;
        size_t i = 0;
        size_t posx = 0, posy = 1;
        size_t prev_posx = 0, prev_posy = 1;

        while (state != E && state != F)
        {
            prev_state = state;
            add = true;

            prev_posx = posx;
            prev_posy = posy;

            char ch = (i < text.size()) ? text[i] : '\0';

            if (ch == '\n')
            {
                ++posy;
                posx = 0;
            }

            switch (state)
            {
            case S:
                if (isspace((unsigned char)ch))
                {
                    // пропуск
                }
                else if (isalpha((unsigned char)ch))
                {
                    state = Ai;
                    lexstart = i;
                }
                else if (isdigit((unsigned char)ch))
                {
                    state = Ac;
                    lexstart = i;
                }
                else if (ch == '<')
                {
                    state = As;
                    lexstart = i;
                }
                else if (ch == '>')
                {
                    state = A1s;
                    lexstart = i;
                }
                else if (ch == '=')
                {
                    state = Bs;
                    lexstart = i;
                }
                else if (ch == '+' || ch == '-' || ch == '*' || ch == '/')
                {
                    state = Cs;
                    lexstart = i;
                }
                else if (ch == '\0')
                {
                    state = F;
                }
                else
                {
                    state = E;
                    throw lex_error(LEX_ERR(ch), posx, posy);
                }
                add = false;
                break;

            case Ai:
                if (isspace((unsigned char)ch))
                {
                    state = S;
                }
                else if (isalnum((unsigned char)ch))
                {
                    add = false;
                }
                else if (ch == '<')
                {
                    state = As;
                }
                else if (ch == '=')
                {
                    state = Bs;
                }
                else if (ch == '+' || ch == '-' || ch == '*' || ch == '/')
                {
                    state = Cs;
                }
                else if (ch == '\0')
                {
                    state = F;
                }
                else
                {
                    state = E;
                    add = false;
                    throw lex_error(LEX_ERR(ch), posx, posy);
                }
                break;

            case Ac:
                if (isspace((unsigned char)ch))
                {
                    state = S;
                }
                else if (isdigit((unsigned char)ch))
                {
                    add = false;
                }
                else if (ch == '.')
                {
                    add = false;
                    state = Ac1;
                }
                else if (ch == '<')
                {
                    state = As;
                }
                else if (ch == '=')
                {
                    state = Bs;
                }
                else if (ch == '+' || ch == '-' || ch == '*' || ch == '/')
                {
                    state = Cs;
                }
                else if (ch == '\0')
                {
                    state = F;
                }
                else
                {
                    state = E;
                    add = false;
                    throw lex_error(LEX_ERR(ch), posx, posy);
                }
                break;

            case Ac1:
                if (isspace((unsigned char)ch))
                {
                    state = S;
                }
                else if (isdigit((unsigned char)ch))
                {
                    add = false;
                }
                else if (ch == '<')
                {
                    state = As;
                }
                else if (ch == '=')
                {
                    state = Bs;
                }
                else if (ch == '+' || ch == '-' || ch == '*' || ch == '/')
                {
                    state = Cs;
                }
                else if (ch == '\0')
                {
                    state = F;
                }
                else
                {
                    state = E;
                    add = false;
                    throw lex_error(LEX_ERR(ch), posx, posy);
                }
                break;
            case As:
                if (isspace((unsigned char)ch))
                {
                    state = S;
                }
                else if (isalpha((unsigned char)ch))
                {
                    state = Ai;
                }
                else if (isdigit((unsigned char)ch))
                {
                    state = Ac;
                }
                else if (ch == '=' || ch == '>')
                {
                    state = Ds;
                    add = false;
                }
                else if (ch == '\0')
                {
                    state = F;
                }
                else
                {
                    state = E;
                    add = false;
                    throw lex_error(LEX_ERR(ch), posx, posy);
                }
                break;
            case A1s:
                if (isspace((unsigned char)ch))
                {
                    state = S;
                }
                else if (isalpha((unsigned char)ch))
                {
                    state = Ai;
                }
                else if (isdigit((unsigned char)ch))
                {
                    state = Ac;
                }
                else if (ch == '=')
                {
                    state = D1s;
                    add = false;
                }
                else if (ch == '\0')
                {
                    state = F;
                }
                else
                {
                    state = E;
                    add = false;
                    throw lex_error(LEX_ERR(ch), posx, posy);
                }
                break;
            case Bs:
                if (isspace((unsigned char)ch))
                {
                    state = S;
                }
                else if (isalpha((unsigned char)ch))
                {
                    state = Ai;
                }
                else if (isdigit((unsigned char)ch))
                {
                    state = Ac;
                }
                else if (ch == '=')
                {
                    state = Gs;
                    add = false;
                }
                else if (ch == '\0')
                {
                    state = F;
                }
                else
                {
                    state = E;
                    add = false;
                    throw lex_error(LEX_ERR(ch), posx, posy);
                }
                break;

            case Cs:
            case Ds:
            case D1s:
            case Gs:
                if (isspace((unsigned char)ch))
                {
                    state = S;
                }
                else if (isalpha((unsigned char)ch))
                {
                    state = Ai;
                }
                else if (isdigit((unsigned char)ch))
                {
                    state = Ac;
                }
                else if (ch == '\0')
                {
                    state = F;
                }
                else
                {
                    state = E;
                    add = false;
                    throw lex_error(LEX_ERR(ch), posx, posy);
                }
                break;

            default:
                break;
            }

            if (add)
            {
                add_lex(prev_state, text, lexstart, i, prev_posx, prev_posy);
            }

            if ((state != prev_state) &&
                (state == Ai || state == Ac || state == As || state == A1s ||
                 state == Bs || state == Cs))
            {
                lexstart = i;
            }

            if (state != E && state != F)
            {
                ++i;
                ++posx;
            }
        }

        return (state == F);
    }

    Symbol* add_temp_var(const string& name) {
        Symbol* s = add_symbol(name);
        s->is_declared = true;
        return s;
    }

    Symbol* get_const(const string& text, bool is_double = false) {
        return add_const(text, is_double);
    }

    static const char *lex_type_name(ELexType t)
    {
        switch (t)
        {
        case LFor:
            return "for";
        case LTo:
            return "to";
        case LStep:
            return "step";
        case LDo:
            return "do";
        case LEnd:
            return "end";
        case LNot:
            return "not";
        case LAnd:
            return "and";
        case LOr:
            return "or";
        case LRel:
            return "rel";
        case LAs:
            return "as";
        case LAo:
            return "ao";
        case LVar:
            return "var";
        case LConst:
            return "const";
        case LLet:
            return "let";
        case LIf:
            return "if";
        case LThen:
            return "then";
        case LElse:
            return "else";
        case LEndIf:
            return "end if";
        case LPrint:
            return "print";
        case LInput:
            return "input";
        }
        return "?";
    }

    UnorderedMap<string, Symbol> get_symbol_table() const
    {
        return symbol_table;
    }
    UnorderedMap<string, Symbol> &symbol_table_ref() { return symbol_table; }
    const UnorderedMap<string, Symbol> &symbol_table_ref() const { return symbol_table; }

    Lex *get_lexical()
    {
        return p_first;
    }

    ~Lexical()
    {
        while (p_first)
        {
            Lex *tmp = p_first;
            p_first = p_first->next;
            delete tmp;
        }
    }
};

#endif
