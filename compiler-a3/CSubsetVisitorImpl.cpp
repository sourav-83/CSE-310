#include "CSubsetVisitorImpl.h"
#include "CSubsetParser.h"
#include <sstream>
#include <cstdio>
#include <cctype>



// ================= text reconstruction =================

std::string CSubsetVisitorImpl::childText(antlr4::tree::ParseTree* node) {
    if (auto term = dynamic_cast<antlr4::tree::TerminalNode*>(node)) {
        antlr4::Token* sym = term->getSymbol();
        if (sym->getType() == CSubsetParser::CONST_FLOAT) {
            // sample logs always show float constants normalized to 2 decimals
            double v = std::stod(term->getText());
            char buf[64];
            snprintf(buf, sizeof(buf), "%.2f", v);
            return std::string(buf);
        }
        return term->getText();
    }
    auto it = textOf.find(node);
    if (it != textOf.end()) return it->second;
    return node->getText(); 
}

std::string CSubsetVisitorImpl::buildText(antlr4::ParserRuleContext* ctx) {
    std::string s;
    for (auto child : ctx->children) {
        std::string t = childText(child);
        if (t.empty()) continue;
        if (!s.empty()) {
            char last = s.back();
            char first = t.front();
            bool lastIsWord = std::isalnum((unsigned char)last) || last == '_';
            bool firstIsWord = std::isalnum((unsigned char)first) || first == '_';
            if (lastIsWord && firstIsWord) s += ' ';
        }
        s += t;
    }
    return s;
}

// ================= logging =================

void CSubsetVisitorImpl::logRule(antlr4::ParserRuleContext* ctx, const std::string& lhs, const std::string& rhs, int overrideLine) {
    std::string text = textOf.count(ctx) ? textOf[ctx] : buildText(ctx);
    int line = (overrideLine != -1) ? overrideLine : ctx->getStart()->getLine();
    logFile << "Line " << line << ": " << lhs << " : " << rhs << "\n\n" << text << "\n\n";
}

void CSubsetVisitorImpl::reportError(int line, const std::string& msg) {
    std::string entry = "Error at line " + std::to_string(line) + ": " + msg + "\n\n";
    errorFile << entry;
    logFile << entry;
    errorCount++;
}

ExprInfo CSubsetVisitorImpl::getInfo(antlr4::tree::ParseTree* node) {
    auto it = typeOf.find(node);
    if (it != typeOf.end()) return it->second;
    return ExprInfo(); // default: int, not array, not const-zero
}

// ================= symbol table helpers =================

void CSubsetVisitorImpl::insertVariable(antlr4::Token* idTok, const std::string& type, bool isArr, int arrSize, bool isParam) {
    std::string name = idTok->getText();
    int line = idTok->getLine();

    if (type == "void") {
        if (isParam) {
            reportError(line, "Variable type cannot be void");
        }
        return;
    }
    if (symTab->existsInCurrentScope(name)) {
        reportError(line, "Multiple declaration of " + name + (isParam ? " in parameter" : ""));
        return;
    }
    std::string idType = "ID";
    SymbolInfo* sym = new SymbolInfo(name, idType);
    sym->setVarType(type);
    if (isArr) { sym->setIsArray(true); sym->setArray(arrSize); }
    symTab->insert(sym, logFile);
}

void CSubsetVisitorImpl::beginFunctionOccurrence(antlr4::Token* idTok, const std::string& retType, bool isDefinition) {
    std::string name = idTok->getText();
    tempParamTypes.clear();
    tempParamHasName.clear();
    pendingFuncError.clear();

    if (symTab->existsInCurrentScope(name)) {
        SymbolInfo* existing = symTab->getFromCurrentScope(name);
        if (!existing->getIsFunc()) {
            pendingFuncError = "Multiple declaration of " + name;
            funcOccurrenceSym = nullptr;
            funcOccurrenceIsFirst = false;
            return;
        }
        if (isDefinition) {
            if (existing->getFuncReturnType() != retType) {
                pendingFuncError = "Return type mismatch with function declaration in function " + name;
            }
            existing->setIsDefined(true);
        }
        funcOccurrenceSym = existing;
        funcOccurrenceIsFirst = false; 
        return;
    }

    std::string idType = "ID";
    SymbolInfo* sym = new SymbolInfo(name, idType);
    sym->setIsFunc(true);
    sym->setFuncReturnType(retType);
    if (isDefinition) sym->setIsDefined(true);
    symTab->insert(sym, logFile);
    funcOccurrenceSym = sym;
    funcOccurrenceIsFirst = true;
}

void CSubsetVisitorImpl::recordParamType(const std::string& type) {
    if (funcOccurrenceIsFirst && funcOccurrenceSym) {
        std::vector<std::string> v = funcOccurrenceSym->getParamTypeList();
        v.push_back(type);
        funcOccurrenceSym->setParamTypeList(v);
    } else {
        tempParamTypes.push_back(type);
    }
}

void CSubsetVisitorImpl::recordParamName(bool hasName) {
    tempParamHasName.push_back(hasName);
}

std::string CSubsetVisitorImpl::extractDeletedTokensBefore(antlr4::ParserRuleContext* ctx) {
    std::string out;
    for (auto child : ctx->children) {
        if (auto err = dynamic_cast<antlr4::tree::ErrorNode*>(child)) {
            if (!out.empty()) out += " ";
            out += err->getText();
        }
    }
    return out;
}

