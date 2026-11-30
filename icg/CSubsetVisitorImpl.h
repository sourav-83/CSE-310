#pragma once
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_map>
#include "antlr4-runtime.h"
#include "CSubsetBaseVisitor.h"
#include "SymbolTable.hpp"
#include "SymbolInfo.hpp"



using namespace std;



class CSubsetVisitorImpl : public CSubsetBaseVisitor {
private:
    
    SymbolTable* symTab;

    ofstream& asmf;

    bool isVisitingDecl = true;

    vector<SymbolInfo*> globalVars;
    
    
    unordered_map<antlr4::tree::ParseTree*, int> frameSizeOf;

    
    unordered_map<antlr4::tree::ParseTree*, int> paramCountOf;

    unordered_map<antlr4::tree::ParseTree*, SymbolInfo*> varSymOf;

    string pendingType;

    int currentLocalOffset = 0;

   
    int currentParamOffset = 8;

    
    vector<string> currentParamTypeList;

    string currentFunctionExitLabel;

    bool suppressCompoundScope = false;

    int labelCounter = 1;

    int totalLines = 0;

    ostringstream trash;

    string newLabel();

    void loadVariable(SymbolInfo* sym);
    void storeVariable(SymbolInfo* sym);
    void insertVariable(antlr4::Token* idTok, const string& type);
    void insertVariableArray(antlr4::Token* idTok, const string& type, int size);
    void insertParam(antlr4::Token* idTok, const string& type);
    int countLocalDecls(antlr4::tree::ParseTree* node);
    void emitLineComment(int line);
    string loadVariableStr(SymbolInfo* sym);
    string storeVariableStr(SymbolInfo* sym);
    int currentStmtLine = 0;


    

public:
    CSubsetVisitorImpl(SymbolTable* st, std::ofstream& asmOut)
        : symTab(st), asmf(asmOut) {}


    void setTotalLines(int n) { totalLines = n; }

    
    any visitStart(CSubsetParser::StartContext *ctx) override;
    any visitProgramMulti(CSubsetParser::ProgramMultiContext *ctx) override;
    any visitProgramSingle(CSubsetParser::ProgramSingleContext *ctx) override;
    any visitUnitVar(CSubsetParser::UnitVarContext *ctx) override;
    any visitUnitFuncDecl(CSubsetParser::UnitFuncDeclContext *ctx) override;
    any visitUnitFuncDef(CSubsetParser::UnitFuncDefContext *ctx) override;

   
    any visitFuncDeclParams(CSubsetParser::FuncDeclParamsContext *ctx) override;
    any visitFuncDeclNoParams(CSubsetParser::FuncDeclNoParamsContext *ctx) override;
    any visitFuncDefParams(CSubsetParser::FuncDefParamsContext *ctx) override;
    any visitFuncDefNoParams(CSubsetParser::FuncDefNoParamsContext *ctx) override;

    
    any visitParamListId(CSubsetParser::ParamListIdContext *ctx) override;
    any visitParamListType(CSubsetParser::ParamListTypeContext *ctx) override;
    any visitParamSingleId(CSubsetParser::ParamSingleIdContext *ctx) override;
    any visitParamSingleType(CSubsetParser::ParamSingleTypeContext *ctx) override;

    
    any visitCompoundWithStmts(CSubsetParser::CompoundWithStmtsContext *ctx) override;
    any visitCompoundEmpty(CSubsetParser::CompoundEmptyContext *ctx) override;

    
    any visitVarDecl(CSubsetParser::VarDeclContext *ctx) override;
    any visitTypeInt(CSubsetParser::TypeIntContext *ctx) override;
    any visitTypeFloat(CSubsetParser::TypeFloatContext *ctx) override;
    any visitTypeVoid(CSubsetParser::TypeVoidContext *ctx) override;
    any visitDeclId(CSubsetParser::DeclIdContext *ctx) override;
    any visitDeclArr(CSubsetParser::DeclArrContext *ctx) override;
    any visitDeclListId(CSubsetParser::DeclListIdContext *ctx) override;
    any visitDeclListArr(CSubsetParser::DeclListArrContext *ctx) override;

    
    any visitStatementsSingle(CSubsetParser::StatementsSingleContext *ctx) override;
    any visitStatementsMulti(CSubsetParser::StatementsMultiContext *ctx) override;
    any visitStmtVarDecl(CSubsetParser::StmtVarDeclContext *ctx) override;
    any visitStmtExprStmt(CSubsetParser::StmtExprStmtContext *ctx) override;
    any visitStmtCompound(CSubsetParser::StmtCompoundContext *ctx) override;
    any visitStmtFor(CSubsetParser::StmtForContext *ctx) override;
    any visitStmtIf(CSubsetParser::StmtIfContext *ctx) override;
    any visitStmtIfElse(CSubsetParser::StmtIfElseContext *ctx) override;
    any visitStmtWhile(CSubsetParser::StmtWhileContext *ctx) override;
    any visitStmtPrintln(CSubsetParser::StmtPrintlnContext *ctx) override;
    any visitStmtReturn(CSubsetParser::StmtReturnContext *ctx) override;

    any visitExprStmtEmpty(CSubsetParser::ExprStmtEmptyContext *ctx) override;
    any visitExprStmtExpr(CSubsetParser::ExprStmtExprContext *ctx) override;

    
    any visitVarId(CSubsetParser::VarIdContext *ctx) override;
    any visitVarArr(CSubsetParser::VarArrContext *ctx) override;
    any visitExprLogic(CSubsetParser::ExprLogicContext *ctx) override;
    any visitExprAssign(CSubsetParser::ExprAssignContext *ctx) override;
    any visitLogicSingle(CSubsetParser::LogicSingleContext *ctx) override;
    any visitLogicOp(CSubsetParser::LogicOpContext *ctx) override;
    any visitRelSingle(CSubsetParser::RelSingleContext *ctx) override;
    any visitRelOp(CSubsetParser::RelOpContext *ctx) override;
    any visitSimpleSingle(CSubsetParser::SimpleSingleContext *ctx) override;
    any visitSimpleAdd(CSubsetParser::SimpleAddContext *ctx) override;
    any visitTermSingle(CSubsetParser::TermSingleContext *ctx) override;
    any visitTermMul(CSubsetParser::TermMulContext *ctx) override;
    any visitUnaryAdd(CSubsetParser::UnaryAddContext *ctx) override;
    any visitUnaryNot(CSubsetParser::UnaryNotContext *ctx) override;
    any visitUnaryFactor(CSubsetParser::UnaryFactorContext *ctx) override;

    any visitFactorVar(CSubsetParser::FactorVarContext *ctx) override;
    any visitFactorCall(CSubsetParser::FactorCallContext *ctx) override;
    any visitFactorParen(CSubsetParser::FactorParenContext *ctx) override;
    any visitFactorInt(CSubsetParser::FactorIntContext *ctx) override;
    any visitFactorFloat(CSubsetParser::FactorFloatContext *ctx) override;
    any visitFactorInc(CSubsetParser::FactorIncContext *ctx) override;
    any visitFactorDec(CSubsetParser::FactorDecContext *ctx) override;

    any visitArgListSome(CSubsetParser::ArgListSomeContext *ctx) override;
    any visitArgListEmpty(CSubsetParser::ArgListEmptyContext *ctx) override;
    any visitArgsMulti(CSubsetParser::ArgsMultiContext *ctx) override;
    any visitArgsSingle(CSubsetParser::ArgsSingleContext *ctx) override;
};