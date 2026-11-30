#include "CSubsetVisitorImpl.h"
#include "CSubsetParser.h"
#include <sstream>



using namespace std;



string CSubsetVisitorImpl::newLabel()
{
    return "L" + to_string(labelCounter++);
}


void CSubsetVisitorImpl::emitLineComment(int line)
{
    asmf << "\t; Line " << line << "\n";
}


string CSubsetVisitorImpl::loadVariableStr(SymbolInfo* sym)
{
    ostringstream oss;

    // Array element access (tutorial section 9): the index register (EBX for
    // a global array, ESI for a local array) must already have been computed
    // by visitVarArr() immediately before this is called.
    if (sym->isArray())
    {
        if (sym->isGlobal())
        {
            oss << "\tMOV EAX, [" << sym->getName() << " + EBX]";
        }
        else
        {
            oss << "\tMOV EAX, [EBP + ESI]";
        }
    }
    else if (sym->isGlobal())
    {
        oss << "\tMOV EAX, [" << sym->getName() << "]";
    }
    else
    {
        int offset = sym->getStackOffset();

        if (offset >= 0)
        {
            oss << "\tMOV EAX, [EBP+" << offset << "]";
        }
        else
        {
            oss << "\tMOV EAX, [EBP" << offset << "]";
        }
    }

    return oss.str();
}

string CSubsetVisitorImpl::storeVariableStr(SymbolInfo* sym)
{
    ostringstream oss;

    if (sym->isArray())
    {
        if (sym->isGlobal())
        {
            oss << "\tMOV [" << sym->getName() << " + EBX], EAX";
        }
        else
        {
            oss << "\tMOV [EBP + ESI], EAX";
        }
    }
    else if (sym->isGlobal())
    {
        oss << "\tMOV [" << sym->getName() << "], EAX";
    }
    else
    {
        int offset = sym->getStackOffset();

        if (offset >= 0)
        {
            oss << "\tMOV [EBP+" << offset << "], EAX";
        }
        else
        {
            oss << "\tMOV [EBP" << offset << "], EAX";
        }
    }

    return oss.str();
}

void CSubsetVisitorImpl::loadVariable(SymbolInfo* sym)
{
    asmf << loadVariableStr(sym) << "\n";
}

void CSubsetVisitorImpl::storeVariable(SymbolInfo* sym)
{
    asmf << storeVariableStr(sym) << "\n";
}


void CSubsetVisitorImpl::insertVariable(antlr4::Token* idTok, const string& type)
{
    string name = idTok->getText();
    string typeCopy = type;
    SymbolInfo* sym = new SymbolInfo(name, typeCopy);
    sym->setVarType(type);

    if (isVisitingDecl)
    {
        sym->setGlobal(true);
        sym->setStackOffset(0);
        if(symTab->insert(sym, trash))
        {
            globalVars.push_back(sym);
        }
        
    }
    else
    {
        currentLocalOffset -= 4;
        sym->setGlobal(false);
        sym->setStackOffset(currentLocalOffset);
        symTab->insert(sym, trash);

    }
}


void CSubsetVisitorImpl::insertVariableArray(antlr4::Token* idTok, const string& type, int size)
{
    string name = idTok->getText();
    string typeCopy = type;
    SymbolInfo* sym = new SymbolInfo(name, typeCopy);
    sym->setVarType(type);
    sym->setIsArray(true);
    sym->setArray(size);

    if (isVisitingDecl)
    {
        sym->setGlobal(true);
        sym->setStackOffset(0);
        if (symTab->insert(sym, trash))
        {
            globalVars.push_back(sym);
        }
    }
    else
    {
        // Reserve `size` dwords. stackOffset records the offset of element
        // [0] (the highest address in the block, i.e. the FIRST slot taken),
        // matching tutorial section 9.2 ("nextLocalOffset was -4 when arr
        // was declared, so base_offset = 4").
        currentLocalOffset -= 4;
        sym->setGlobal(false);
        sym->setStackOffset(currentLocalOffset);
        currentLocalOffset -= (size - 1) * 4;
        symTab->insert(sym, trash);
    }
}

void CSubsetVisitorImpl::insertParam(antlr4::Token* idTok, const string& type)
{
    string name = idTok->getText();
    string typeCopy = type;
    SymbolInfo* sym = new SymbolInfo(name, typeCopy);
    sym->setVarType(type);
    sym->setGlobal(false);
    // Parameters live at positive offsets from EBP (tutorial section 4):
    // first param at EBP+8, then +12, +16, ...
    sym->setStackOffset(currentParamOffset);
    symTab->insert(sym, trash);
    currentParamOffset += 4;
}