void CSubsetVisitorImpl::endFunctionOccurrence(antlr4::Token* idTok) {
    
    if (!pendingFuncError.empty()) {
        reportError(idTok->getLine(), pendingFuncError);
        pendingFuncError.clear();
    }
    if (!funcOccurrenceSym) return;
    if (!funcOccurrenceIsFirst) {
        int existingCount = (int) funcOccurrenceSym->getParamTypeList().size();
        if ((int) tempParamTypes.size() != existingCount) {
            reportError(idTok->getLine(),
                "Total number of arguments mismatch with declaration in function " + funcOccurrenceSym->getName());
        }
    }
    funcOccurrenceSym = nullptr;
}


// ================= start / program / unit =================

std::any CSubsetVisitorImpl::visitStart(CSubsetParser::StartContext *ctx) {
    visit(ctx->program());
    int line = ctx->getStart()->getLine();
    logFile << "Line " << line << ": start : program\n\n\n\n";
    symTab->printCurrent(logFile);
    logFile << "\n\nTotal lines: " << totalLines << "\nTotal errors: " << errorCount << "\n\n";
    return {};
}

std::any CSubsetVisitorImpl::visitProgramMulti(CSubsetParser::ProgramMultiContext *ctx) {
    visit(ctx->program());
    bool prevWasFuncDef = lastUnitWasFuncDef; // status of the unit already accumulated so far
    visit(ctx->unit());
    std::string programText = textOf.count(ctx->program()) ? textOf[ctx->program()] : buildText(ctx->program());
    std::string unitText = textOf.count(ctx->unit()) ? textOf[ctx->unit()] : buildText(ctx->unit());

    std::string sep = prevWasFuncDef ? "\n\n" : "\n";
    std::string text = programText + sep + unitText;
    textOf[ctx] = text;
    int line = ctx->unit()->getStart()->getLine();
    logFile << "Line " << line << ": program : program unit\n\n" << text << "\n\n\n"
            << (lastUnitWasFuncDef ? "\n" : "");
    return {}; 
}

std::any CSubsetVisitorImpl::visitProgramSingle(CSubsetParser::ProgramSingleContext *ctx) {
    visit(ctx->unit());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    int line = ctx->getStart()->getLine();
    logFile << "Line " << line << ": program : unit\n\n" << text << "\n\n\n"
            << (lastUnitWasFuncDef ? "\n" : "");
    return {};
}

std::any CSubsetVisitorImpl::visitUnitVar(CSubsetParser::UnitVarContext *ctx) {
    visit(ctx->var_declaration());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    lastUnitWasFuncDef = false;
    logFile << "Line " << ctx->getStart()->getLine() << ": unit : var_declaration\n\n" << text << "\n\n\n";
    return {};
}

std::any CSubsetVisitorImpl::visitUnitFuncDecl(CSubsetParser::UnitFuncDeclContext *ctx) {
    visit(ctx->func_declaration());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    lastUnitWasFuncDef = false;
    logFile << "Line " << ctx->getStart()->getLine() << ": unit : func_declaration\n\n" << text << "\n\n\n";
    return {};
}

std::any CSubsetVisitorImpl::visitUnitFuncDef(CSubsetParser::UnitFuncDefContext *ctx) {
    visit(ctx->func_definition());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    lastUnitWasFuncDef = true;
    logFile << "Line " << ctx->getStart()->getLine() << ": unit : func_definition\n\n" << text << "\n\n\n\n";
    return {};
}

// ================= function declaration / definition =================

std::any CSubsetVisitorImpl::visitFuncDeclParams(CSubsetParser::FuncDeclParamsContext *ctx) {
    visit(ctx->type_specifier());
    std::string retType = pendingType;
    antlr4::Token* idTok = ctx->ID()->getSymbol();

    beginFunctionOccurrence(idTok, retType, false);
    symTab->enterScope();
    pendingType = "";
    visit(ctx->parameter_list());
    endFunctionOccurrence(idTok);
    std::string deleted = extractDeletedTokensBefore(ctx);
    if (!deleted.empty()) {
        reportError(idTok->getLine(), "syntax error, unexpected token(s) '" + deleted + "' before ')'");
    }
    symTab->exitScope(logFile); // declaration: discard param scope silently, never print

    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "func_declaration", "type_specifier ID LPAREN parameter_list RPAREN SEMICOLON");
    logFile << "\n";
    return {};
}

std::any CSubsetVisitorImpl::visitFuncDeclNoParams(CSubsetParser::FuncDeclNoParamsContext *ctx) {
    visit(ctx->type_specifier());
    std::string retType = pendingType;
    antlr4::Token* idTok = ctx->ID()->getSymbol();

    beginFunctionOccurrence(idTok, retType, false);
    symTab->enterScope();
    endFunctionOccurrence(idTok);
    symTab->exitScope(logFile);

    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "func_declaration", "type_specifier ID LPAREN RPAREN SEMICOLON");
    logFile << "\n";
    return {};
}

