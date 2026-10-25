#ifndef INTERPRETATOR
#define INTERPRETATOR

#include <iostream>
#include <stack>
#include <variant>
#include <string>
#include <cmath>
#include <stdexcept>
#include "Syntax.h"

using namespace std;


class Interpretator {

    bool _step_by_step = false;
    bool _next_step = false;

    struct StackItem {
        bool is_var;
        Symbol* symbol;
        Value val;
    };

    stack<StackItem> st;

    Value add_val(Value a, Value b) {
        if (holds_alternative<double>(a) || holds_alternative<double>(b)) {
            double x = holds_alternative<double>(a) ? get<double>(a) : get<int>(a);
            double y = holds_alternative<double>(b) ? get<double>(b) : get<int>(b);
            return x + y;
        }
        return get<int>(a) + get<int>(b);
    }

    Value sub_val(Value a, Value b) {
        if (holds_alternative<double>(a) || holds_alternative<double>(b)) {
            double x = holds_alternative<double>(a) ? get<double>(a) : get<int>(a);
            double y = holds_alternative<double>(b) ? get<double>(b) : get<int>(b);
            return x - y;
        }
        return get<int>(a) - get<int>(b);
    }

    Value mul_val(Value a, Value b) {
        if (holds_alternative<double>(a) || holds_alternative<double>(b)) {
            double x = holds_alternative<double>(a) ? get<double>(a) : get<int>(a);
            double y = holds_alternative<double>(b) ? get<double>(b) : get<int>(b);
            return x * y;
        }
        return get<int>(a) * get<int>(b);
    }

    Value div_val(Value a, Value b) {
        if (holds_alternative<double>(a) || holds_alternative<double>(b)) {
            double x = holds_alternative<double>(a) ? get<double>(a) : get<int>(a);
            double y = holds_alternative<double>(b) ? get<double>(b) : get<int>(b);
            return x / y;
        }
        return get<int>(a) / get<int>(b);
    }


    double get_double(Value v) {
        return holds_alternative<double>(v) ? get<double>(v) : get<int>(v);
    }

    bool get_bool(Value v) {
        if (holds_alternative<double>(v)) return get<double>(v) != 0.0;
        return get<int>(v) != 0;
    }


    Value pop_val() {
        if (st.empty()) throw runtime_error("Ошибка интерпретатора: стек пуст!");
        StackItem item = st.top();
        st.pop();
        if (item.is_var) {
            return item.symbol->value;
        }
        return item.val;
    }

    Symbol* pop_var() {
        if (st.empty()) throw runtime_error("Ошибка интерпретатора: стек пуст!");
        StackItem item = st.top();
        st.pop();
        if (!item.is_var) throw runtime_error("Ошибка интерпретатора: ожидалась переменная, а не значение!");
        return item.symbol;
    }


    void push_val(Value val) {
        st.push({ false, nullptr, val });
    }


    void push_var(Symbol* symbol) {
        st.push({ true, symbol, 0 });
    }

public:
    Interpretator() = default;
    Interpretator(bool step_by_step) : _step_by_step(step_by_step) {};

