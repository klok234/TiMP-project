#include <vector>

enum EEntryType { etCmd, etVar, etConst, etCmdPtr };

enum ECmd {
    JMP, JZ, SET, ADD, SUB, MUL, DIV,
    AND, OR, NOT,
    CMPE, CMPNE, CMPL, CMPLE, CMPG, CMPGE,
    INP, OUT
};

struct PostfixEntry {
    EEntryType type;
    Symbol* symbol;
    int cmd_or_addr;
    int line = 0;
};

class Postfix {

public:
    std::vector<PostfixEntry> postfix;
    int current_line = 0;
    Postfix() = default;

    int write_cmd(ECmd cmd) {
        postfix.push_back({ etCmd, nullptr, (int)cmd, current_line });
        return (int)postfix.size() - 1;
    }

    int write_var(Symbol* s) {
        postfix.push_back({ etVar, s, 0, current_line });
        return (int)postfix.size() - 1;
    }

    int write_const(Symbol* s) {
        postfix.push_back({ etConst, s, 0, current_line});
        return (int)postfix.size() - 1;
    }

    int write_cmd_ptr(int ptr) {
        postfix.push_back({ etCmdPtr, nullptr, ptr, current_line });
        return (int)postfix.size() - 1;
    }

    void set_cmd_ptr(int ind, int ptr) {
        postfix[ind].cmd_or_addr = ptr;
    }

    static std::string postfix_type_name(int t) {
        switch (t) {
        case JMP: return  "JMP";
        case JZ: return  "JZ";
        case SET: return  "SET";
        case ADD: return  "ADD";
        case SUB: return  "SUB";
        case MUL: return  "MUL";
        case DIV: return  "DIV";
        case AND: return  "AND";
        case OR: return  "OR";
        case NOT: return  "NOT";
        case CMPE: return  "CMPE";
        case CMPNE: return  "CMPNE";
        case CMPL: return  "CMPL";
        case CMPLE: return  "CMPLE";
        case CMPG: return  "CMPG";
        case CMPGE: return  "CMPGE";
        case INP: return  "INP";
        case OUT: return  "OUT";
        }
    }
    ~Postfix() {}
};