int CSubsetVisitorImpl::countLocalDecls(antlr4::tree::ParseTree* node)
{
    int count = 0;

    if (dynamic_cast<CSubsetParser::DeclIdContext*>(node) || dynamic_cast<CSubsetParser::DeclListIdContext*>(node))
    {
        count++;
    }
    else if (auto d = dynamic_cast<CSubsetParser::DeclArrContext*>(node))
    {
        // Reserve one dword per array element, not just one slot.
        count += stoi(d->CONST_INT()->getText());
    }
    else if (auto d = dynamic_cast<CSubsetParser::DeclListArrContext*>(node))
    {
        count += stoi(d->CONST_INT()->getText());
    }

    for (auto child: node->children)
    {
        count += countLocalDecls(child);
    }

    return count;
}



any CSubsetVisitorImpl::visitStart(CSubsetParser::StartContext *ctx) 
{
    isVisitingDecl = true;
    visit(ctx->program());

    asmf << "format ELF executable 3\n";
    asmf << "entry main\n";
    asmf << "segment readable writeable\n";

    for (SymbolInfo* sym: globalVars)
    {
        int n = sym->isArray() ? sym->getArraySize() : 1;
        asmf << "\t" << sym->getName() << " dd " << n << " DUP (0)\n";
    }

    asmf << "segment readable executable\n";



    isVisitingDecl = false;
    visit(ctx->program());

    ifstream printProc("printProc.lib");
    if (printProc.is_open())
    {
        asmf << ";-------------------------------\n";
        asmf << ";         print library         \n";
        asmf << ";-------------------------------\n";
        asmf << printProc.rdbuf();
        asmf << "\n;-------------------------------\n";
    }

    return {};

    
}

any CSubsetVisitorImpl::visitProgramMulti(CSubsetParser::ProgramMultiContext *ctx) 
{
    visit(ctx->program());
    visit(ctx->unit());
    return {};
   
}

any CSubsetVisitorImpl::visitProgramSingle(CSubsetParser::ProgramSingleContext *ctx) 
{
    return visit(ctx->unit());
    
}

any CSubsetVisitorImpl::visitUnitVar(CSubsetParser::UnitVarContext *ctx) 
{
    if (isVisitingDecl)
    {
        visit(ctx->var_declaration());
    }

    return {};
    
}

any CSubsetVisitorImpl::visitUnitFuncDecl(CSubsetParser::UnitFuncDeclContext *ctx) 
{
    return {};
    
}

any CSubsetVisitorImpl::visitUnitFuncDef(CSubsetParser::UnitFuncDefContext *ctx) 
{
    return visit(ctx->func_definition());
    
}


any CSubsetVisitorImpl::visitFuncDeclParams(CSubsetParser::FuncDeclParamsContext *ctx) 
{
    // Function prototypes only affect the symbol table (for signature /
    // multiple-declaration checks carried over from Assignment 3); they
    // never generate code, so this only needs to run in the decl pass.
    if (!isVisitingDecl) return {};

    visit(ctx->type_specifier());
    string funcName = ctx->ID()->getText();

    currentParamTypeList.clear();
    visit(ctx->parameter_list());

    string typeCopy = "FUNCTION";
    SymbolInfo* sym = new SymbolInfo(funcName, typeCopy);
    sym->setVarType(pendingType);
    sym->setIsFunc(true);
    sym->setParamTypeList(currentParamTypeList);
    symTab->insert(sym, trash);

    return {};
   
}

any CSubsetVisitorImpl::visitFuncDeclNoParams(CSubsetParser::FuncDeclNoParamsContext *ctx) 
{
    if (!isVisitingDecl) return {};

    visit(ctx->type_specifier());
    string funcName = ctx->ID()->getText();

    string typeCopy = "FUNCTION";
    SymbolInfo* sym = new SymbolInfo(funcName, typeCopy);
    sym->setVarType(pendingType);
    sym->setIsFunc(true);
    symTab->insert(sym, trash);

    return {};
    
}

