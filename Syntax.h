#ifndef SYNTAX
#define SYNTAX

#include <iostream>
#include <string>
#include "Lexical.h"

class syntax_error : public exception {
    string err;
public:
    explicit syntax_error(const string& _Message, const size_t posx, const size_t posy) {
        err = "Синтаксическая ошибка на позиции (" + to_string(posy) + ":" + to_string(posx) + ") " + _Message;
    }
    const char* what() const noexcept override {
        return err.c_str();
    }

};

Lexical l;
Lex* p = nullptr;

bool statements();


void error(const char* msg, int posx, int posy) {
    std::cout << "Синтаксическая ошибка на позиции (" << posy << ":" <<  posx << "): " << msg << "\n";
}


bool match(ELexType type, const char* msg) {
    if (!p) {

        throw syntax_error("Неожиданный конец файла", -1, -1);
    }
    if (p->type != type) {
        throw syntax_error(msg, p->prev->posx, p->prev->posy);
    }
    p = p->next; 
    return true;
}

bool var()
{
    if (!p || (p->type != LVar)) {
        throw syntax_error("Ожидается переменная", p ? p->prev->posx : -1, p ? p->prev->posy : -1);
    }
    // Семантическая проверка
    if (!l.varTable[p->index].second) {
        throw syntax_error("Попытка использовать необъявленную переменную", p->prev->posx, p->prev->posy);
    }
    p = p->next;
    return true;
}


// <Operand> → var | const
bool operand() {
    if (!p || (p->type != LVar && p->type != LConst)) {
        throw syntax_error("Ожидается переменная или константа", p ? p->prev->posx : -1, p ? p->prev->posy : -1);
    }

    if (p->type == LVar) {
        // Семантическая проверка
        if (!l.varTable[p->index].second) {
            throw syntax_error("Попытка использовать необъявленную переменную", p->prev->posx, p->prev->posy);
        }
    }

    p = p->next; 
    return true;
}

// <RelExpr> → <Operand> [ rel <Operand> ]
bool rel_expr() {
    if (!operand()) return false;

    if (p && p->type == LRel) {
        p = p->next;
        if (!operand()) return false;
    }
    return true;
}

// <NotExpr> → [ not ] <RelExpr>
bool not_expr() {
    if (p && p->type == LNot) {
        p = p->next;
    }

    return rel_expr();
}

// <LogExpr> → <NotExpr> { and <NotExpr> }
bool log_expr() {
    if (!not_expr()) return false;

    while (p && p->type == LAnd) {
        p = p->next;
        if (!not_expr()) return false;
    }
    return true;
}

// <Condition> → <LogExpr> { or <LogExpr> }
bool condition() {
    if (!log_expr()) return false;

    while (p && p->type == LOr) {
        p = p->next;
        if (!log_expr()) return false;
    }
    return true;
}

bool arith_expr() {
    if (!operand()) return false;

    while (p && p->type == LAo) {
        p = p->next;
        if (!operand()) return false;
    }
    return true;
}

bool assignment() {
    if (!p || p->type != LVar) {
        throw syntax_error("Ожидается переменная", p ? p->prev->posx : -1, p ? p->prev->posy : -1);
    }

    // Семантическая проверка
    if (!l.varTable[p->index].second) {
        throw syntax_error("Попытка использовать необъявленную переменную", p->prev->posx, p->prev->posy);

    }

    p = p->next;
    if (!match(LAs, "Ожидается '='")) return false;
    if (!arith_expr()) return false;
    return true;
}


bool declaration() {
    if (!match(LLet, "Ожидается 'LET'")) return false;

    if (!p || p->type != LVar) {
        throw syntax_error("Ожидается имя переменной после 'LET'", p ? p->prev->posx : -1, p ? p->prev->posy : -1);
    }
   
    int varIndex = p->index;

    l.varTable[varIndex].second = true;
    p = p->next;

    if (p && p->type == LAs) {
        p = p->next;
        if (!arith_expr()) return false;
    }

    return true;
}


bool while_statement() {
    if (!match(LWhile, "Ожидается 'while'")) return false;
    if (!condition()) return false;
    if (!match(LDo, "Ожидается 'do'")) return false;
    if (!statements()) return false;
    if (!match(LEnd, "Ожидается 'end'")) return false;

    return true;
}

bool if_statment()
{
    if (!match(LIf, "Ожидается 'IF'")) return false;
    if (!condition()) return false;
    if (!match(LThen, "Ожидается 'THEN'")) return false;
    if (!statements()) return false;
    if (p && p->type == LElse) {
        p = p->next;
        if (!statements()) return false;
    }
    if (!match(LEndIf, "Ожидается 'END IF'")) return false;

    return true;

}


bool print_statment()
{
    if (!match(LPrint, "Ожидается 'PRINT'")) return false;
    if (!var()) return false;

    return true;
}

bool input_statment()
{
    if (!match(LInput, "Ожидается 'INPUT'")) return false;
    if (!var()) return false;

    return true;
}


bool prog()
{
    if (!p) return false;

    if (p->type == LLet)
    {
        return declaration();
    }
    else if (p->type == LWhile) {
        return while_statement();
    }
    else if (p->type == LIf)
    {
        return if_statment();
    }
    else if (p->type == LPrint)
    {
        return print_statment();
    }
    else if (p->type == LInput)
    {
        return input_statment();
    }
    else if (p->type == LVar) {
        return assignment();
    }
    else {
        throw syntax_error("Ожидается начало оператора", p->prev->posx, p->prev->posy);
    }
}

bool statements()
{
    while (p != nullptr && p->type != LEnd && p->type != LElse && p->type != LEndIf) {

        if (!prog()) return false;
    }
    return true;
}


bool program() {

    if (!statements()) return false;

    if (p != nullptr) {
        throw syntax_error("Лишние символы в конце программы ", p->prev->posx, p->prev->posy);
    }
    return true;
}
#endif
