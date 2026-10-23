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
    int index;
};

class Postfix {

public:
    std::vector<PostfixEntry> postfix;

    Postfix() = default;

    int write_cmd(ECmd cmd) {
        postfix.push_back({ etCmd, (int)cmd });
        return (int)postfix.size() - 1;
    }

    int write_var(int ind) {
        postfix.push_back({ etVar, ind });
        return (int)postfix.size() - 1;
    }

    int write_const(int ind) {
        postfix.push_back({ etConst, ind });
        return (int)postfix.size() - 1;
    }

    int write_cmd_ptr(int ptr) {
        postfix.push_back({ etCmdPtr, ptr });
        return (int)postfix.size() - 1;
    }

    void set_cmd_ptr(int ind, int ptr) {
        postfix[ind].index = ptr;
    }

    static const char* postfix_type_name(int t) {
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
