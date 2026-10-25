#include <iostream>
#include <fstream>
#include "Syntax.h"


int main() {
    system("chcp 65001 > nul");
    ifstream f;
    f.open("D:\\programming\\lab_5sem\\TiMP-project\\testprog.mlb");

    ostringstream oss;
    oss << f.rdbuf();
    string text = oss.str();

    f.close();

    Syntax s;

    try
    {
        if (s.l.lex_analysis(text)) {
            cout << "\nЛексемы:\n";
            auto p = s.l.get_lexical();
            for (; p; p = p->next) {
                cout << "pos=" << p->pos
                    << " type=" << Lexical::lex_type_name(p->type)
                    << " index=" << p->index << "\n";
            }

            cout << "\nТаблица символов:\n";
            auto table = s.l.get_symbol_table();
            int i = 0;
            for (auto & node : table)
                cout << ++i << ": " << node.value.name << "\n";

            p = s.l.get_lexical();
            if (s.program(p)) {
                cout << "УСПЕХ: Синтаксис программы верен!\n";
                cout << "\n=== ПОЛИЗ ===\n";
                auto px = s.get_postfix();

                for (size_t i = 0; i < px.size(); ++i) {
                    cout << i << ": ";
                    if (px[i].type == etCmd) {
                        cout << Postfix::postfix_type_name(px[i].cmd_or_addr);
                    }
                    else if (px[i].type == etVar) {
                        cout << "VAR(" << px[i].symbol->name << ")";
                    }
                    else if (px[i].type == etConst) {
                        cout << "CONST(" << px[i].symbol->name << ")" << (std::holds_alternative<int>(px[i].symbol->value) ? " int" : " double");
                    }
                    else if (px[i].type == etCmdPtr) {
                        cout << "ADDR(" << px[i].cmd_or_addr << ")";
                    }
                    cout << "\n";
                }
            }
        }
    }
    catch (const std::exception& e)
    {
        cout << e.what();
    }
    
    return 0;
}