any CSubsetVisitorImpl::visitFuncDefParams(CSubsetParser::FuncDefParamsContext *ctx) 
{
    string funcName = ctx->ID()->getText();

    if (isVisitingDecl)
    {
        visit(ctx->type_specifier());

        currentParamTypeList.clear();
        visit(ctx->parameter_list());

        string typeCopy = "FUNCTION";
        SymbolInfo* sym = new SymbolInfo(funcName, typeCopy);
        sym->setVarType(pendingType);
        sym->setIsFunc(true);
        sym->setParamTypeList(currentParamTypeList);
        symTab->insert(sym, trash);

        paramCountOf[ctx] = (int)currentParamTypeList.size();
        frameSizeOf[ctx] = countLocalDecls(ctx->compound_statement()) * 4;
        return {};
    }

    int frameSize = 0;
    if (frameSizeOf.count(ctx)) frameSize = frameSizeOf[ctx];

    int numParams = 0;
    if (paramCountOf.count(ctx)) numParams = paramCountOf[ctx];

    asmf << funcName << ":\n";
    asmf << "\tPUSH EBP\n";
    asmf << "\tMOV EBP, ESP\n";

    for (int i = 0; i < frameSize / 4; i++)
    {
        asmf << "\tSUB ESP, 4\n";
    }

    string savedExitLabel = currentFunctionExitLabel;
    currentFunctionExitLabel = "";

    currentLocalOffset = 0;
    symTab->enterScope();
    suppressCompoundScope = true;

    // Register the parameters in the freshly-entered function scope,
    // starting at EBP+8 (tutorial section 4).
    currentParamOffset = 8;
    visit(ctx->parameter_list());

    visit(ctx->compound_statement());
    symTab->exitScope(trash);

    if (currentFunctionExitLabel.empty())
    {
        string dummyLabel = newLabel();
        currentFunctionExitLabel = newLabel();
        asmf << "." << dummyLabel << ":\n";
    }

    asmf << "." << currentFunctionExitLabel << ":\n";

    asmf << "\tADD ESP, " << frameSize << "\n";
    asmf << "\tPOP EBP\n";
    // Callee-cleanup convention (tutorial section 15.3): pop our own
    // parameters off the caller's pushed arguments.
    asmf << "\tRET " << (numParams * 4) << "\n";

    currentFunctionExitLabel = savedExitLabel;

    return {};

}

any CSubsetVisitorImpl::visitFuncDefNoParams(CSubsetParser::FuncDefNoParamsContext *ctx) 
{
    string funcName = ctx->ID()->getText();

    if (isVisitingDecl)
    {
        visit(ctx->type_specifier());  

        string nameCopy = funcName;
        string typeCopy = "FUNCTION";

        SymbolInfo* sym = new SymbolInfo(nameCopy, typeCopy);
        sym->setVarType(pendingType);  
        symTab->insert(sym, trash);

        frameSizeOf[ctx] = countLocalDecls(ctx->compound_statement()) * 4;
        return {};
    }

    int frameSize = 0;
    if (frameSizeOf.count(ctx)) frameSize = frameSizeOf[ctx];

    bool isMain = (funcName == "main");

    asmf << funcName << ":\n";
    asmf << "\tPUSH EBP\n";
    asmf << "\tMOV EBP, ESP\n";

    for (int i = 0; i < frameSize / 4; i++)
    {
        asmf << "\tSUB ESP, 4\n";
    }


    string savedExitLabel = currentFunctionExitLabel;
    currentFunctionExitLabel = "";

    currentLocalOffset = 0;
    symTab->enterScope();
    suppressCompoundScope = true;

    visit(ctx->compound_statement());
    symTab->exitScope(trash);

    if (currentFunctionExitLabel.empty())
    {

        string dummyLabel = newLabel();
        currentFunctionExitLabel = newLabel();
        asmf << "." << dummyLabel << ":\n";
    }

    asmf << "." << currentFunctionExitLabel << ":\n";

    if (isMain)
    {
        asmf << "\tADD ESP, " << frameSize << "\n";
        asmf << "\tPOP EBP\n";
        asmf << "\tMOV EAX,1\n";
        asmf << "\tXOR EBX, EBX\n";
        asmf << "\tINT 0x80\n";
        asmf << "\tPOP EBP\n";
        asmf << "\tRET\n";
    }
    else 
    {
        asmf << "\tADD ESP, " << frameSize << "\n";
        asmf << "\tPOP EBP\n";
        asmf << "\tRET \n";
    }

    currentFunctionExitLabel = savedExitLabel;
    

    return {};


   
}


any CSubsetVisitorImpl::visitParamSingleId(CSubsetParser::ParamSingleIdContext *ctx) 
{
    visit(ctx->type_specifier());
    string type = pendingType;

    if (isVisitingDecl)
    {
        // Signature-only pass: just record the type for the arity/type list.
        currentParamTypeList.push_back(type);
    }
    else
    {
        // Real codegen pass: give this parameter its EBP+offset slot in the
        // function's freshly-entered scope.
        insertParam(ctx->ID()->getSymbol(), type);
    }

    return {};
    
}

any CSubsetVisitorImpl::visitParamSingleType(CSubsetParser::ParamSingleTypeContext *ctx) 
{
    // A parameter given only as a type (no ID) can only appear in a
    // prototype/declaration -- it has no name to bind to a stack slot, so
    // it only ever contributes to the recorded type list.
    visit(ctx->type_specifier());
    if (isVisitingDecl) currentParamTypeList.push_back(pendingType);
    return {};
   
}

