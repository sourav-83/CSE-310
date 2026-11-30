#pragma once
#include <fstream>
#include <string>
#include <vector>
#include <unordered_map>
#include "antlr4-runtime.h"
#include "CSubsetBaseVisitor.h"
#include "SymbolTable.hpp"
#include "SymbolInfo.hpp"







struct ExprInfo {
    std::string type = "int";
    bool isArray = false;     
    bool isConstZero = false; 
    std::string varName;      
};

class CSubsetVisitorImpl : public CSubsetBaseVisitor {
private:
    SymbolTable* symTab;
    std::ofstream& logFile;
    std::ofstream& errorFile;
    int errorCount;

    
    std::unordered_map<antlr4::tree::ParseTree*, std::string> textOf;

    std::unordered_map<antlr4::tree::ParseTree*, ExprInfo> typeOf;
    std::unordered_map<antlr4::tree::ParseTree*, std::vector<ExprInfo>> argListOf;

    ExprInfo getInfo(antlr4::tree::ParseTree* node);

    
    std::string pendingType;

    SymbolInfo* funcOccurrenceSym = nullptr;
    bool funcOccurrenceIsFirst = false;
    std::vector<std::string> tempParamTypes;
    std::vector<bool> tempParamHasName; 
    std::string pendingFuncError; 

    
    bool suppressCompoundScope = false;

   
    bool lastUnitWasFuncDef = false;

    int totalLines = 0;


    std::string childText(antlr4::tree::ParseTree* node);
    std::string buildText(antlr4::ParserRuleContext* ctx);

    void logRule(antlr4::ParserRuleContext* ctx, const std::string& lhs, const std::string& rhs, int overrideLine = -1);
    void reportError(int line, const std::string& msg);

    void insertVariable(antlr4::Token* idTok, const std::string& type, bool isArr, int arrSize, bool isParam);
    void beginFunctionOccurrence(antlr4::Token* idTok, const std::string& retType, bool isDefinition);
    void recordParamType(const std::string& type);
    void recordParamName(bool hasName); 
    void endFunctionOccurrence(antlr4::Token* idTok);

   
    std::string extractDeletedTokensBefore(antlr4::ParserRuleContext* ctx);

public:
    CSubsetVisitorImpl(SymbolTable* st, std::ofstream& log, std::ofstream& err)
        : symTab(st), logFile(log), errorFile(err), errorCount(0) {}

    int getErrorCount() { return errorCount; }
    void setTotalLines(int n) { totalLines = n; }

    
    std::any visitStart(CSubsetParser::StartContext *ctx) override;
    std::any visitProgramMulti(CSubsetParser::ProgramMultiContext *ctx) override;
    std::any visitProgramSingle(CSubsetParser::ProgramSingleContext *ctx) override;
    std::any visitUnitVar(CSubsetParser::UnitVarContext *ctx) override;
    std::any visitUnitFuncDecl(CSubsetParser::UnitFuncDeclContext *ctx) override;
    std::any visitUnitFuncDef(CSubsetParser::UnitFuncDefContext *ctx) override;

   
    std::any visitFuncDeclParams(CSubsetParser::FuncDeclParamsContext *ctx) override;
    std::any visitFuncDeclNoParams(CSubsetParser::FuncDeclNoParamsContext *ctx) override;
    std::any visitFuncDefParams(CSubsetParser::FuncDefParamsContext *ctx) override;
    std::any visitFuncDefNoParams(CSubsetParser::FuncDefNoParamsContext *ctx) override;

    
    std::any visitParamListId(CSubsetParser::ParamListIdContext *ctx) override;
    std::any visitParamListType(CSubsetParser::ParamListTypeContext *ctx) override;
    std::any visitParamSingleId(CSubsetParser::ParamSingleIdContext *ctx) override;
    std::any visitParamSingleType(CSubsetParser::ParamSingleTypeContext *ctx) override;

    
    std::any visitCompoundWithStmts(CSubsetParser::CompoundWithStmtsContext *ctx) override;
    std::any visitCompoundEmpty(CSubsetParser::CompoundEmptyContext *ctx) override;

    
    std::any visitVarDecl(CSubsetParser::VarDeclContext *ctx) override;
    std::any visitTypeInt(CSubsetParser::TypeIntContext *ctx) override;
    std::any visitTypeFloat(CSubsetParser::TypeFloatContext *ctx) override;
    std::any visitTypeVoid(CSubsetParser::TypeVoidContext *ctx) override;
    std::any visitDeclId(CSubsetParser::DeclIdContext *ctx) override;
    std::any visitDeclArr(CSubsetParser::DeclArrContext *ctx) override;
    std::any visitDeclListId(CSubsetParser::DeclListIdContext *ctx) override;
    std::any visitDeclListArr(CSubsetParser::DeclListArrContext *ctx) override;
    std::any visitDeclListBadOperand(CSubsetParser::DeclListBadOperandContext *ctx) override; 

    
    std::any visitStatementsSingle(CSubsetParser::StatementsSingleContext *ctx) override;
    std::any visitStatementsMulti(CSubsetParser::StatementsMultiContext *ctx) override;
    std::any visitStmtVarDecl(CSubsetParser::StmtVarDeclContext *ctx) override;
    std::any visitStmtExprStmt(CSubsetParser::StmtExprStmtContext *ctx) override;
    std::any visitStmtCompound(CSubsetParser::StmtCompoundContext *ctx) override;
    std::any visitStmtFor(CSubsetParser::StmtForContext *ctx) override;
    std::any visitStmtIf(CSubsetParser::StmtIfContext *ctx) override;
    std::any visitStmtIfElse(CSubsetParser::StmtIfElseContext *ctx) override;
    std::any visitStmtWhile(CSubsetParser::StmtWhileContext *ctx) override;
    std::any visitStmtPrintln(CSubsetParser::StmtPrintlnContext *ctx) override;
    std::any visitStmtReturn(CSubsetParser::StmtReturnContext *ctx) override;

