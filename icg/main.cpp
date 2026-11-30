#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include "antlr4-runtime.h"
#include "CSubsetLexer.h"
#include "CSubsetParser.h"
#include "CSubsetVisitorImpl.h"
#include "SymbolTable.hpp"
#include "Optimizer.hpp"

using namespace antlr4;
using namespace std;

ofstream lexLogFile; // used by Lexer.g4's writeIntoLexLogFile()

int main(int argc, const char* argv[]) {
    if (argc < 2) {
        cerr << "Usage: " << argv[0] << " <input_file>" << endl;
        return 1;
    }

    // ---- read whole source (also used to count total lines) ----
    ifstream inputFile(argv[1]);
    if (!inputFile.is_open()) {
        cerr << "Error opening input file: " << argv[1] << endl;
        return 1;
    }
    stringstream buffer;
    buffer << inputFile.rdbuf();
    string source = buffer.str();
    inputFile.close();

    int totalLines = 0;
    {
        stringstream ss(source);
        string line;
        while (getline(ss, line)) totalLines++;
    }


    // ---- lex + parse ----
    lexLogFile.open("lex_debug.txt");

    ANTLRInputStream input(source);
    CSubsetLexer lexer(&input);
    CommonTokenStream tokens(&lexer);
    CSubsetParser parser(&tokens);
    lexer.removeErrorListeners();
    parser.removeErrorListeners();
    CSubsetParser::StartContext* tree = parser.start();

    // ---- symbol table + semantic pass ----
    SymbolTable symTab(30);

    ofstream asmFile("my_code.asm");
    if (!asmFile.is_open())
    {
        cerr << "Error opening code.asm for writing" << endl;
    }


    CSubsetVisitorImpl visitor(&symTab, asmFile);
    visitor.setTotalLines(totalLines);
    visitor.visit(tree);

    asmFile.close();
    lexLogFile.close();

    runPeepholeOptimizer("my_code.asm", "optimized_code.asm");

    cout << "Intermediate code generated: my_code.asm" << endl;
    cout << "Optimized code generated: optimized_code.asm" << endl;

    return 0;
}
