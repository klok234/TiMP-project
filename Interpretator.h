#ifndef INTERPRETATOR
#define INTERPRETATOR

#include <stack>
#include <variant>
#include <string>
#include <cmath>
#include <stdexcept>
#include <functional>
#include <sstream>
#include "Syntax.h"

using namespace std;

class Interpretator {
    struct StackItem {
        bool is_var;
        Symbol* symbol;
        Value val;
    };

    stack<StackItem> st;

    vector<PostfixEntry>* postfix = nullptr;
    int pos = 0;
    bool done = true;
    int steps = 0;
    static constexpr int MAX_STEPS = 10'000'000;

    // --- I/O ---
    std::function<void(const std::string&)> output_cb;
    std::function<std::string()>            input_cb;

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

    double get_double(Value v) const {
        return holds_alternative<double>(v) ? get<double>(v) : get<int>(v);
    }
    bool get_bool(Value v) const {
        return holds_alternative<double>(v) ? get<double>(v) != 0.0 : get<int>(v) != 0;
    }

    Value pop_val() {
        if (st.empty()) throw runtime_error("Ошибка интерпретатора: стек пуст!");
        StackItem item = st.top(); st.pop();
        return item.is_var ? item.symbol->value : item.val;
    }
    Symbol* pop_var() {
        if (st.empty()) throw runtime_error("Ошибка интерпретатора: стек пуст!");
        StackItem item = st.top(); st.pop();
        if (!item.is_var) throw runtime_error("Ошибка интерпретатора: ожидалась переменная!");
        return item.symbol;
    }
    void push_val(Value val)             { st.push({ false, nullptr, val }); }
    void push_var(Symbol* symbol)        { st.push({ true, symbol, 0 }); }

public:
    Interpretator() = default;

    void set_output_callback(std::function<void(const std::string&)> cb) { output_cb = std::move(cb); }
    void set_input_callback(std::function<std::string()> cb)              { input_cb  = std::move(cb); }

    void setup(vector<PostfixEntry>& px) {
        while (!st.empty()) st.pop();
        postfix = &px;
        pos = 0;
        steps = 0;
        done = (px.empty());
    }

    bool step() {
        if (done) return false;
        if (!postfix || pos >= (int)postfix->size()) { done = true; return false; }

        if (++steps > MAX_STEPS)
            throw runtime_error("Остановка: превышено максимальное количество шагов (возможно, бесконечный цикл)");

        PostfixEntry e = (*postfix)[pos];

        if (e.type == etVar)        { push_var(e.symbol); pos++; }
        else if (e.type == etConst) { push_val(e.symbol->value); pos++; }
        else if (e.type == etCmdPtr){ push_val(e.cmd_or_addr); pos++; }
        else if (e.type == etCmd) {
            switch (e.cmd_or_addr) {
            case JMP: {
                pos = (int)get_double(pop_val());
                break;
            }
            case JZ: {
                int addr = (int)get_double(pop_val());
                Value cond = pop_val();
                pos = get_bool(cond) ? pos + 1 : addr;
                break;
            }
            case SET: { Value v = pop_val(); Symbol* s = pop_var(); s->value = v; pos++; break; }
            case ADD: { Value b = pop_val(), a = pop_val(); push_val(add_val(a,b)); pos++; break; }
            case SUB: { Value b = pop_val(), a = pop_val(); push_val(sub_val(a,b)); pos++; break; }
            case MUL: { Value b = pop_val(), a = pop_val(); push_val(mul_val(a,b)); pos++; break; }
            case DIV: {
                Value b = pop_val(), a = pop_val();
                if (get_double(b) == 0.0) throw runtime_error("Деление на ноль!");
                push_val(div_val(a,b)); pos++; break;
            }
            case AND: { Value b = pop_val(), a = pop_val(); push_val(get_bool(a)&&get_bool(b)); pos++; break; }
            case OR:  { Value b = pop_val(), a = pop_val(); push_val(get_bool(a)||get_bool(b)); pos++; break; }
            case NOT: { Value a = pop_val(); push_val(!get_bool(a)); pos++; break; }
            case CMPE:  { Value b=pop_val(),a=pop_val(); push_val(get_double(a)==get_double(b)); pos++; break; }
            case CMPNE: { Value b=pop_val(),a=pop_val(); push_val(get_double(a)!=get_double(b)); pos++; break; }
            case CMPL:  { Value b=pop_val(),a=pop_val(); push_val(get_double(a)< get_double(b)); pos++; break; }
            case CMPLE: { Value b=pop_val(),a=pop_val(); push_val(get_double(a)<=get_double(b)); pos++; break; }
            case CMPG:  { Value b=pop_val(),a=pop_val(); push_val(get_double(a)> get_double(b)); pos++; break; }
            case CMPGE: { Value b=pop_val(),a=pop_val(); push_val(get_double(a)>=get_double(b)); pos++; break; }
            case INP: {
                Symbol* var = pop_var();
                string input;
                if (input_cb) input = input_cb();
                else          { cout << "> "; cin >> input; }
                if (input.find('.') != string::npos) var->value = stod(input);
                else                                 var->value = stoi(input);
                pos++; break;
            }
            case OUT: {
                Value v = pop_val();
                ostringstream oss;
                if (holds_alternative<double>(v)) oss << get<double>(v);
                else                              oss << get<int>(v);
                oss << "\n";
                if (output_cb) output_cb(oss.str());
                else           cout << oss.str();
                pos++; break;
            }
            default: pos++; break;
            }
        }

        if (pos >= (int)postfix->size()) done = true;
        return true;
    }


    int current_line() const {
        if (!postfix) return -1;
        if (pos >= 0 && pos < (int)postfix->size())
            return (*postfix)[pos].line;
        return -1;
    }

    int current_pos() const { return pos; }
    bool finished()   const { return done; }

    void run() {
        while (step()) {}
    }

    ~Interpretator() = default;
};
#endif