    void run(vector<PostfixEntry>& postfix) {

        while (!st.empty()) st.pop();

        int pos = 0;
        int steps = 0;

        while (pos < postfix.size()) {
            while (_step_by_step && !_next_step)
            {
                continue;
            }
            _next_step = false;

            if (++steps > 10000000) {
                cout << "Остановка: превышено максимальное количество шагов (вероятно, бесконечный цикл).\n";
                break;
            }
            PostfixEntry e = postfix[pos];

            if (_step_by_step)
                print_step(e);

            if (e.type == etVar) {
                push_var(e.symbol);
                pos++;
            }
            else if (e.type == etConst) {
                push_val(e.symbol->value);
                pos++;
            }
            else if (e.type == etCmdPtr) {
                push_val(e.cmd_or_addr);
                pos++;
            }

            else if (e.type == etCmd) {
                switch (e.cmd_or_addr) {
                case JMP: {
                    int addr = get_double(pop_val());
                    pos = addr;
                    continue;
                }
                case JZ: {
                    int addr = get_double(pop_val());
                    Value cond = pop_val();
                    if (!get_bool(cond)) {
                        pos = addr;
                    }
                    else {
                        pos++;
                    }
                    continue;
                }
                case SET: {
                    Value val = pop_val();
                    Symbol* var = pop_var();
                    var->value = val;
                    pos++;
                    break;
                }
                case ADD: {
                    Value b = pop_val();
                    Value a = pop_val();
                    push_val(add_val(a, b));
                    pos++;
                    break;
                }
                case SUB: {
                    Value b = pop_val();
                    Value a = pop_val();
                    push_val(sub_val(a, b));
                    pos++;
                    break;
                }
                case MUL: {
                    Value b = pop_val();
                    Value a = pop_val();
                    push_val(mul_val(a, b));
                    pos++;
                    break;
                }
                case DIV: {
                    Value b = pop_val();
                    Value a = pop_val();
                    if (get_double(b) == 0.0) throw runtime_error("Деление на ноль!");
                    push_val(div_val(a, b));
                    pos++;
                    break;
                }

                case AND: {
                    Value b = pop_val(); Value a = pop_val();
                    push_val(get_bool(a) && get_bool(b));
                    pos++; break;
                }
                case OR: {
                    Value b = pop_val(); Value a = pop_val();
                    push_val(get_bool(a) || get_bool(b));
                    pos++; break;
                }
                case NOT: {
                    Value a = pop_val();
                    push_val(!get_bool(a));
                    pos++; break;
                }

                case CMPE: {
                    Value b = pop_val(); Value a = pop_val();
                    push_val(get_double(a) == get_double(b));
                    pos++; break;
                }
                case CMPNE: {
                    Value b = pop_val(); Value a = pop_val();
                    push_val(get_double(a) != get_double(b));
                    pos++; break;
                }
                case CMPL: {
                    Value b = pop_val(); Value a = pop_val();
                    push_val(get_double(a) < get_double(b));
                    pos++; break;
                }
                case CMPLE: {
                    Value b = pop_val(); Value a = pop_val();
                    push_val(get_double(a) <= get_double(b));
                    pos++; break;
                }
                case CMPG: {
                    Value b = pop_val(); Value a = pop_val();
                    push_val(get_double(a) > get_double(b));
                    pos++; break;
                }
                case CMPGE: {
                    Value b = pop_val(); Value a = pop_val();
                    push_val(get_double(a) >= get_double(b));
                    pos++; break;
                }

                case INP: {
                    Symbol* var = pop_var();
                    cout << "> ";
                    string input;
                    cin >> input;

                    if (input.find('.') != string::npos) {
                        var->value = stod(input);
                    }
                    else {
                        var->value = stoi(input);
                    }
                    pos++;
                    break;
                }
                case OUT: {
                    Value val = pop_val();
                    if (holds_alternative<double>(val)) {
                        cout << get<double>(val) << "\n";
                    }
                    else {
                        cout << get<int>(val) << "\n";
                    }
                    pos++;
                    break;
                }
                default:
                    pos++;
                    break;
                }
            }
        }
    }
    void next_step() { _next_step = true; }
    void debug(bool mode) { _step_by_step = mode; }
    void print_step(PostfixEntry p) const
    {
        if (p.type == etCmd) {
            cout << Postfix::postfix_type_name(p.cmd_or_addr);
        }
        else if (p.type == etVar) {
            cout << "VAR(" << p.symbol->name << ")";
        }
        else if (p.type == etConst) {
            cout << "CONST(" << p.symbol->name << ")";
        }
        else if (p.type == etCmdPtr) {
            cout << "ADDR(" << p.cmd_or_addr << ")";
        }
        cout << "\n";
    }
    ~Interpretator() {};
};
#endif