std::any CSubsetVisitorImpl::visitFuncDefParams(CSubsetParser::FuncDefParamsContext *ctx) {
    visit(ctx->type_specifier());
    std::string retType = pendingType;
    antlr4::Token* idTok = ctx->ID()->getSymbol();

    beginFunctionOccurrence(idTok, retType, true);
    symTab->enterScope();
    pendingType = "";
    visit(ctx->parameter_list());
    endFunctionOccurrence(idTok);

    std::string deleted = extractDeletedTokensBefore(ctx);
    if (!deleted.empty()) {
        reportError(idTok->getLine(), "syntax error, unexpected token(s) '" + deleted + "' before ')'");
    }
    std::string funcName = idTok->getText();
    for (size_t i = 0; i < tempParamHasName.size(); i++) {
        if (!tempParamHasName[i]) {
            reportError(idTok->getLine(),
                std::to_string(i + 1) + "th parameter's name not given in function definition of " + funcName);
        }
    }

    suppressCompoundScope = true;
    visit(ctx->compound_statement()); 

    logFile << "\n\n";
    symTab->exitScopeWithPrint(logFile); 
    logFile << "\n\n\n";
    symTab->printCurrent(logFile);       
    logFile << "\n\n";

    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "func_definition", "type_specifier ID LPAREN parameter_list RPAREN compound_statement");
    logFile << "\n";
    return {};
}

std::any CSubsetVisitorImpl::visitFuncDefNoParams(CSubsetParser::FuncDefNoParamsContext *ctx) {
    // Visit the return type as usual
    visit(ctx->type_specifier());
    std::string retType = pendingType;
    antlr4::Token* idTok = ctx->ID()->getSymbol();

    beginFunctionOccurrence(idTok, retType, true);
    symTab->enterScope();

       
        int line = ctx->getStart()->getLine();
        bool sawParam = false;

        int lp = -1, rp = -1;
        for (size_t i = 0; i < ctx->children.size(); ++i) {
            if (auto term = dynamic_cast<antlr4::tree::TerminalNode*>(ctx->children[i])) {
                std::string tok = term->getText();
                if (tok == "(") lp = (int)i;
                else if (tok == ")") { rp = (int)i; break; }
            }
        }
        if (lp != -1 && rp != -1 && rp > lp + 1) {
            for (int i = lp + 1; i < rp; ++i) {
                auto child = ctx->children[i];
                if (auto term = dynamic_cast<antlr4::tree::TerminalNode*>(child)) {
                    std::string t = term->getText();
                    if (t == "int" || t == "float" || t == "void") {

                        sawParam = true;
                        logFile << "Line " << term->getSymbol()->getLine() << ": type_specifier : "
                                << (t == "int" ? "INT" : (t == "float" ? "FLOAT" : "VOID"))
                                << "\n\n" << t << "\n\n";
                        recordParamType(t == "int" ? "int" : (t == "float" ? "float" : "void"));
                        if (i + 1 < rp) {
                            if (auto nxt = dynamic_cast<antlr4::tree::TerminalNode*>(ctx->children[i+1])) {
                                std::string nxtt = nxt->getText();
                                if (nxtt != "," && nxtt != ")" && nxtt != "(" && nxtt != "int" && nxtt != "float" && nxtt != "void") {
                                    recordParamName(true);
                                    insertVariable(nxt->getSymbol(), (t == "int" ? "int" : (t == "float" ? "float" : "void")), false, 0, true);
                                    logFile << "Line " << nxt->getSymbol()->getLine() << ": parameter_list : type_specifier ID\n\n"
                                            << t << " " << nxtt << "\n\n";
                                    continue;
                                }
                            }
                        }
                        recordParamName(false);
                        logFile << "Line " << term->getSymbol()->getLine() << ": parameter_list : type_specifier\n\n"
                                << t << "\n\n";
                    }
                } else if (auto err = dynamic_cast<antlr4::tree::ErrorNode*>(child)) {
                    
                    std::string et = err->getText();
                    if (et.find("int") != std::string::npos || et.find("float") != std::string::npos || et.find("void") != std::string::npos) {
                        sawParam = true;
                        std::string t = (et.find("int") != std::string::npos) ? "int" : (et.find("float") != std::string::npos ? "float" : "void");
                        int useLine = idTok ? idTok->getLine() : ctx->getStart()->getLine();
                        logFile << "Line " << useLine << ": type_specifier : "
                                << (t == "int" ? "INT" : (t == "float" ? "FLOAT" : "VOID"))
                                << "\n\n" << t << "\n\n";
                        recordParamType(t == "int" ? "int" : (t == "float" ? "float" : "void"));
                        recordParamName(false);
                        logFile << "Line " << useLine << ": parameter_list : type_specifier\n\n" << t << "\n\n";
                    } else {
                        sawParam = true;
                    }
                }
            }
        }


    endFunctionOccurrence(idTok);

    std::string deleted = extractDeletedTokensBefore(ctx);
    if (!deleted.empty()) {
        reportError(idTok->getLine(), "syntax error, unexpected token(s) '" + deleted + "' before ')'");
    }


    std::string funcName = idTok->getText();
    for (size_t i = 0; i < tempParamHasName.size(); i++) {
        if (!tempParamHasName[i]) {
            reportError(idTok->getLine(),
                std::to_string(i + 1) + "th parameter's name not given in function definition of " + funcName);
        }
    }

    suppressCompoundScope = true;
    visit(ctx->compound_statement());

    logFile << "\n\n";
    symTab->exitScopeWithPrint(logFile);
    logFile << "\n\n\n";
    symTab->printCurrent(logFile);
    logFile << "\n\n";

    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "func_definition", "type_specifier ID LPAREN RPAREN compound_statement");
    logFile << "\n";
    return {};
}

