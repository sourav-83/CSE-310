
// Generated from CSubset.g4 by ANTLR 4.13.2

#pragma once


#include "antlr4-runtime.h"
#include "CSubsetVisitor.h"


/**
 * This class provides an empty implementation of CSubsetVisitor, which can be
 * extended to create a visitor which only needs to handle a subset of the available methods.
 */
class  CSubsetBaseVisitor : public CSubsetVisitor {
public:

  virtual std::any visitStart(CSubsetParser::StartContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitProgramMulti(CSubsetParser::ProgramMultiContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitProgramSingle(CSubsetParser::ProgramSingleContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitUnitVar(CSubsetParser::UnitVarContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitUnitFuncDecl(CSubsetParser::UnitFuncDeclContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitUnitFuncDef(CSubsetParser::UnitFuncDefContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitFuncDeclParams(CSubsetParser::FuncDeclParamsContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitFuncDeclNoParams(CSubsetParser::FuncDeclNoParamsContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitFuncDefParams(CSubsetParser::FuncDefParamsContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitFuncDefNoParams(CSubsetParser::FuncDefNoParamsContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitParamSingleId(CSubsetParser::ParamSingleIdContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitParamSingleType(CSubsetParser::ParamSingleTypeContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitParamListType(CSubsetParser::ParamListTypeContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitParamListId(CSubsetParser::ParamListIdContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitCompoundWithStmts(CSubsetParser::CompoundWithStmtsContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitCompoundEmpty(CSubsetParser::CompoundEmptyContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitVarDecl(CSubsetParser::VarDeclContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitTypeInt(CSubsetParser::TypeIntContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitTypeFloat(CSubsetParser::TypeFloatContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitTypeVoid(CSubsetParser::TypeVoidContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitDeclArr(CSubsetParser::DeclArrContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitDeclId(CSubsetParser::DeclIdContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitDeclListId(CSubsetParser::DeclListIdContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitDeclListArr(CSubsetParser::DeclListArrContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitDeclListBadOperand(CSubsetParser::DeclListBadOperandContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitStatementsSingle(CSubsetParser::StatementsSingleContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitStatementsMulti(CSubsetParser::StatementsMultiContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitStmtVarDecl(CSubsetParser::StmtVarDeclContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitStmtExprStmt(CSubsetParser::StmtExprStmtContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitStmtCompound(CSubsetParser::StmtCompoundContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitStmtFor(CSubsetParser::StmtForContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitStmtIf(CSubsetParser::StmtIfContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitStmtIfElse(CSubsetParser::StmtIfElseContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitStmtWhile(CSubsetParser::StmtWhileContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitStmtPrintln(CSubsetParser::StmtPrintlnContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitStmtReturn(CSubsetParser::StmtReturnContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitExprStmtEmpty(CSubsetParser::ExprStmtEmptyContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitExprStmtExpr(CSubsetParser::ExprStmtExprContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitVarId(CSubsetParser::VarIdContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitVarArr(CSubsetParser::VarArrContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitExprLogic(CSubsetParser::ExprLogicContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitExprAssign(CSubsetParser::ExprAssignContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitLogicSingle(CSubsetParser::LogicSingleContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitLogicOp(CSubsetParser::LogicOpContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitRelSingle(CSubsetParser::RelSingleContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitRelOp(CSubsetParser::RelOpContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitSimpleSingle(CSubsetParser::SimpleSingleContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitSimpleAddBadOperand(CSubsetParser::SimpleAddBadOperandContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitSimpleAdd(CSubsetParser::SimpleAddContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitTermMul(CSubsetParser::TermMulContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitTermSingle(CSubsetParser::TermSingleContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitUnaryAdd(CSubsetParser::UnaryAddContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitUnaryNot(CSubsetParser::UnaryNotContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitUnaryFactor(CSubsetParser::UnaryFactorContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitFactorVar(CSubsetParser::FactorVarContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitFactorCall(CSubsetParser::FactorCallContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitFactorParen(CSubsetParser::FactorParenContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitFactorInt(CSubsetParser::FactorIntContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitFactorFloat(CSubsetParser::FactorFloatContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitFactorInc(CSubsetParser::FactorIncContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitFactorDec(CSubsetParser::FactorDecContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitArgListSome(CSubsetParser::ArgListSomeContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitArgListEmpty(CSubsetParser::ArgListEmptyContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitArgsMulti(CSubsetParser::ArgsMultiContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitArgsSingle(CSubsetParser::ArgsSingleContext *ctx) override {
    return visitChildren(ctx);
  }


};

