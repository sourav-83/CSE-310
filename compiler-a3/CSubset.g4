grammar CSubset;
import Lexer;


start : program ;

program
    : program unit    # ProgramMulti
    | unit            # ProgramSingle
    ;

unit
    : var_declaration # UnitVar
    | func_declaration # UnitFuncDecl
    | func_definition # UnitFuncDef
    ;

func_declaration
    : type_specifier ID LPAREN parameter_list RPAREN SEMICOLON  # FuncDeclParams
    | type_specifier ID LPAREN RPAREN SEMICOLON                 # FuncDeclNoParams
    ;

func_definition
    : type_specifier ID LPAREN parameter_list RPAREN compound_statement  # FuncDefParams
    | type_specifier ID LPAREN RPAREN compound_statement                 # FuncDefNoParams
    ;

parameter_list
    : parameter_list COMMA type_specifier ID    # ParamListId
    | parameter_list COMMA type_specifier ADDOP?       # ParamListType
    | type_specifier ID                         # ParamSingleId
    | type_specifier ADDOP?                            # ParamSingleType
    ;

compound_statement
    : LCURL statements RCURL   # CompoundWithStmts
    | LCURL RCURL              # CompoundEmpty
    ;

var_declaration
    : type_specifier declaration_list SEMICOLON  # VarDecl
    ;

type_specifier
    : INT    # TypeInt
    | FLOAT  # TypeFloat
    | VOID   # TypeVoid
    ;

declaration_list
    : declaration_list COMMA ID                        # DeclListId
    | declaration_list COMMA ID LTHIRD CONST_INT RTHIRD # DeclListArr
    | declaration_list ADDOP ID                         # DeclListBadOperand
    | ID                                                # DeclId
    | ID LTHIRD CONST_INT RTHIRD                        # DeclArr
    ;

statements
    : statement             # StatementsSingle
    | statements statement  # StatementsMulti
    ;

statement
    : var_declaration                                                        # StmtVarDecl
    | expression_statement                                                   # StmtExprStmt
    | compound_statement                                                     # StmtCompound
    | FOR LPAREN expression_statement expression_statement expression RPAREN statement  # StmtFor
    | IF LPAREN expression RPAREN statement                                  # StmtIf
    | IF LPAREN expression RPAREN statement ELSE statement                   # StmtIfElse
    | WHILE LPAREN expression RPAREN statement                               # StmtWhile
    | PRINTLN LPAREN ID RPAREN SEMICOLON                                     # StmtPrintln
    | RETURN expression SEMICOLON                                            # StmtReturn
    ;

expression_statement
    : SEMICOLON             # ExprStmtEmpty
    | expression SEMICOLON  # ExprStmtExpr
    ;

variable
    : ID                          # VarId
    | ID LTHIRD expression RTHIRD # VarArr
    ;

expression
    : logic_expression                         # ExprLogic
    | variable ASSIGNOP logic_expression        # ExprAssign
    ;

logic_expression
    : rel_expression                         # LogicSingle
    | rel_expression LOGICOP rel_expression  # LogicOp
    ;

rel_expression
    : simple_expression                        # RelSingle
    | simple_expression RELOP simple_expression # RelOp
    ;

simple_expression
    : term                             # SimpleSingle
    | simple_expression ADDOP term     # SimpleAdd
    | simple_expression ADDOP ASSIGNOP # SimpleAddBadOperand
    ;

term
    : unary_expression          # TermSingle
    | term MULOP unary_expression # TermMul
    ;

unary_expression
    : ADDOP unary_expression  # UnaryAdd
    | NOT unary_expression    # UnaryNot
    | factor                  # UnaryFactor
    ;

factor
    : variable                       # FactorVar
    | ID LPAREN argument_list RPAREN # FactorCall
    | LPAREN expression RPAREN       # FactorParen
    | CONST_INT                      # FactorInt
    | CONST_FLOAT                    # FactorFloat
    | variable INCOP                 # FactorInc
    | variable DECOP                 # FactorDec
    ;

argument_list
    : arguments  # ArgListSome
    |            # ArgListEmpty
    ;

arguments
    : arguments COMMA logic_expression  # ArgsMulti
    | logic_expression                  # ArgsSingle
    ;