// ================= parameter_list =================

std::any CSubsetVisitorImpl::visitParamSingleId(CSubsetParser::ParamSingleIdContext *ctx) {
    visit(ctx->type_specifier());
    std::string type = pendingType;
    recordParamType(type);
    recordParamName(true);
    insertVariable(ctx->ID()->getSymbol(), type, false, 0, true);
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "parameter_list", "type_specifier ID");
    return {};
}

std::any CSubsetVisitorImpl::visitParamSingleType(CSubsetParser::ParamSingleTypeContext *ctx) {
    visit(ctx->type_specifier());
    std::string type = pendingType;
    recordParamType(type);
    bool hasAddop = false;
    for (auto child : ctx->children) {
        if (auto term = dynamic_cast<antlr4::tree::TerminalNode*>(child)) {
            if (term->getSymbol()->getType() == CSubsetParser::ADDOP) {
                hasAddop = true; break;
            }
        }
    }
    recordParamName(false);
    std::string text;
    if (hasAddop) {
        text = pendingType; 
    } else {
        text = buildText(ctx);
    }

    textOf[ctx] = text;
    logRule(ctx, "parameter_list", "type_specifier");

    if (hasAddop) {
        int line = ctx->getStart()->getLine();
        reportError(line, "syntax error, unexpected token(s) '-' before ')'");
    }
    return {};
}

std::any CSubsetVisitorImpl::visitParamListId(CSubsetParser::ParamListIdContext *ctx) {
    visit(ctx->parameter_list());
    visit(ctx->type_specifier());
    std::string type = pendingType;
    recordParamType(type);
    recordParamName(true);
    insertVariable(ctx->ID()->getSymbol(), type, false, 0, true);
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "parameter_list", "parameter_list COMMA type_specifier ID", ctx->type_specifier()->getStart()->getLine());
    return {};
}

std::any CSubsetVisitorImpl::visitParamListType(CSubsetParser::ParamListTypeContext *ctx) {
    visit(ctx->parameter_list());
    visit(ctx->type_specifier());
    std::string type = pendingType;
    recordParamType(type);
    bool hasAddop = false;
    for (auto child : ctx->children) {
        if (auto term = dynamic_cast<antlr4::tree::TerminalNode*>(child)) {
            if (term->getSymbol()->getType() == CSubsetParser::ADDOP) {
                hasAddop = true; break;
            }
        }
    }
    recordParamName(false);
    std::string text;
    if (hasAddop) {
        text = pendingType; 
    } else {
        text = buildText(ctx);
    }
    textOf[ctx] = text;
    logRule(ctx, "parameter_list", "parameter_list COMMA type_specifier", ctx->type_specifier()->getStart()->getLine());
    if (hasAddop) {
        int line = ctx->getStart()->getLine();
        reportError(line, "syntax error, unexpected token(s) '-' before ')'");
    }
    return {};
}

// ================= compound_statement =================

std::any CSubsetVisitorImpl::visitCompoundWithStmts(CSubsetParser::CompoundWithStmtsContext *ctx) {
    bool isFuncBody = suppressCompoundScope;
    suppressCompoundScope = false;
    if (!isFuncBody) symTab->enterScope();

    visit(ctx->statements());

    std::string stmtsText = textOf.count(ctx->statements()) ? textOf[ctx->statements()] : buildText(ctx->statements());
    std::string text = "{\n" + stmtsText + "\n}";
    textOf[ctx] = text;
    logRule(ctx, "compound_statement", "LCURL statements RCURL");
    logFile << "\n";

    if (!isFuncBody) {
        logFile << "\n\n";
        symTab->exitScopeWithPrint(logFile);
        logFile << "\n\n\n";
        symTab->printAll(logFile); 
        logFile << "\n\n";
    }
    return {};
}

std::any CSubsetVisitorImpl::visitCompoundEmpty(CSubsetParser::CompoundEmptyContext *ctx) {
    bool isFuncBody = suppressCompoundScope;
    suppressCompoundScope = false;
    if (!isFuncBody) symTab->enterScope();

    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "compound_statement", "LCURL RCURL");
    logFile << "\n";

    if (!isFuncBody) {
        logFile << "\n\n";
        symTab->exitScopeWithPrint(logFile);
        logFile << "\n\n\n";
        symTab->printAll(logFile);
        logFile << "\n\n";
    }
    return {};
}

// ================= var_declaration / type_specifier / declaration_list =================

std::any CSubsetVisitorImpl::visitVarDecl(CSubsetParser::VarDeclContext *ctx) {
    visit(ctx->type_specifier());
    visit(ctx->declaration_list());

    if (pendingType == "void") {
        reportError(ctx->getStart()->getLine(), "Variable type cannot be void");
    }

    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "var_declaration", "type_specifier declaration_list SEMICOLON");
    return {};
}

std::any CSubsetVisitorImpl::visitTypeInt(CSubsetParser::TypeIntContext *ctx) {
    pendingType = "int";
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "type_specifier", "INT");
    return {};
}
std::any CSubsetVisitorImpl::visitTypeFloat(CSubsetParser::TypeFloatContext *ctx) {
    pendingType = "float";
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "type_specifier", "FLOAT");
    return {};
}
std::any CSubsetVisitorImpl::visitTypeVoid(CSubsetParser::TypeVoidContext *ctx) {
    pendingType = "void";
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "type_specifier", "VOID");
    return {};
}