    std::any visitExprStmtEmpty(CSubsetParser::ExprStmtEmptyContext *ctx) override;
    std::any visitExprStmtExpr(CSubsetParser::ExprStmtExprContext *ctx) override;

    
    std::any visitVarId(CSubsetParser::VarIdContext *ctx) override;
    std::any visitVarArr(CSubsetParser::VarArrContext *ctx) override;
    std::any visitExprLogic(CSubsetParser::ExprLogicContext *ctx) override;
    std::any visitExprAssign(CSubsetParser::ExprAssignContext *ctx) override;
    std::any visitLogicSingle(CSubsetParser::LogicSingleContext *ctx) override;
    std::any visitLogicOp(CSubsetParser::LogicOpContext *ctx) override;
    std::any visitRelSingle(CSubsetParser::RelSingleContext *ctx) override;
    std::any visitRelOp(CSubsetParser::RelOpContext *ctx) override;
    std::any visitSimpleSingle(CSubsetParser::SimpleSingleContext *ctx) override;
    std::any visitSimpleAdd(CSubsetParser::SimpleAddContext *ctx) override;
    std::any visitSimpleAddBadOperand(CSubsetParser::SimpleAddBadOperandContext *ctx) override; 
    std::any visitTermSingle(CSubsetParser::TermSingleContext *ctx) override;
    std::any visitTermMul(CSubsetParser::TermMulContext *ctx) override;
    std::any visitUnaryAdd(CSubsetParser::UnaryAddContext *ctx) override;
    std::any visitUnaryNot(CSubsetParser::UnaryNotContext *ctx) override;
    std::any visitUnaryFactor(CSubsetParser::UnaryFactorContext *ctx) override;

    std::any visitFactorVar(CSubsetParser::FactorVarContext *ctx) override;
    std::any visitFactorCall(CSubsetParser::FactorCallContext *ctx) override;
    std::any visitFactorParen(CSubsetParser::FactorParenContext *ctx) override;
    std::any visitFactorInt(CSubsetParser::FactorIntContext *ctx) override;
    std::any visitFactorFloat(CSubsetParser::FactorFloatContext *ctx) override;
    std::any visitFactorInc(CSubsetParser::FactorIncContext *ctx) override;
    std::any visitFactorDec(CSubsetParser::FactorDecContext *ctx) override;

    std::any visitArgListSome(CSubsetParser::ArgListSomeContext *ctx) override;
    std::any visitArgListEmpty(CSubsetParser::ArgListEmptyContext *ctx) override;
    std::any visitArgsMulti(CSubsetParser::ArgsMultiContext *ctx) override;
    std::any visitArgsSingle(CSubsetParser::ArgsSingleContext *ctx) override;
};