any CSubsetVisitorImpl::visitParamListId(CSubsetParser::ParamListIdContext *ctx) 
{
    // parameter_list is left-recursive (parameter_list COMMA type_specifier ID), so visiting
    // ctx->parameter_list() first processes earlier (leftmost) parameters,
    // which is what assigns them the lower EBP+offset the tutorial expects.
    visit(ctx->parameter_list());
    visit(ctx->type_specifier());
    string type = pendingType;

    if (isVisitingDecl)
    {
        currentParamTypeList.push_back(type);
    }
    else
    {
        insertParam(ctx->ID()->getSymbol(), type);
    }

    return {};
   
}

any CSubsetVisitorImpl::visitParamListType(CSubsetParser::ParamListTypeContext *ctx)
{
    visit(ctx->parameter_list());
    visit(ctx->type_specifier());
    if (isVisitingDecl) currentParamTypeList.push_back(pendingType);
    return {};
  
}


any CSubsetVisitorImpl::visitCompoundWithStmts(CSubsetParser::CompoundWithStmtsContext *ctx) 
{
    bool ownScope = !suppressCompoundScope;

    if (suppressCompoundScope)
    {
        suppressCompoundScope = false;
    }
    else
    {
        symTab->enterScope();
    }

    visit(ctx->statements());

    if (ownScope)
    {
        symTab->exitScope(trash);
        
    }

    return {};
    
}

any CSubsetVisitorImpl::visitCompoundEmpty(CSubsetParser::CompoundEmptyContext *ctx)
{
    if (suppressCompoundScope) suppressCompoundScope = false;

    return {};
  
}


any CSubsetVisitorImpl::visitVarDecl(CSubsetParser::VarDeclContext *ctx)
{
    visit(ctx->type_specifier());
    visit(ctx->declaration_list());

    return {};
    
}

any CSubsetVisitorImpl::visitTypeInt(CSubsetParser::TypeIntContext *ctx) 
{
    pendingType = "int";
    return {};
    
}
any CSubsetVisitorImpl::visitTypeFloat(CSubsetParser::TypeFloatContext *ctx) 
{
    pendingType = "float";
    return {};
    
}
any CSubsetVisitorImpl::visitTypeVoid(CSubsetParser::TypeVoidContext *ctx) 
{
    pendingType = "void";
    return {};
    
}

any CSubsetVisitorImpl::visitDeclId(CSubsetParser::DeclIdContext *ctx)
{
    insertVariable(ctx->ID()->getSymbol(), pendingType);
    return {};
    
}

any CSubsetVisitorImpl::visitDeclArr(CSubsetParser::DeclArrContext *ctx) 
{
    int size = stoi(ctx->CONST_INT()->getText());
    insertVariableArray(ctx->ID()->getSymbol(), pendingType, size);
    return {};
    
}

any CSubsetVisitorImpl::visitDeclListId(CSubsetParser::DeclListIdContext *ctx) 
{
    visit(ctx->declaration_list());
    insertVariable(ctx->ID()->getSymbol(), pendingType);
    return {};
    
}
any CSubsetVisitorImpl::visitDeclListArr(CSubsetParser::DeclListArrContext *ctx) 
{
    visit(ctx->declaration_list());
    int size = stoi(ctx->CONST_INT()->getText());
    insertVariableArray(ctx->ID()->getSymbol(), pendingType, size);
    return {};
   
}



any CSubsetVisitorImpl::visitStatementsSingle(CSubsetParser::StatementsSingleContext *ctx) 
{
    return visit(ctx->statement());
    
}

any CSubsetVisitorImpl::visitStatementsMulti(CSubsetParser::StatementsMultiContext *ctx) 
{
    visit(ctx->statements());
    visit(ctx->statement());
    return {};
    
}

any CSubsetVisitorImpl::visitStmtVarDecl(CSubsetParser::StmtVarDeclContext *ctx) 
{
    return visit(ctx->var_declaration());
    
}