std::any CSubsetVisitorImpl::visitDeclId(CSubsetParser::DeclIdContext *ctx) {
    insertVariable(ctx->ID()->getSymbol(), pendingType, false, 0, false);
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "declaration_list", "ID");
    return {};
}
std::any CSubsetVisitorImpl::visitDeclArr(CSubsetParser::DeclArrContext *ctx) {
    int size = std::stoi(ctx->CONST_INT()->getText());
    insertVariable(ctx->ID()->getSymbol(), pendingType, true, size, false);
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "declaration_list", "ID LTHIRD CONST_INT RTHIRD");
    return {};
}
std::any CSubsetVisitorImpl::visitDeclListId(CSubsetParser::DeclListIdContext *ctx) {
    visit(ctx->declaration_list());
    insertVariable(ctx->ID()->getSymbol(), pendingType, false, 0, false);
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "declaration_list", "declaration_list COMMA ID", ctx->ID()->getSymbol()->getLine());
    return {};
}
std::any CSubsetVisitorImpl::visitDeclListArr(CSubsetParser::DeclListArrContext *ctx) {
    visit(ctx->declaration_list());
    int size = std::stoi(ctx->CONST_INT()->getText());
    insertVariable(ctx->ID()->getSymbol(), pendingType, true, size, false);
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "declaration_list", "declaration_list COMMA ID LTHIRD CONST_INT RTHIRD", ctx->ID()->getSymbol()->getLine());
    return {};
}

std::any CSubsetVisitorImpl::visitDeclListBadOperand(CSubsetParser::DeclListBadOperandContext *ctx) {
    visit(ctx->declaration_list());

    std::string addTok = ctx->ADDOP()->getText();
    std::string badTok = ctx->ID()->getText();
    reportError(ctx->ID()->getSymbol()->getLine(),
        "syntax error, unexpected token(s) '" + addTok + " " + badTok + "' in declaration list");

    textOf[ctx] = textOf.count(ctx->declaration_list()) ? textOf[ctx->declaration_list()] : buildText(ctx->declaration_list());
    return {};
}

// ================= statements / statement =================

std::any CSubsetVisitorImpl::visitStatementsSingle(CSubsetParser::StatementsSingleContext *ctx) {
    visit(ctx->statement());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "statements", "statement");
    logFile << "\n";
    return {};
}
std::any CSubsetVisitorImpl::visitStatementsMulti(CSubsetParser::StatementsMultiContext *ctx) {
    visit(ctx->statements());
    visit(ctx->statement());
    std::string leftText = textOf.count(ctx->statements()) ? textOf[ctx->statements()] : buildText(ctx->statements());
    std::string rightText = textOf.count(ctx->statement()) ? textOf[ctx->statement()] : buildText(ctx->statement());
    std::string text = leftText + "\n" + rightText;
    textOf[ctx] = text;
    logRule(ctx, "statements", "statements statement", ctx->statement()->getStart()->getLine());
    logFile << "\n";
    return {};
}

std::any CSubsetVisitorImpl::visitStmtVarDecl(CSubsetParser::StmtVarDeclContext *ctx) {
    visit(ctx->var_declaration());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "statement", "var_declaration");
    logFile << "\n";
    return {};
}
std::any CSubsetVisitorImpl::visitStmtExprStmt(CSubsetParser::StmtExprStmtContext *ctx) {
    visit(ctx->expression_statement());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "statement", "expression_statement");
    logFile << "\n";
    return {};
}
std::any CSubsetVisitorImpl::visitStmtCompound(CSubsetParser::StmtCompoundContext *ctx) {
    visit(ctx->compound_statement());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "statement", "compound_statement");
    logFile << "\n";
    return {};
}
std::any CSubsetVisitorImpl::visitStmtFor(CSubsetParser::StmtForContext *ctx) {
    visit(ctx->expression_statement(0));
    visit(ctx->expression_statement(1));
    visit(ctx->expression());
    visit(ctx->statement());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "statement", "FOR LPAREN expression_statement expression_statement expression RPAREN statement");
    logFile << "\n";
    return {};
}
std::any CSubsetVisitorImpl::visitStmtIf(CSubsetParser::StmtIfContext *ctx) {
    visit(ctx->expression());
    visit(ctx->statement());
    std::string exprText = textOf.count(ctx->expression()) ? textOf[ctx->expression()] : buildText(ctx->expression());
    std::string stmtText = textOf.count(ctx->statement()) ? textOf[ctx->statement()] : buildText(ctx->statement());
    std::string text = "if (" + exprText + ")" + stmtText;
    textOf[ctx] = text;
    logRule(ctx, "statement", "IF LPAREN expression RPAREN statement");
    logFile << "\n";
    return {};
}
std::any CSubsetVisitorImpl::visitStmtIfElse(CSubsetParser::StmtIfElseContext *ctx) {
    visit(ctx->expression());
    visit(ctx->statement(0));
    visit(ctx->statement(1));
    std::string exprText = textOf.count(ctx->expression()) ? textOf[ctx->expression()] : buildText(ctx->expression());
    std::string thenText = textOf.count(ctx->statement(0)) ? textOf[ctx->statement(0)] : buildText(ctx->statement(0));
    std::string elseText = textOf.count(ctx->statement(1)) ? textOf[ctx->statement(1)] : buildText(ctx->statement(1));
    std::string text = "if (" + exprText + ")" + thenText + "\nelse\n" + elseText;
    textOf[ctx] = text;
    logRule(ctx, "statement", "IF LPAREN expression RPAREN statement ELSE statement");
    logFile << "\n";
    return {};
}
std::any CSubsetVisitorImpl::visitStmtWhile(CSubsetParser::StmtWhileContext *ctx) {
    visit(ctx->expression());
    visit(ctx->statement());
    std::string exprText = textOf.count(ctx->expression()) ? textOf[ctx->expression()] : buildText(ctx->expression());
    std::string stmtText = textOf.count(ctx->statement()) ? textOf[ctx->statement()] : buildText(ctx->statement());
    std::string text = "while (" + exprText + ")" + stmtText;
    textOf[ctx] = text;
    logRule(ctx, "statement", "WHILE LPAREN expression RPAREN statement");
    logFile << "\n";
    return {};
}
std::any CSubsetVisitorImpl::visitStmtPrintln(CSubsetParser::StmtPrintlnContext *ctx) {
    std::string name = ctx->ID()->getText();
    int line = ctx->ID()->getSymbol()->getLine();
    if (!symTab->lookUpSilent(name)) {
        reportError(line, "Undeclared variable " + name);
    }

    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "statement", "PRINTLN LPAREN ID RPAREN SEMICOLON");
    logFile << "\n";
    return {};
}
std::any CSubsetVisitorImpl::visitStmtReturn(CSubsetParser::StmtReturnContext *ctx) {
    visit(ctx->expression());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "statement", "RETURN expression SEMICOLON");
    logFile << "\n";
    return {};
}


