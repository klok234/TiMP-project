#ifndef SYNTAX
#define SYNTAX

#include <string>
#include "Lexical.h"
#include "Postfix.h"


class syntax_error : public exception {
    string _err;
    size_t _posy;
public:
    explicit syntax_error(const string& _Message, const size_t posx, const size_t posy) : _posy(posy){
        _err = "Синтаксическая ошибка на позиции (" + to_string(posy) + ":" + to_string(posx) + ") " + _Message;
    }
    const char* what() const noexcept override {
        return _err.c_str();
    }
    size_t where() const noexcept {
        return _posy;
    }

};


class Syntax {
public:
    Lexical l;
private:
    Postfix px;
    Lex* p = nullptr;
    int  last_posx = -1;
    int  last_posy = -1;

    void advance() {
        if (p) { last_posx = p->posx; last_posy = p->posy; }
        p = p->next;
    }

    bool match(ELexType type, const char* msg) {
        if (!p) {

            throw syntax_error("Неожиданный конец файла", p ? p->posx : last_posx, p ? p->posy : last_posy);
        }
        if (p->type != type) {
            throw syntax_error(msg, p->posx, p->posy);
        }
        advance();
        return true;
    }

    bool var()
    {
        if (!p || (p->type != LVar)) {
            throw syntax_error("Ожидается переменная", p ? p->posx : last_posx, p ? p->posy : last_posy);
        }
        // Семантическая проверка
        if (!p->symbol->is_declared) {
            throw syntax_error("Попытка использовать необъявленную переменную", p->posx, p->posy);
        }
        px.write_var(p->symbol);
        advance();
        return true;
    }


    // <Operand> → var | const
    bool operand() {
        if (!p || (p->type != LVar && p->type != LConst)) {
            throw syntax_error("Ожидается переменная или константа", p ? p->posx : last_posx, p ? p->posy : last_posy);
        }

        if (p->type == LVar) {
            // Семантическая проверка
            if (!p->symbol->is_declared) {
                throw syntax_error("Попытка использовать необъявленную переменную", p->posx, p->posy);
            }
        }
        if (p->type == LVar) px.write_var(p->symbol);
        else if (p->type == LConst) px.write_const(p->symbol);

        advance();
        return true;
    }

    // <RelExpr> → <Operand> [ rel <Operand> ]
    bool rel_expr() {
        if (!operand()) return false;

        if (p && p->type == LRel) {
            int op_index = p->index;
            advance();
            if (!operand()) return false;

            if (op_index == 13) px.write_cmd(CMPL);    // <
            else if (op_index == 14) px.write_cmd(CMPLE); // <=
            else if (op_index == 15) px.write_cmd(CMPG);  // >
            else if (op_index == 16) px.write_cmd(CMPGE); // >=
            else if (op_index == 17) px.write_cmd(CMPNE); // <>
            else if (op_index == 18) px.write_cmd(CMPE);  // ==
        }
        return true;
    }

    // <NotExpr> → [ not ] <RelExpr>
    bool not_expr() {
        if (p && p->type == LNot) {
            advance();
            if (!rel_expr()) return false;
            px.write_cmd(NOT); // Генерируем NOT после операнда
            return true;
        }

        return rel_expr();
    }

    // <LogExpr> → <NotExpr> { and <NotExpr> }
    bool log_expr() {
        if (!not_expr()) return false;

        while (p && p->type == LAnd) {
            advance();
            if (!not_expr()) return false;
            px.write_cmd(AND);
        }
        return true;
    }

    // <Condition> → <LogExpr> { or <LogExpr> }
    bool condition() {
        if (!log_expr()) return false;

        while (p && p->type == LOr) {
            advance();
            if (!log_expr()) return false;
            px.write_cmd(OR);
        }
        return true;
    }

    bool arith_expr() {
        if (!operand()) return false;

        while (p && p->type == LAo) {
            int op_index = p->index;
            advance();
            if (!operand()) return false;
            if (op_index == 20) px.write_cmd(ADD);
            else if (op_index == 21) px.write_cmd(SUB);
            else if (op_index == 22) px.write_cmd(MUL);
            else if (op_index == 23) px.write_cmd(DIV);
        }
        return true;
    }