any CSubsetVisitorImpl::visitStmtExprStmt(CSubsetParser::StmtExprStmtContext *ctx) 
{
    return visit(ctx->expression_statement());
    
}
any CSubsetVisitorImpl::visitStmtCompound(CSubsetParser::StmtCompoundContext *ctx) 
{
    return visit(ctx->compound_statement());
    
}
any CSubsetVisitorImpl::visitStmtFor(CSubsetParser::StmtForContext *ctx) 
{
    // "for ( expression_statement expression_statement expression ) statement":
    // expression_statement(0) is the init, expression_statement(1) is the
    // condition, expression() is the increment, statement() is the body.
    string startLabel = newLabel();
    string endLabel = newLabel();

    currentStmtLine = ctx->getStart()->getLine();

    // initializer
    visit(ctx->expression_statement(0));

    asmf << "." << startLabel << ":\n";

    // condition -- an empty condition (bare "for(;;)") means "loop forever",
    // so we only emit the test/branch when there is an actual expression.
    if (auto exprStmt = dynamic_cast<CSubsetParser::ExprStmtExprContext*>(ctx->expression_statement(1)))
    {
        visit(exprStmt);
        asmf << "\tCMP EAX, 0\n";
        asmf << "\tJE ." << endLabel << "       ; Line " << currentStmtLine << "\n";
    }

    visit(ctx->statement());

    // increment
    visit(ctx->expression());

    asmf << "\tJMP ." << startLabel << "\n";
    asmf << "." << endLabel << ":\n";

    return {};
    
}
any CSubsetVisitorImpl::visitStmtIf(CSubsetParser::StmtIfContext *ctx) 
{
    asmf << "." << newLabel() << ":\n";
    currentStmtLine = ctx->getStart()->getLine();

    string endLabel = newLabel();

    visit(ctx->expression());
    asmf << "\tCMP EAX, 0\n";
    asmf << "\tJE ." << endLabel << "       ; Line " << currentStmtLine << "\n";

    visit(ctx->statement());

    asmf << "." << endLabel << ":\n";

    return {};
    
}
any CSubsetVisitorImpl::visitStmtIfElse(CSubsetParser::StmtIfElseContext *ctx) 
{
    asmf << "." << newLabel() << ":\n";
    currentStmtLine = ctx->getStart()->getLine();

    string elseLabel = newLabel();
    string endLabel = newLabel();

    visit(ctx->expression());
    asmf << "\tCMP EAX, 0\n";
    asmf << "\tJE ." << elseLabel << "       ; Line " << currentStmtLine << "\n";

    // if-body is statement(0), else-body is statement(1)
    visit(ctx->statement(0));
    asmf << "\tJMP ." << endLabel << "\n";

    asmf << "." << elseLabel << ":\n";
    visit(ctx->statement(1));

    asmf << "." << endLabel << ":\n";

    return {};
    
}
any CSubsetVisitorImpl::visitStmtWhile(CSubsetParser::StmtWhileContext *ctx) 
{
    string startLabel = newLabel();
    string endLabel = newLabel();

    asmf << "." << startLabel << ":\n";
    currentStmtLine = ctx->getStart()->getLine();

    visit(ctx->expression());
    asmf << "\tCMP EAX, 0\n";
    asmf << "\tJE ." << endLabel << "       ; Line " << currentStmtLine << "\n";

    visit(ctx->statement());

    asmf << "\tJMP ." << startLabel << "\n";
    asmf << "." << endLabel << ":\n";

    return {};
    
}

any CSubsetVisitorImpl::visitStmtPrintln(CSubsetParser::StmtPrintlnContext *ctx) 
{   
    asmf << "." << newLabel() << ":\n";

    string name = ctx->ID()->getText();
    SymbolInfo* sym = symTab->lookUpSilent(name);

    asmf << loadVariableStr(sym) << "       ; Line " << ctx->getStart()->getLine() << "\n";
    asmf << "\tCALL print_number\n";

    return {};
    
}

any CSubsetVisitorImpl::visitStmtReturn(CSubsetParser::StmtReturnContext *ctx) 
{
    

    asmf << "." << newLabel() << ":\n";

    currentStmtLine = ctx->getStart()->getLine();
    visit(ctx->expression());

    string afterLabel = newLabel();

    if (currentFunctionExitLabel.empty())
    {
        currentFunctionExitLabel = newLabel();
    }

    asmf << "\tJMP ." << currentFunctionExitLabel << "\n";
    asmf << "." << afterLabel << ":\n";

    return {};
   
}



any CSubsetVisitorImpl::visitExprStmtEmpty(CSubsetParser::ExprStmtEmptyContext *ctx) 
{
    return {};
    
}

any CSubsetVisitorImpl::visitExprStmtExpr(CSubsetParser::ExprStmtExprContext *ctx) 
{
    asmf << "." << newLabel() << ":\n";

    currentStmtLine = ctx->getStart()->getLine();
    visit(ctx->expression());

    return {};
   
}