std::any CSubsetVisitorImpl::visitExprStmtEmpty(CSubsetParser::ExprStmtEmptyContext *ctx) {
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "expression_statement", "SEMICOLON");
    return {};
}
std::any CSubsetVisitorImpl::visitExprStmtExpr(CSubsetParser::ExprStmtExprContext *ctx) {
    visit(ctx->expression());

   
    antlr4::Token* semiTok = ctx->SEMICOLON()->getSymbol();
    static constexpr size_t kInvalidTokenIndex = (size_t)-1; // == antlr4::Token conjured-token sentinel
    bool missingSemi = (semiTok->getTokenIndex() == kInvalidTokenIndex);

    std::string exprText = textOf.count(ctx->expression()) ? textOf[ctx->expression()] : buildText(ctx->expression());

    if (missingSemi) {
        reportError(ctx->expression()->getStart()->getLine(),
            "syntax error, missing ';' after expression '" + exprText + "'");
        textOf[ctx] = exprText; 
        logRule(ctx, "expression_statement", "expression (missing SEMICOLON)");
    } else {
        std::string text = buildText(ctx);
        textOf[ctx] = text;
        logRule(ctx, "expression_statement", "expression SEMICOLON");
    }
    return {};
}

// ================= variable / expression chain =================

std::any CSubsetVisitorImpl::visitVarId(CSubsetParser::VarIdContext *ctx) {
    std::string name = ctx->ID()->getText();
    int line = ctx->ID()->getSymbol()->getLine();
    SymbolInfo* sym = symTab->lookUpSilent(name);
    ExprInfo info;
    if (!sym) {
        reportError(line, "Undeclared variable " + name);
        info.type = "error";
    } else if (sym->isArray()) {
        reportError(line, "Type mismatch, " + name + " is an array");
        info.type = "error";
    } else {
        info.type = sym->getVarType();
    }

    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "variable", "ID");
    typeOf[ctx] = info;
    return {};
}
std::any CSubsetVisitorImpl::visitVarArr(CSubsetParser::VarArrContext *ctx) {
    visit(ctx->expression());

    std::string name = ctx->ID()->getText();
    int line = ctx->ID()->getSymbol()->getLine();
    SymbolInfo* sym = symTab->lookUpSilent(name);
    ExprInfo info;
    if (!sym) {
        reportError(line, "Undeclared variable " + name);
        info.type = "error";
    } else if (!sym->isArray()) {
        reportError(line, name + " not an array");
        info.type = "error";
    } else {
        ExprInfo idx = getInfo(ctx->expression());
        if (idx.type != "error" && idx.type != "int") {
            reportError(line, "Expression inside third brackets not an integer");
        }
        info.type = sym->getVarType();
        info.isArray = false; 
    }

    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "variable", "ID LTHIRD expression RTHIRD");
    typeOf[ctx] = info;
    return {};
}

std::any CSubsetVisitorImpl::visitExprLogic(CSubsetParser::ExprLogicContext *ctx) {
    visit(ctx->logic_expression());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "expression", "logic expression");
    typeOf[ctx] = getInfo(ctx->logic_expression());
    return {};
}
std::any CSubsetVisitorImpl::visitExprAssign(CSubsetParser::ExprAssignContext *ctx) {
    visit(ctx->variable());
    visit(ctx->logic_expression());

    int line = ctx->getStart()->getLine();
    ExprInfo lhs = getInfo(ctx->variable());
    ExprInfo rhs = getInfo(ctx->logic_expression());
    ExprInfo result;
    if (lhs.type == "error") {
        result.type = "error"; 
    } else if (rhs.type == "void") {
        reportError(line, "Void function used in expression");
        result.type = "error";
    } else if (rhs.type == "error") {
        result.type = "error";
    } else if (lhs.type == "int" && rhs.type == "float") {
        reportError(line, "Type Mismatch");
        result.type = "error";
    } else {
        result.type = lhs.type;
    }

    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "expression", "variable ASSIGNOP logic_expression");
    typeOf[ctx] = result;
    return {};
}