    bool assignment() {
        if (p) px.current_line = p->posy;
        if (!p || p->type != LVar) {
            throw syntax_error("Ожидается переменная", p ? p->posx : last_posx, p ? p->posy : last_posy);
        }

        // Семантическая проверка
        if (!p->symbol->is_declared) {
            throw syntax_error("Попытка использовать необъявленную переменную", p->posx, p->posy);

        }
        px.write_var(p->symbol);
        advance();
        if (!match(LAs, "Ожидается '='")) return false;
        if (!arith_expr()) return false;
        px.write_cmd(SET);
        return true;
    }


    bool declaration() {
        if (p) px.current_line = p->posy;
        if (!match(LLet, "Ожидается 'LET'")) return false;

        if (!p || p->type != LVar) {
            throw syntax_error("Ожидается имя переменной после 'LET'", p ? p->posx : last_posx, p ? p->posy : last_posy);
        }

        px.write_var(p->symbol);

        p->symbol->is_declared = true;
        advance();

        if (p && p->type == LAs) {
            advance();
            if (!arith_expr()) return false;
            px.write_cmd(SET);
        }

        return true;
    }


    bool while_statement() {
        if (p) px.current_line = p->posy;
        if (!match(LWhile, "Ожидается 'while'")) return false;
        int ind_first = px.postfix.size();
        if (!condition()) return false;
        if (!match(LDo, "Ожидается 'do'")) return false;
        int ind_jmp = px.write_cmd_ptr(-1);
        px.write_cmd(JZ);
        if (!statements()) return false;
        if (!match(LEnd, "Ожидается 'end'")) return false;
        px.write_cmd_ptr(ind_first); // Кладем адрес начала цикла
        int ind_last = px.write_cmd(JMP); // Прыжок наверх

        px.set_cmd_ptr(ind_jmp, ind_last + 1);
        return true;
    }

    bool if_statment()
    {
        if (p) px.current_line = p->posy;
        if (!match(LIf, "Ожидается 'IF'")) return false;
        if (!condition()) return false;
        if (!match(LThen, "Ожидается 'THEN'")) return false;
        int ind_jmp_else = px.write_cmd_ptr(-1);
        px.write_cmd(JZ);
        if (!statements()) return false;
        if (p && p->type == LElse) {
            advance();
            int ind_jmp_end = px.write_cmd_ptr(-1);
            px.write_cmd(JMP);

            px.set_cmd_ptr(ind_jmp_else, px.postfix.size());

            if (!statements()) return false;
            px.set_cmd_ptr(ind_jmp_end, px.postfix.size());
        }
        else {
            px.set_cmd_ptr(ind_jmp_else, px.postfix.size());
        }
        if (!match(LEndIf, "Ожидается 'END IF'")) return false;

        return true;
    }


    bool print_statment()
    {
        if (p) px.current_line = p->posy;
        if (!match(LPrint, "Ожидается 'PRINT'")) return false;
        if (!var()) return false;
        px.write_cmd(OUT);
        return true;
    }

    bool input_statment()
    {
        if (p) px.current_line = p->posy;
        if (!match(LInput, "Ожидается 'INPUT'")) return false;
        if (!var()) return false;
        px.write_cmd(INP);
        return true;
    }


    bool prog()
    {
        if (p) px.current_line = p->posy;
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
            throw syntax_error("Ожидается начало оператора", p->posx, p->posy);
        }
    }

    bool statements()
    {
        if (p) px.current_line = p->posy;
        while (p != nullptr && p->type != LEnd && p->type != LElse && p->type != LEndIf) {

            if (!prog()) return false;
        }
        return true;
    }

public:

    Syntax() = default;

    vector<PostfixEntry> get_postfix() const
    {
        return px.postfix;
    }

    bool program(Lex* _p)
    {
        p = _p;
        if (!statements()) return false;

        if (p != nullptr) {
            throw syntax_error("Лишние символы в конце программы ", p->posx, p->posy);
        }
        return true;
    }
    ~Syntax() {}
};
#endif