any CSubsetVisitorImpl::visitVarId(CSubsetParser::VarIdContext *ctx) 
{
    string name = ctx->ID()->getText();
    varSymOf[ctx] = symTab->lookUpSilent(name);
    
    return {};
    
}
any CSubsetVisitorImpl::visitVarArr(CSubsetParser::VarArrContext *ctx) 
{
    string name = ctx->ID()->getText();
    SymbolInfo* sym = symTab->lookUpSilent(name);
    varSymOf[ctx] = sym;

    // Evaluate the index expression, then scale it by the element size.
    visit(ctx->expression());
    asmf << "\tMOV EBX, 4\n";
    asmf << "\tMUL EBX              ; index * 4 (element size)\n";

    if (sym->isGlobal())
    {
        // Global array (tutorial section 9.1): byte offset goes in EBX,
        // used later as [name + EBX].
        asmf << "\tMOV EBX, EAX         ; byte offset into " << name << "\n";
        asmf << "\tPUSH EBX             ; save array offset across RHS eval\n";
    }
    else
    {
        // Local array (tutorial section 9.2): add |base_offset| then negate
        // so [EBP + ESI] lands on the right slot.
        int baseOffset = -sym->getStackOffset();
        asmf << "\tADD EAX, " << baseOffset << "\n";
        asmf << "\tNEG EAX\n";
        asmf << "\tMOV ESI, EAX         ; ESI = negative displacement from EBP\n";
        asmf << "\tPUSH ESI             ; save array offset across RHS eval\n";
    }

    return {};
   
}

any CSubsetVisitorImpl::visitExprLogic(CSubsetParser::ExprLogicContext *ctx) 
{
    return visit(ctx->logic_expression());
   
}
any CSubsetVisitorImpl::visitExprAssign(CSubsetParser::ExprAssignContext *ctx) 
{
    visit(ctx->variable());
    SymbolInfo* sym = varSymOf[ctx->variable()];

    // For an array element, the address offset computed by visitVarArr()
    // is sitting on the stack (pushed there). Evaluating the RHS is free to
    // clobber EBX/ESI/etc, so we only pop the saved offset back right
    // before the store, once the RHS value is safely in EAX.
    visit(ctx->logic_expression());

    if (sym->isArray())
    {
        if (sym->isGlobal()) asmf << "\tPOP EBX\n";
        else asmf << "\tPOP ESI\n";
    }

    storeVariable(sym);

    asmf << "\tPUSH EAX\n";
    asmf << "\tPOP EAX\n";

    return {};
    
}
any CSubsetVisitorImpl::visitLogicSingle(CSubsetParser::LogicSingleContext *ctx) 
{
    return visit(ctx->rel_expression());
   
}
any CSubsetVisitorImpl::visitLogicOp(CSubsetParser::LogicOpContext *ctx) 
{
    string op = ctx->LOGICOP()->getText();

    
    string continueLabel = newLabel();
    string trueLabel = newLabel();
    string endLabel = newLabel();
    string falseLabel = newLabel();

    visit(ctx->rel_expression(0));
    asmf << "\tCMP EAX, 0\n";

    if (op == "||")
    {
        asmf << "\tJNE ." << trueLabel << "\n";
        asmf << "\tJMP ." << continueLabel << "\n";
        asmf << "." << continueLabel << ":\n";
        visit(ctx->rel_expression(1));
        asmf << "\tCMP EAX, 0\n";
        asmf << "\tJNE ." << trueLabel << "\n";
        asmf << "\tJMP ." << falseLabel << "\n";
    }
    else // "&&"
    {
        asmf << "\tJNE ." << continueLabel << "\n";
        asmf << "\tJMP ." << falseLabel << "\n";
        asmf << "." << continueLabel << ":\n";
        visit(ctx->rel_expression(1));
        asmf << "\tCMP EAX, 0\n";
        asmf << "\tJNE ." << trueLabel << "\n";
        asmf << "\tJMP ." << falseLabel << "\n";
    }

    asmf << "." << trueLabel << ":\n";
    asmf << "\tMOV EAX, 1       ; Line " << currentStmtLine << "\n";
    asmf << "\tJMP ." << endLabel << "\n";
    asmf << "." << falseLabel << ":\n";
    asmf << "\tMOV EAX, 0\n";
    asmf << "." << endLabel << ":\n";

    return {};
    
}

any CSubsetVisitorImpl::visitRelSingle(CSubsetParser::RelSingleContext *ctx) 
{
    return visit(ctx->simple_expression());
    
}
any CSubsetVisitorImpl::visitRelOp(CSubsetParser::RelOpContext *ctx) 
{
    // Save the right operand on the STACK, not in a fixed register: the
    // left operand (simple_expression(0)) can itself contain arbitrary
    // arithmetic that needs scratch registers of its own, and a fixed
    // register would get clobbered by that nested evaluation.
    visit(ctx->simple_expression(1));
    asmf << "\tPUSH EAX\n";
    visit(ctx->simple_expression(0));
    asmf << "\tPOP EDX\n";
    asmf << "\tCMP EAX, EDX\n";

    string op = ctx->RELOP()->getText();
    string jmp;

    if (op == "<") jmp = "JL";
    else if (op == "<=") jmp = "JLE";
    else if (op == ">") jmp = "JG";
    else if (op == ">=") jmp = "JGE";
    else if (op == "==") jmp = "JE";
    else jmp = "JNE";

    string trueLabel = newLabel();
    string endLabel = newLabel();
    string falseLabel = newLabel();

    asmf << "\t" << jmp << " ." << trueLabel << "\n";
    asmf << "\tJMP ." << falseLabel << "\n";
    asmf << "." << trueLabel << ":\n";
    asmf << "\tMOV EAX, 1       ; Line " << currentStmtLine << "\n";
    asmf << "\tJMP ." << endLabel << "\n";
    asmf << "." << falseLabel << ":\n";
    asmf << "\tMOV EAX, 0\n";
    asmf << "." << endLabel << ":\n";
    
    return {};
    
}