std::any CSubsetVisitorImpl::visitLogicSingle(CSubsetParser::LogicSingleContext *ctx) {
    visit(ctx->rel_expression());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "logic_expression", "rel_expression");
    typeOf[ctx] = getInfo(ctx->rel_expression());
    return {};
}
std::any CSubsetVisitorImpl::visitLogicOp(CSubsetParser::LogicOpContext *ctx) {
    visit(ctx->rel_expression(0));
    visit(ctx->rel_expression(1));
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "logic_expression", "rel_expression LOGICOP rel_expression");
    ExprInfo result;
    result.type = "int";
    typeOf[ctx] = result;
    return {};
}

std::any CSubsetVisitorImpl::visitRelSingle(CSubsetParser::RelSingleContext *ctx) {
    visit(ctx->simple_expression());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "rel_expression", "simple_expression");
    typeOf[ctx] = getInfo(ctx->simple_expression());
    return {};
}
std::any CSubsetVisitorImpl::visitRelOp(CSubsetParser::RelOpContext *ctx) {
    visit(ctx->simple_expression(0));
    visit(ctx->simple_expression(1));
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "rel_expression", "simple_expression RELOP simple_expression");
    ExprInfo result;
    result.type = "int";
    typeOf[ctx] = result;
    return {};
}

std::any CSubsetVisitorImpl::visitSimpleSingle(CSubsetParser::SimpleSingleContext *ctx) {
    visit(ctx->term());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "simple_expression", "term");
    typeOf[ctx] = getInfo(ctx->term());
    return {};
}
std::any CSubsetVisitorImpl::visitSimpleAdd(CSubsetParser::SimpleAddContext *ctx) {
    visit(ctx->simple_expression());
    visit(ctx->term());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "simple_expression", "simple_expression ADDOP term", ctx->term()->getStart()->getLine());
    ExprInfo left = getInfo(ctx->simple_expression());
    ExprInfo right = getInfo(ctx->term());
    ExprInfo result;
    if (left.type == "error" || right.type == "error") result.type = "error";
    else if (left.type == "float" || right.type == "float") result.type = "float";
    else result.type = "int";
    typeOf[ctx] = result;
    return {};
}

std::any CSubsetVisitorImpl::visitSimpleAddBadOperand(CSubsetParser::SimpleAddBadOperandContext *ctx) {
    visit(ctx->simple_expression());

    std::string addTok = ctx->ADDOP()->getText();
    std::string badTok = ctx->ASSIGNOP()->getText();
    reportError(ctx->ASSIGNOP()->getSymbol()->getLine(),
        "syntax error, invalid operand '" + badTok + "' after '" + addTok + "'");

    textOf[ctx] = textOf.count(ctx->simple_expression()) ? textOf[ctx->simple_expression()] : buildText(ctx->simple_expression());
    typeOf[ctx] = getInfo(ctx->simple_expression());
    return {};
}

std::any CSubsetVisitorImpl::visitTermSingle(CSubsetParser::TermSingleContext *ctx) {
    visit(ctx->unary_expression());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "term", "unary_expression");
    typeOf[ctx] = getInfo(ctx->unary_expression());
    return {};
}
std::any CSubsetVisitorImpl::visitTermMul(CSubsetParser::TermMulContext *ctx) {
    visit(ctx->term());
    visit(ctx->unary_expression());

    int line = ctx->getStart()->getLine();
    ExprInfo left = getInfo(ctx->term());
    ExprInfo right = getInfo(ctx->unary_expression());
    std::string op = ctx->MULOP()->getText();
    ExprInfo result;
    if (left.type == "void" || right.type == "void") {
        reportError(line, "Void function used in expression");
        result.type = "error";
    } else if (left.type == "error" || right.type == "error") {
        result.type = "error";
    } else if (op == "%") {
        if (left.type != "int" || right.type != "int") {
            reportError(line, "Non-Integer operand on modulus operator");
            result.type = "error";
        } else if (right.isConstZero) {
            reportError(line, "Modulus by Zero");
            result.type = "error";
        } else {
            result.type = "int";
        }
    } else {
        result.type = (left.type == "float" || right.type == "float") ? "float" : "int";
    }

    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "term", "term MULOP unary_expression", ctx->unary_expression()->getStart()->getLine());
    typeOf[ctx] = result;
    return {};
}

