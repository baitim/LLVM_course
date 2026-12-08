%skeleton "lalr1.cc"
%require "3.8"
%define api.value.type variant
%define api.token.constructor
%define parse.error verbose
%locations
%parse-param { Compiler &gen }

%code requires {
  #include "compiler.hpp"
}
%code provides {
  yy::parser::symbol_type yylex();
}

%token <std::string> NAME "identifier"
%token <uint32_t> NUMBER "integer"
%token FN "fn" CONST "const" GRID "grid" LET "let" RETURN "return"
%token IF "if" ELSE "else" WHILE "while" PIXEL "pixel" FLUSH "flush" RANDOM "random"
%token EQ "==" NE "!=" LE "<=" GE ">=" SHL "<<" SHR ">>"

%left '|'
%left '^'
%left '&'
%left EQ NE
%left '<' '>' LE GE
%left SHL SHR
%left '+' '-'
%left '*' '/' '%'
%precedence NEG

%type <Names> parameters names
%type <Values> arguments values
%type <llvm::Value *> expr call result cell
%type <IfBlocks> if_head
%type <llvm::BasicBlock *> if_then
%type <LoopBlocks> while_start while_head

%%
program: %empty | program declaration;

declaration:
    CONST NAME '=' NUMBER ';'       { gen.constant($2, $4, @2.begin.line); }
  | GRID NAME '[' NUMBER ']' ';'    { gen.grid($2, $4, @2.begin.line); }
  | function_head '{' statements result '}' { gen.endFunction($4); }
  ;

function_head: FN NAME '(' parameters ')' { gen.beginFunction($2, $4, @2.begin.line); };
parameters: %empty { $$ = Names{}; } | names;
names:
    NAME           { $$ = Names{$1}; }
  | names ',' NAME { $$ = std::move($1); $$.push_back($3); }
  ;

result: %empty { $$ = gen.ir.getInt32(0); } | RETURN expr ';' { $$ = $2; };
block: '{' { gen.openScope(); } statements '}' { gen.closeScope(); };
statements: %empty | statements statement;
statement:
    LET NAME '=' expr ';' { gen.local($2, $4, @2.begin.line); }
  | NAME '=' expr ';'     { gen.ir.CreateStore($3, gen.variable($1, @1.begin.line)); }
  | cell '=' expr ';'     { gen.ir.CreateStore($3, $1); }
  | call ';'
  | PIXEL '(' expr ',' expr ',' expr ')' ';' { gen.ir.CreateCall(gen.pixel, {$3, $5, $7}); }
  | FLUSH '(' ')' ';'     { gen.ir.CreateCall(gen.flush); }
  | if_then optional_else { gen.jump($1); gen.enter($1); }
  | while_head block      { gen.jump($1.test); gen.enter($1.end); }
  ;

if_head: IF '(' expr ')' { $$ = gen.beginIf($3); };
if_then: if_head block   { gen.jump($1.end); gen.enter($1.otherwise); $$ = $1.end; };
optional_else: %empty | ELSE block;
while_start: WHILE { $$ = gen.beginLoop(); };
while_head: while_start '(' expr ')' { gen.loopCondition($1, $3); $$ = $1; };

cell: NAME '[' expr ']' { $$ = gen.element($1, $3, @1.begin.line); };
call: NAME '(' arguments ')' { $$ = gen.call($1, $3, @1.begin.line); };
arguments: %empty { $$ = Values{}; } | values;
values:
    expr            { $$ = Values{$1}; }
  | values ',' expr { $$ = std::move($1); $$.push_back($3); }
  ;

expr:
    NUMBER           { $$ = gen.ir.getInt32($1); }
  | NAME             { $$ = gen.read($1, @1.begin.line); }
  | cell             { $$ = gen.ir.CreateLoad(gen.ir.getInt32Ty(), $1); }
  | call
  | RANDOM '(' ')'   { $$ = gen.ir.CreateCall(gen.random); }
  | '(' expr ')'     { $$ = $2; }
  | '-' expr %prec NEG { $$ = gen.ir.CreateNeg($2); }
  | expr '+' expr    { $$ = gen.ir.CreateAdd($1, $3); }
  | expr '-' expr    { $$ = gen.ir.CreateSub($1, $3); }
  | expr '*' expr    { $$ = gen.ir.CreateMul($1, $3); }
  | expr '/' expr    { $$ = gen.ir.CreateSDiv($1, $3); }
  | expr '%' expr    { $$ = gen.ir.CreateSRem($1, $3); }
  | expr SHL expr    { $$ = gen.ir.CreateShl($1, $3); }
  | expr SHR expr    { $$ = gen.ir.CreateAShr($1, $3); }
  | expr '&' expr    { $$ = gen.ir.CreateAnd($1, $3); }
  | expr '^' expr    { $$ = gen.ir.CreateXor($1, $3); }
  | expr '|' expr    { $$ = gen.ir.CreateOr($1, $3); }
  | expr EQ expr     { $$ = gen.compare(llvm::CmpInst::ICMP_EQ, $1, $3); }
  | expr NE expr     { $$ = gen.compare(llvm::CmpInst::ICMP_NE, $1, $3); }
  | expr '<' expr    { $$ = gen.compare(llvm::CmpInst::ICMP_SLT, $1, $3); }
  | expr LE expr     { $$ = gen.compare(llvm::CmpInst::ICMP_SLE, $1, $3); }
  | expr '>' expr    { $$ = gen.compare(llvm::CmpInst::ICMP_SGT, $1, $3); }
  | expr GE expr     { $$ = gen.compare(llvm::CmpInst::ICMP_SGE, $1, $3); }
  ;
%%

void yy::parser::error(const location_type &where, const std::string &message) {
  throw std::runtime_error(std::to_string(where.begin.line) + ":" +
                           std::to_string(where.begin.column) + ": " + message);
}