any CSubsetVisitorImpl::visitSimpleSingle(CSubsetParser::SimpleSingleContext *ctx) 
{
    return visit(ctx->term());
    
}
any CSubsetVisitorImpl::visitSimpleAdd(CSubsetParser::SimpleAddContext *ctx) 
{
    visit(ctx->term());
    asmf << "\tPUSH EAX\n";
    visit(ctx->simple_expression());
    asmf << "\tPOP EDX\n";

    string sign = ctx->ADDOP()->getText();
    if (sign == "+") asmf << "\tADD EAX, EDX\n";
    else asmf << "\tSUB EAX, EDX\n";

    asmf << "\tPUSH EAX\n";
    asmf << "\tPOP EAX       ; Line " << currentStmtLine << "\n";

    return {};
    
}

any CSubsetVisitorImpl::visitTermSingle(CSubsetParser::TermSingleContext *ctx) 
{
    return visit(ctx->unary_expression());
    
}

any CSubsetVisitorImpl::visitTermMul(CSubsetParser::TermMulContext *ctx) 
{
    // Same fix as RelOp/SimpleAdd: save the right operand on the STACK, not
    // in a fixed register. ctx->term() (the left operand) can itself be a
    // TermMul -- e.g. "1*(2+3)%3" is TermMul(TermMul(1,'*',(2+3)), '%', 3)
    // -- and that nested TermMul needs its OWN scratch register for its OWN
    // right operand. A fixed register (previously ECX via MOV) gets
    // clobbered by the inner call before the outer operation runs; the
    // stack nests correctly no matter how deep the expression is.
    visit(ctx->unary_expression());
    asmf << "\tPUSH EAX\n";
    visit(ctx->term());
    asmf << "\tPOP ECX\n";

    string op = ctx->MULOP()->getText();

    if (op == "*")
    {
        // MUL always overwrites EDX:EAX with the full product, so there is
        // nothing to clear/extend beforehand.
        asmf << "\tMUL ECX\n";
        asmf << "\tPUSH EAX\n";
        asmf << "\tPOP EAX       ; Line " << currentStmtLine << "\n";
    }
    else
    {
        // Unsigned division (tutorial section 5.3): clear EDX, don't
        // sign-extend it. (CWD/CDQ are for signed IDIV, and CWD in
        // particular only touches the 16-bit DX half of EDX -- leaving
        // stale bits in EDX's upper half here would silently corrupt the
        // 64-bit EDX:EAX dividend DIV reads.)
        asmf << "\tXOR EDX, EDX\n";
        asmf << "\tDIV ECX\n";

        if (op == "%")
        {
            asmf << "\tPUSH EDX\n";
            asmf << "\tPOP EAX       ; Line " << currentStmtLine << "\n";
        }
        else
        {
            asmf << "\tPUSH EAX\n";
            asmf << "\tPOP EAX       ; Line " << currentStmtLine << "\n";
        }
    }

    return {};
   
}

any CSubsetVisitorImpl::visitUnaryAdd(CSubsetParser::UnaryAddContext *ctx) 
{
    visit(ctx->unary_expression());
    if (ctx->ADDOP()->getText() == "-")
    {
        asmf << "\tNEG EAX\n";
        asmf << "\tPUSH EAX\n";
        asmf << "\tPOP EAX       ; Line " << currentStmtLine << "\n";
    }

    return {};
    
}
any CSubsetVisitorImpl::visitUnaryNot(CSubsetParser::UnaryNotContext *ctx) 
{
    visit(ctx->unary_expression());
    asmf << "\tNOT EAX\n";
    asmf << "\tPUSH EAX\n";
    asmf << "\tPOP EAX       ; Line " << currentStmtLine << "\n";

    return {};
   
}
any CSubsetVisitorImpl::visitUnaryFactor(CSubsetParser::UnaryFactorContext *ctx) 
{
    return visit(ctx->factor());
    
}

