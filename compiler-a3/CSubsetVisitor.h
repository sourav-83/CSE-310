
// Generated from CSubset.g4 by ANTLR 4.13.2

#pragma once


#include "antlr4-runtime.h"
#include "CSubsetParser.h"



/**
 * This class defines an abstract visitor for a parse tree
 * produced by CSubsetParser.
 */
class  CSubsetVisitor : public antlr4::tree::AbstractParseTreeVisitor {
public:

  /**
   * Visit parse trees produced by CSubsetParser.
   */
    virtual std::any visitStart(CSubsetParser::StartContext *context) = 0;

    virtual std::any visitProgramMulti(CSubsetParser::ProgramMultiContext *context) = 0;

    virtual std::any visitProgramSingle(CSubsetParser::ProgramSingleContext *context) = 0;

    virtual std::any visitUnitVar(CSubsetParser::UnitVarContext *context) = 0;

    virtual std::any visitUnitFuncDecl(CSubsetParser::UnitFuncDeclContext *context) = 0;

    virtual std::any visitUnitFuncDef(CSubsetParser::UnitFuncDefContext *context) = 0;

    virtual std::any visitFuncDeclParams(CSubsetParser::FuncDeclParamsContext *context) = 0;

    virtual std::any visitFuncDeclNoParams(CSubsetParser::FuncDeclNoParamsContext *context) = 0;

    virtual std::any visitFuncDefParams(CSubsetParser::FuncDefParamsContext *context) = 0;

    virtual std::any visitFuncDefNoParams(CSubsetParser::FuncDefNoParamsContext *context) = 0;

    virtual std::any visitParamSingleId(CSubsetParser::ParamSingleIdContext *context) = 0;

    virtual std::any visitParamSingleType(CSubsetParser::ParamSingleTypeContext *context) = 0;

    virtual std::any visitParamListType(CSubsetParser::ParamListTypeContext *context) = 0;

    virtual std::any visitParamListId(CSubsetParser::ParamListIdContext *context) = 0;

    virtual std::any visitCompoundWithStmts(CSubsetParser::CompoundWithStmtsContext *context) = 0;

    virtual std::any visitCompoundEmpty(CSubsetParser::CompoundEmptyContext *context) = 0;

    virtual std::any visitVarDecl(CSubsetParser::VarDeclContext *context) = 0;

    virtual std::any visitTypeInt(CSubsetParser::TypeIntContext *context) = 0;

    virtual std::any visitTypeFloat(CSubsetParser::TypeFloatContext *context) = 0;

    virtual std::any visitTypeVoid(CSubsetParser::TypeVoidContext *context) = 0;

    virtual std::any visitDeclArr(CSubsetParser::DeclArrContext *context) = 0;

    virtual std::any visitDeclId(CSubsetParser::DeclIdContext *context) = 0;

    virtual std::any visitDeclListId(CSubsetParser::DeclListIdContext *context) = 0;

    virtual std::any visitDeclListArr(CSubsetParser::DeclListArrContext *context) = 0;

    virtual std::any visitDeclListBadOperand(CSubsetParser::DeclListBadOperandContext *context) = 0;

    virtual std::any visitStatementsSingle(CSubsetParser::StatementsSingleContext *context) = 0;

    virtual std::any visitStatementsMulti(CSubsetParser::StatementsMultiContext *context) = 0;

    virtual std::any visitStmtVarDecl(CSubsetParser::StmtVarDeclContext *context) = 0;

    virtual std::any visitStmtExprStmt(CSubsetParser::StmtExprStmtContext *context) = 0;

    virtual std::any visitStmtCompound(CSubsetParser::StmtCompoundContext *context) = 0;

    virtual std::any visitStmtFor(CSubsetParser::StmtForContext *context) = 0;

    virtual std::any visitStmtIf(CSubsetParser::StmtIfContext *context) = 0;

    virtual std::any visitStmtIfElse(CSubsetParser::StmtIfElseContext *context) = 0;

    virtual std::any visitStmtWhile(CSubsetParser::StmtWhileContext *context) = 0;

    virtual std::any visitStmtPrintln(CSubsetParser::StmtPrintlnContext *context) = 0;

    virtual std::any visitStmtReturn(CSubsetParser::StmtReturnContext *context) = 0;

    virtual std::any visitExprStmtEmpty(CSubsetParser::ExprStmtEmptyContext *context) = 0;

    virtual std::any visitExprStmtExpr(CSubsetParser::ExprStmtExprContext *context) = 0;

    virtual std::any visitVarId(CSubsetParser::VarIdContext *context) = 0;

    virtual std::any visitVarArr(CSubsetParser::VarArrContext *context) = 0;

    virtual std::any visitExprLogic(CSubsetParser::ExprLogicContext *context) = 0;

    virtual std::any visitExprAssign(CSubsetParser::ExprAssignContext *context) = 0;

    virtual std::any visitLogicSingle(CSubsetParser::LogicSingleContext *context) = 0;

    virtual std::any visitLogicOp(CSubsetParser::LogicOpContext *context) = 0;

    virtual std::any visitRelSingle(CSubsetParser::RelSingleContext *context) = 0;

    virtual std::any visitRelOp(CSubsetParser::RelOpContext *context) = 0;

    virtual std::any visitSimpleSingle(CSubsetParser::SimpleSingleContext *context) = 0;

    virtual std::any visitSimpleAddBadOperand(CSubsetParser::SimpleAddBadOperandContext *context) = 0;

    virtual std::any visitSimpleAdd(CSubsetParser::SimpleAddContext *context) = 0;

    virtual std::any visitTermMul(CSubsetParser::TermMulContext *context) = 0;

    virtual std::any visitTermSingle(CSubsetParser::TermSingleContext *context) = 0;

    virtual std::any visitUnaryAdd(CSubsetParser::UnaryAddContext *context) = 0;

    virtual std::any visitUnaryNot(CSubsetParser::UnaryNotContext *context) = 0;

    virtual std::any visitUnaryFactor(CSubsetParser::UnaryFactorContext *context) = 0;

    virtual std::any visitFactorVar(CSubsetParser::FactorVarContext *context) = 0;

    virtual std::any visitFactorCall(CSubsetParser::FactorCallContext *context) = 0;

    virtual std::any visitFactorParen(CSubsetParser::FactorParenContext *context) = 0;

    virtual std::any visitFactorInt(CSubsetParser::FactorIntContext *context) = 0;

    virtual std::any visitFactorFloat(CSubsetParser::FactorFloatContext *context) = 0;

    virtual std::any visitFactorInc(CSubsetParser::FactorIncContext *context) = 0;

    virtual std::any visitFactorDec(CSubsetParser::FactorDecContext *context) = 0;

    virtual std::any visitArgListSome(CSubsetParser::ArgListSomeContext *context) = 0;

    virtual std::any visitArgListEmpty(CSubsetParser::ArgListEmptyContext *context) = 0;

    virtual std::any visitArgsMulti(CSubsetParser::ArgsMultiContext *context) = 0;

    virtual std::any visitArgsSingle(CSubsetParser::ArgsSingleContext *context) = 0;


};

