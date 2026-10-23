#include <iostream>
#include <fstream>
#include "Lexical.h"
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

            cout << "\nТаблица идентификаторов:\n";
            auto var_table = s.l.get_var_table();
            for (size_t i = 0; i < var_table.size(); ++i)
                cout << i << ": " << var_table[i].first << "\n";

            cout << "\nТаблица констант:\n";
            auto const_table = s.l.get_const_table();
            for (size_t i = 0; i < const_table.size(); ++i)
                cout << i << ": " << const_table[i] << "\n";
            p = s.l.get_lexical();
            if (s.program(p)) {
                cout << "УСПЕХ: Синтаксис программы верен!\n";
                cout << "\n=== ПОЛИЗ ===\n";
                auto px = s.get_postfix();

                for (size_t i = 0; i < px.size(); ++i) {
                    cout << i << ": ";
                    if (px[i].type == etCmd) {
                        cout << Postfix::postfix_type_name(px[i].index);
                    }
                    else if (px[i].type == etVar) {
                        cout << "VAR(" << var_table[px[i].index].first << ")";
                    }
                    else if (px[i].type == etConst) {
                        cout << "CONST(" << const_table[px[i].index] << ")";
                    }
                    else if (px[i].type == etCmdPtr) {
                        cout << "ADDR(" << px[i].index << ")";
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
