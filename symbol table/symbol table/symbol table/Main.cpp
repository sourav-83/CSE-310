#include <iostream>
#include <fstream>
#include <string>
#include "SymbolTable.hpp"
using namespace std;

const int MAX_TOKENS = 64;

struct TokenList {
    string tokens[MAX_TOKENS];
    int count;
    TokenList() : count(0) {}

    void add(const string& s) {
        if (count < MAX_TOKENS) tokens[count++] = s;
    }

    string& operator[](int i)       { return tokens[i]; }
    const string& operator[](int i) const { return tokens[i]; }
};

// ---------- Helpers ----------

string trim(const string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

// Split on whitespace manually — no istringstream, no vector
TokenList split(const string& s) {
    TokenList result;
    int len = (int)s.length();
    int i = 0;
    while (i < len) {
        // skip whitespace
        while (i < len && (s[i] == ' ' || s[i] == '\t')) i++;
        if (i >= len) break;
        // collect token
        int start = i;
        while (i < len && s[i] != ' ' && s[i] != '\t') i++;
        result.add(s.substr(start, i - start));
    }
    return result;
}

// Build a SymbolInfo from parsed tokens (starting after the 'I' command letter)
// tokens[0]=name  tokens[1]=type  tokens[2..]=extra
SymbolInfo* buildSymbol(TokenList& tokens, int offset, int count) {
    // count = number of tokens starting from offset
    if (count < 2) return nullptr;

    string name = tokens[offset];
    string type = tokens[offset + 1];
    SymbolInfo* sym = new SymbolInfo(name, type);

    if (type == "FUNCTION") {
        if (count >= 3) {
            sym->setReturnType(tokens[offset + 2]);
            for (int i = offset + 3; i < offset + count; i++)
                sym->addParam(tokens[i]);
        }
    } else if (type == "STRUCT" || type == "UNION") {
        // pairs: type fieldname type fieldname ...
        for (int i = offset + 2; i + 1 < offset + count; i += 2)
            sym->addField(tokens[i], tokens[i + 1]);
    }
    return sym;
}

// ---------- main ----------

int main(int argc, char* argv[]) {
    if (argc < 3) {
        cerr << "Usage: " << argv[0] << " <input_file> <output_file>\n";
        return 1;
    }

    ifstream fin(argv[1]);
    if (!fin) { cerr << "Cannot open input file: " << argv[1] << "\n"; return 1; }

    ofstream fout(argv[2]);
    if (!fout) { cerr << "Cannot open output file: " << argv[2] << "\n"; return 1; }

    // First line: number of buckets
    int numBuckets = 0;
    fin >> numBuckets;
    fin.ignore();

    SymbolTable symTable(numBuckets);
    fout << "\tScopeTable# 1 created\n";

    string line;
    int cmdNumber = 0;

    while (getline(fin, line)) {
        line = trim(line);
        if (line.empty()) continue;

        TokenList tokens = split(line);
        if (tokens.count == 0) continue;

        char cmd = tokens[0][0];

        // --- Pre-validate before committing a Cmd label ---
        bool paramError = false;
        bool validCmd   = true;

        if (cmd == 'I' || cmd == 'L' || cmd == 'D' ||
            cmd == 'P' || cmd == 'S' || cmd == 'E' || cmd == 'Q' || cmd == 'M') {

            if (cmd == 'L' && tokens.count != 2)
                paramError = true;
            else if (cmd == 'D' && tokens.count != 2)
                paramError = true;
            else if (cmd == 'P' && (tokens.count != 2 ||
                     (tokens[1] != "A" && tokens[1] != "C")))
                validCmd = false;   // P X etc. — silently skip
            else if (cmd == 'S' && tokens.count != 1)
                paramError = true;
            else if (cmd == 'E' && tokens.count != 1)
                paramError = true;
            else if (cmd == 'E' && !symTable.canExitScope())
                validCmd = false;   // would pop root — silently skip

        } else {
            validCmd = false;       // unknown command — silently skip
        }

        if (!validCmd && !paramError) continue;

        cmdNumber++;
        fout << "Cmd " << cmdNumber << ": " << line << "\n";

        if (cmd == 'Q') {
            symTable.quit(fout);
            break;
        }

        if (paramError) {
            fout << "\tNumber of parameters mismatch for the command " << cmd << "\n";
            continue;
        }

        switch (cmd) {
            case 'I': {
                if (tokens.count < 3) {
                    fout << "\tNumber of parameters mismatch for the command I\n";
                    break;
                }
                // tokens[1..] are the symbol tokens; offset=1, count=tokens.count-1
                SymbolInfo* sym = buildSymbol(tokens, 1, tokens.count - 1);
                if (!sym)
                    fout << "\tNumber of parameters mismatch for the command I\n";
                else
                    symTable.insert(sym, fout);
                break;
            }
            case 'L':
                symTable.lookUp(tokens[1], fout);
                break;
            case 'D':
                symTable.remove(tokens[1], fout);
                break;
            case 'P':
                if (tokens[1] == "A") symTable.printAll(fout);
                else                  symTable.printCurrent(fout);
                break;
            case 'S':
                symTable.enterScope(fout);
                break;
            case 'E':
                symTable.exitScope(fout);
                break;
            case 'M':
                symTable.merge(fout);
                break;

            default:
                break;
        }
    }

    fin.close();
    fout.close();
    return 0;
}