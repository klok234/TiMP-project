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
    string text = oss.str();;

    f.close();

    try
    {
        if (l.lex_analysis(text)) {
            cout << "\nЛексемы:\n";
            for (Lex* p = l.pFirst; p; p = p->next) {
                cout << "pos=" << p->pos
                    << " type=" << l.lex_type_name(p->type)
                    << " index=" << p->index << "\n";
            }

            cout << "\nТаблица идентификаторов:\n";
            for (size_t i = 0; i < l.varTable.size(); ++i)
                cout << i << ": " << l.varTable[i].first << "\n";

            cout << "\nТаблица констант:\n";
            for (size_t i = 0; i < l.constTable.size(); ++i)
                cout << i << ": " << l.constTable[i] << "\n";
            p = l.pFirst;
            if (program()) {
                cout << "УСПЕХ: Синтаксис программы верен!\n";
            }
        }
    }
    catch (const std::exception& e)
    {
        cout << e.what();
    }
    

    while (l.pFirst) {
        Lex* tmp = l.pFirst;
        l.pFirst = l.pFirst->next;
        delete tmp;
    }
    return 0;
}
