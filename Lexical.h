#ifndef LEXICAL
#define LEXICAL

#include <string>
#include <vector>
#include <cctype>
#include <sstream>
#include <cstring>
#include <stdexcept>

#define LEX_ERR(ch) std::string("неподдерживаемый символ '") + ch + std::string("' ")

using namespace std;

class lex_error : public exception {
    string err;
public:
    explicit lex_error(const string& _Message, const size_t posx, const size_t posy) {
        err = "Лексическая ошибка: на позиции (" + to_string(posy) + ":" + to_string(posx) + ") " + _Message;
    }
    const char* what() const noexcept override {
        return err.c_str();
    }

};

const enum ELexType {
    LLet, LIf, LThen, LElse, LEndIf, LNot, LPrint, LInput, LWhile, LDo, LEnd, LAnd, LOr, LRel, LAs, LAo, LVar, LConst
};

const enum EState {
    S, Ai, Ac, Af, As, A1s, Bs, Cs, Ds, D1s, Gs, E, F
};

struct Lex {
    ELexType type;
    int index;
    int pos;
    Lex* next;
    Lex* prev;
    int posx;
    int posy;
};

struct Terminal {
    int index;
    const char* symbol;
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
    {7, "WHILE", LWhile},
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
    {23, "/", LAo}
};

class Lexical {

    vector<pair<string, bool> > var_table; // TODO : ПЕРЕДЕЛАТЬ ПОД Хэш-таблицу!
    vector<string> const_table;

    Lex* p_first = nullptr;
    Lex* pLast = nullptr;

    friend class Syntax;

    int add_var(const string& name) {
        for (size_t i = 0; i < var_table.size(); ++i)
            if (var_table[i].first == name) return (int)i;
        var_table.push_back({ name, false });
        return (int)var_table.size() - 1;
    }

    int add_const(const string& value) { // Переделать под типы данных
        for (size_t i = 0; i < const_table.size(); ++i)
            if (const_table[i] == value) return (int)i;
        const_table.push_back(value);
        return (int)const_table.size() - 1;
    }

    void add_lex(EState state, const string& text, int start, int end, int posx, int posy) {
        string lex = text.substr(start, end - start);
        Lex* node = new Lex;
        node->next = nullptr;
        node->prev = nullptr;
        node->pos = start;
        node->posx = posx;
        node->posy = posy;

        if (state == Ai) {
            bool isKeyword = false;
            for (const auto& t : terminals) {
                if (t.type == LWhile || t.type == LDo || t.type == LEnd ||
                    t.type == LAnd || t.type == LOr || t.type == LLet || t.type == LIf || t.type == LThen || t.type == LElse ||
                    t.type == LEndIf || t.type == LNot || t.type == LPrint || t.type == LInput || t.type == LNot) {
                    if (lex == t.symbol) {
                        node->type = t.type;
                        node->index = t.index;
                        isKeyword = true;
                        break;
                    }
                }
            }
            if (!isKeyword) {
                node->type = LVar;
                node->index = add_var(lex);
            }
        }
        else if (state == Ac) {
            node->type = LConst;
            node->index = add_const(lex);
        }
        else if (state == As) {
            node->type = LRel;
            if (lex == "<") node->index = 13;
            else if (lex == "<=") node->index = 14;
            else if (lex == "<>") node->index = 17;
        }
        else if (state == A1s) {
            node->type = LRel;
            if (lex == ">") node->index = 15;
            else if (lex == ">=") node->index = 16;
            else if (lex == "<>") node->index = 17;
        }
        else if (state == Bs) {
            node->type = LAs;
            node->index = 19;
        }
        else if (state == Ds) {
            node->type = LRel;
            if (lex == "<=") node->index = 14;
            else if (lex == "<>") node->index = 17;
        }
        else if (state == D1s) {
            node->type = LRel;
            if (lex == ">=") node->index = 16;
            else if (lex == "<>") node->index = 17;
        }
        else if (state == Gs) {
            node->type = LRel;
            node->index = 18;
        }
        else if (state == Cs) {
            node->type = LAo;
            if (lex == "+") node->index = 20;
            else if (lex == "-") node->index = 21;
            else if (lex == "*") node->index = 22;
            else if (lex == "/") node->index = 23;
        }

        if (!p_first) {
            p_first = pLast = node;
        }
        else {
            pLast->next = node;
            node->prev = pLast;
            pLast = node;
        }
    }
public:
    Lexical() = default;


