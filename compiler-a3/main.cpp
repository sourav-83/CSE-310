#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include "antlr4-runtime.h"
#include "CSubsetLexer.h"
#include "CSubsetParser.h"
#include "CSubsetVisitorImpl.h"
#include "SymbolTable.hpp"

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

    // ---- open output files ----
    lexLogFile.open("lex_debug.txt"); // Lexer.g4 writes here, kept separate from log.txt
    ofstream ruleLogFile("log.txt");
    ofstream errorFile("error.txt");

    // ---- lex + parse ----
    ANTLRInputStream input(source);
    CSubsetLexer lexer(&input);
    CommonTokenStream tokens(&lexer);
    CSubsetParser parser(&tokens);
    lexer.removeErrorListeners();
    parser.removeErrorListeners();
    CSubsetParser::StartContext* tree = parser.start();

    // ---- symbol table + semantic pass ----
    SymbolTable symTab(30);
    CSubsetVisitorImpl visitor(&symTab, ruleLogFile, errorFile);
    visitor.setTotalLines(totalLines);
    visitor.visit(tree);

    ruleLogFile.close();
    lexLogFile.close();
    errorFile.close();

    cout << "Parsing completed. Errors: " << visitor.getErrorCount() << endl;

    return 0;
}