any CSubsetVisitorImpl::visitFactorVar(CSubsetParser::FactorVarContext *ctx) 
{
    visit(ctx->variable());
    SymbolInfo* sym = varSymOf[ctx->variable()];

    // If this was an array element, visitVarArr() already pushed the
    // computed offset (EBX for global, ESI for local); reload it now,
    // right before it's actually used, so nothing in between could clobber it.
    if (sym->isArray())
    {
        if (sym->isGlobal()) asmf << "\tPOP EBX\n";
        else asmf << "\tPOP ESI\n";
    }

    asmf << loadVariableStr(sym) << "       ; Line " << currentStmtLine << "\n";

    return {};
    
}
any CSubsetVisitorImpl::visitFactorCall(CSubsetParser::FactorCallContext *ctx) 
{
    string funcName = ctx->ID()->getText();
    SymbolInfo* funcSym = symTab->lookUpSilent(funcName);
    bool isVoidCall = (funcSym != nullptr && funcSym->getVarType() == "void");

    if (ctx->argument_list()) visit(ctx->argument_list());

    asmf << "\tCALL " << funcName << "       ; Line " << currentStmtLine << "\n";
    asmf << "\tPUSH EAX\n";

    if (isVoidCall)
    {
        asmf << "\tPOP EAX\n";
    }
    else
    {
        asmf << "\tPOP EAX       ; Line " << currentStmtLine << "\n";
    }

    return {};
   
}
any CSubsetVisitorImpl::visitFactorParen(CSubsetParser::FactorParenContext *ctx) 
{
    return visit(ctx->expression());
   
}
any CSubsetVisitorImpl::visitFactorInt(CSubsetParser::FactorIntContext *ctx) 
{
    asmf << "\tMOV EAX, " << ctx->CONST_INT()->getText() << "       ; Line " << currentStmtLine << "\n";

    return {};
    
}
any CSubsetVisitorImpl::visitFactorFloat(CSubsetParser::FactorFloatContext *ctx) 
{
    return {};
   
}
any CSubsetVisitorImpl::visitFactorInc(CSubsetParser::FactorIncContext *ctx) 
{
    visit(ctx->variable());
    SymbolInfo* sym = varSymOf[ctx->variable()];

    // Same fix as visitFactorVar/visitExprAssign: if this was an array
    // element, visitVarArr() pushed the computed offset (EBX for global,
    // ESI for local) and it must be popped back before we can load/store
    // through it. Leaving it unpopped desyncs the stack for anything that
    // happens after this factor in the same expression/statement.
    if (sym->isArray())
    {
        if (sym->isGlobal()) asmf << "\tPOP EBX\n";
        else asmf << "\tPOP ESI\n";
    }

    asmf << loadVariableStr(sym) << "       ; Line " << currentStmtLine << "\n";
    asmf << "\tPUSH EAX\n";
    asmf << "\tINC EAX\n";
    asmf << storeVariableStr(sym) << "\n";
    asmf << "\tPOP EAX" << "       ; Line " << ctx->getStart()->getLine() << "\n";
    
    return {};

    
}
any CSubsetVisitorImpl::visitFactorDec(CSubsetParser::FactorDecContext *ctx) 
{
    visit(ctx->variable());
    SymbolInfo* sym = varSymOf[ctx->variable()];

    if (sym->isArray())
    {
        if (sym->isGlobal()) asmf << "\tPOP EBX\n";
        else asmf << "\tPOP ESI\n";
    }

    asmf << loadVariableStr(sym) << "       ; Line " << currentStmtLine << "\n";
    asmf << "\tPUSH EAX\n";
    asmf << "\tDEC EAX\n";
    asmf << storeVariableStr(sym) << "\n";
    asmf << "\tPOP EAX" << "       ; Line " << ctx->getStart()->getLine() << "\n";
    
    return {};    
   
}

any CSubsetVisitorImpl::visitArgListSome(CSubsetParser::ArgListSomeContext *ctx) 
{
    return visit(ctx->arguments());
   
}
any CSubsetVisitorImpl::visitArgListEmpty(CSubsetParser::ArgListEmptyContext *ctx) 
{
    return {};    
   
}

// Arguments must land on the stack right-to-left (tutorial section 15.1),
// so the caller's first argument ends up closest to EBP+8. "arguments" is
// left-recursive (arguments COMMA logic_expression | logic_expression), so
// ArgsMultiContext is always the OUTERMOST node and its trailing
// logic_expression() is the LAST argument written in the source. Evaluating
// and pushing that one first, then recursing into ctx->arguments() for the
// earlier ones, naturally pushes them in right-to-left order.
any CSubsetVisitorImpl::visitArgsMulti(CSubsetParser::ArgsMultiContext *ctx) 
{
    visit(ctx->logic_expression());
    asmf << "\tPUSH EAX             ; push argument\n";
    visit(ctx->arguments());
    return {};
    
}
any CSubsetVisitorImpl::visitArgsSingle(CSubsetParser::ArgsSingleContext *ctx) 
{
    visit(ctx->logic_expression());
    asmf << "\tPUSH EAX             ; push argument\n";
    return {};
   
}