std::any CSubsetVisitorImpl::visitUnaryAdd(CSubsetParser::UnaryAddContext *ctx) {
    visit(ctx->unary_expression());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "unary_expression", "ADDOP unary_expression");
    ExprInfo inner = getInfo(ctx->unary_expression());
    ExprInfo result;
    result.type = inner.type; // unary +/- doesn't change int/float-ness
    typeOf[ctx] = result;
    return {};
}
std::any CSubsetVisitorImpl::visitUnaryNot(CSubsetParser::UnaryNotContext *ctx) {
    visit(ctx->unary_expression());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "unary_expression", "NOT unary expression"); // matches sample's space-not-underscore quirk
    ExprInfo result;
    result.type = "int";
    typeOf[ctx] = result;
    return {};
}
std::any CSubsetVisitorImpl::visitUnaryFactor(CSubsetParser::UnaryFactorContext *ctx) {
    visit(ctx->factor());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "unary_expression", "factor");
    typeOf[ctx] = getInfo(ctx->factor());
    return {};
}

std::any CSubsetVisitorImpl::visitFactorVar(CSubsetParser::FactorVarContext *ctx) {
    visit(ctx->variable());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "factor", "variable");
    typeOf[ctx] = getInfo(ctx->variable());
    return {};
}
std::any CSubsetVisitorImpl::visitFactorCall(CSubsetParser::FactorCallContext *ctx) {
    visit(ctx->argument_list());

    std::string name = ctx->ID()->getText();
    int line = ctx->ID()->getSymbol()->getLine();
    SymbolInfo* sym = symTab->lookUpSilent(name);
    ExprInfo result;
    if (!sym || !sym->getIsFunc()) {
        reportError(line, "Undeclared function " + name);
        result.type = "error";
    } else {
        std::vector<ExprInfo> args = argListOf.count(ctx->argument_list())
            ? argListOf[ctx->argument_list()] : std::vector<ExprInfo>();
        const std::vector<std::string>& paramTypes = sym->getParamTypeList();
        if (args.size() != paramTypes.size()) {
            reportError(line, "Total number of arguments mismatch in function " + name);
            result.type = "error";
        } else {
            bool problem = false;
            for (size_t i = 0; i < args.size() && !problem; i++) {
                if (args[i].type == "error") { problem = true; result.type = "error"; break; }
                if (paramTypes[i] == "int" && args[i].type == "float") {
                    reportError(line, std::to_string(i + 1) + "th argument mismatch in function " + name);
                    problem = true;
                    result.type = "error";
                }
            }
            if (!problem) result.type = sym->getFuncReturnType();
        }
    }

    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "factor", "ID LPAREN argument_list RPAREN");
    typeOf[ctx] = result;
    return {};
}
std::any CSubsetVisitorImpl::visitFactorParen(CSubsetParser::FactorParenContext *ctx) {
    visit(ctx->expression());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "factor", "LPAREN expression RPAREN");
    typeOf[ctx] = getInfo(ctx->expression());
    return {};
}
std::any CSubsetVisitorImpl::visitFactorInt(CSubsetParser::FactorIntContext *ctx) {
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "factor", "CONST_INT");
    ExprInfo result;
    result.type = "int";
    result.isConstZero = (ctx->CONST_INT()->getText() == "0");
    typeOf[ctx] = result;
    return {};
}
std::any CSubsetVisitorImpl::visitFactorFloat(CSubsetParser::FactorFloatContext *ctx) {
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "factor", "CONST_FLOAT");
    ExprInfo result;
    result.type = "float";
    typeOf[ctx] = result;
    return {};
}
std::any CSubsetVisitorImpl::visitFactorInc(CSubsetParser::FactorIncContext *ctx) {
    visit(ctx->variable());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "factor", "variable INCOP");
    ExprInfo inner = getInfo(ctx->variable());
    ExprInfo result;
    result.type = inner.type;
    typeOf[ctx] = result;
    return {};
}
std::any CSubsetVisitorImpl::visitFactorDec(CSubsetParser::FactorDecContext *ctx) {
    visit(ctx->variable());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "factor", "variable DECOP");
    ExprInfo inner = getInfo(ctx->variable());
    ExprInfo result;
    result.type = inner.type;
    typeOf[ctx] = result;
    return {};
}

std::any CSubsetVisitorImpl::visitArgListSome(CSubsetParser::ArgListSomeContext *ctx) {
    visit(ctx->arguments());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "argument_list", "arguments");
    argListOf[ctx] = argListOf.count(ctx->arguments()) ? argListOf[ctx->arguments()] : std::vector<ExprInfo>();
    return {};
}
std::any CSubsetVisitorImpl::visitArgListEmpty(CSubsetParser::ArgListEmptyContext *ctx) {
    
    textOf[ctx] = "";
    argListOf[ctx] = std::vector<ExprInfo>();
    return {};
}
std::any CSubsetVisitorImpl::visitArgsMulti(CSubsetParser::ArgsMultiContext *ctx) {
    visit(ctx->arguments());
    visit(ctx->logic_expression());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "arguments", "arguments COMMA logic_expression", ctx->logic_expression()->getStart()->getLine());
    std::vector<ExprInfo> list = argListOf.count(ctx->arguments()) ? argListOf[ctx->arguments()] : std::vector<ExprInfo>();
    list.push_back(getInfo(ctx->logic_expression()));
    argListOf[ctx] = list;
    return {};
}
std::any CSubsetVisitorImpl::visitArgsSingle(CSubsetParser::ArgsSingleContext *ctx) {
    visit(ctx->logic_expression());
    std::string text = buildText(ctx);
    textOf[ctx] = text;
    logRule(ctx, "arguments", "logic_expression");
    argListOf[ctx] = std::vector<ExprInfo>{ getInfo(ctx->logic_expression()) };
    return {};
}