    bool lex_analysis(const string& text) {
        EState state = S, prevState;
        int lexstart = 0;
        bool add;
        size_t i = 0;
        size_t posx = 0, posy = 1;

        while (state != E && state != F) {
            prevState = state;
            add = true;
            char ch = (i < text.size()) ? text[i] : '\0';

            if (ch == '\n')
            {
                ++posy;
                posx = 0;
            }

            switch (state) {
            case S:
                if (isspace((unsigned char)ch)) {
                    // пропуск
                }
                else if (isalpha((unsigned char)ch)) {
                    state = Ai;
                    lexstart = i;
                }
                else if (isdigit((unsigned char)ch)) {
                    state = Ac;
                    lexstart = i;
                }
                else if (ch == '<') {
                    state = As;
                    lexstart = i;
                }
                else if (ch == '>') {
                    state = A1s;
                    lexstart = i;
                }
                else if (ch == '=') {
                    state = Bs;
                    lexstart = i;
                }
                else if (ch == '+' || ch == '-' || ch == '*' || ch == '/') {
                    state = Cs;
                    lexstart = i;
                }
                else if (ch == '\0') {
                    state = F;
                }
                else {
                    state = E;
                    throw lex_error(LEX_ERR(ch), posx, posy);
                }
                add = false;
                break;

            case Ai:
                if (isspace((unsigned char)ch)) {
                    state = S;
                }
                else if (isalnum((unsigned char)ch)) {
                    add = false;
                }
                else if (ch == '<') {
                    state = As;
                }
                else if (ch == '=') {
                    state = Bs;
                }
                else if (ch == '+' || ch == '-' || ch == '*' || ch == '/') {
                    state = Cs;
                }
                else if (ch == '\0') {
                    state = F;
                }
                else {
                    state = E;
                    add = false;
                    throw lex_error(LEX_ERR(ch), posx, posy);
                }
                break;

            case Ac:
                if (isspace((unsigned char)ch)) {
                    state = S;
                }
                else if (isdigit((unsigned char)ch)) {
                    add = false;
                }
                else if (ch == '<') {
                    state = As;
                }
                else if (ch == '=') {
                    state = Bs;
                }
                else if (ch == '+' || ch == '-' || ch == '*' || ch == '/') {
                    state = Cs;
                }
                else if (ch == '\0') {
                    state = F;
                }
                else {
                    state = E;
                    add = false;
                    throw lex_error(LEX_ERR(ch), posx, posy);
                }
                break;

            case As:
                if (isspace((unsigned char)ch)) {
                    state = S;
                }
                else if (isalpha((unsigned char)ch)) {
                    state = Ai;
                }
                else if (isdigit((unsigned char)ch)) {
                    state = Ac;
                }
                else if (ch == '=' || ch == '>') {
                    state = Ds;
                    add = false;
                }
                else if (ch == '\0') {
                    state = F;
                }
                else {
                    state = E;
                    add = false;
                    throw lex_error(LEX_ERR(ch), posx, posy);
                }
                break;
            case A1s:
                if (isspace((unsigned char)ch)) {
                    state = S;
                }
                else if (isalpha((unsigned char)ch)) {
                    state = Ai;
                }
                else if (isdigit((unsigned char)ch)) {
                    state = Ac;
                }
                else if (ch == '=') {
                    state = D1s;
                    add = false;
                }
                else if (ch == '\0') {
                    state = F;
                }
                else {
                    state = E;
                    add = false;
                    throw lex_error(LEX_ERR(ch), posx, posy);
                }
                break;
            case Bs:
                if (isspace((unsigned char)ch)) {
                    state = S;
                }
                else if (isalpha((unsigned char)ch)) {
                    state = Ai;
                }
                else if (isdigit((unsigned char)ch)) {
                    state = Ac;
                }
                else if (ch == '=') {
                    state = Gs;
                    add = false;
                }
                else if (ch == '\0') {
                    state = F;
                }
                else {
                    state = E;
                    add = false;
                    throw lex_error(LEX_ERR(ch), posx, posy);
                }
                break;

            case Cs:
            case Ds:
            case D1s:
            case Gs:
                if (isspace((unsigned char)ch)) {
                    state = S;
                }
                else if (isalpha((unsigned char)ch)) {
                    state = Ai;
                }
                else if (isdigit((unsigned char)ch)) {
                    state = Ac;
                }
                else if (ch == '\0') {
                    state = F;
                }
                else {
                    state = E;
                    add = false;
                    throw lex_error(LEX_ERR(ch), posx, posy);
                }
                break;

            default:
                break;
            }

            if (add) {
                add_lex(prevState, text, lexstart, i, posx, posy);
            }

            if ((state != prevState) &&
                (state == Ai || state == Ac || state == As || state == A1s ||
                    state == Bs || state == Cs)) {
                lexstart = i;
            }

            if (state != E && state != F) {
                ++i;
                ++posx;
            }
        }

        return (state == F);
    }

    static const char* lex_type_name(ELexType t) {
        switch (t) {
        case LWhile: return "while";
        case LDo:    return "do";
        case LEnd:   return "end";
        case LNot:   return "not";
        case LAnd:   return "and";
        case LOr:    return "or";
        case LRel:   return "rel";
        case LAs:    return "as";
        case LAo:    return "ao";
        case LVar:   return "var";
        case LConst: return "const";
        case LLet:   return "let";
        case LIf:    return "if";
        case LThen:  return "then";
        case LElse:  return "else";
        case LEndIf: return "end if";
        case LPrint: return "print";
        case LInput: return "input";
        }
        return "?";
    }
    vector<pair<string, bool> > get_var_table() const
    {
        return var_table;
    }
    vector<string> get_const_table() const
    {
        return const_table;
    }

    Lex* get_lexical()
    {
        return p_first;
    }

    ~Lexical() {
        while (p_first) {
            Lex* tmp = p_first;
            p_first = p_first->next;
            delete tmp;
        }
    }
};

#endif
