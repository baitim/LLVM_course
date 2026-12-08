%option noyywrap nounput noinput nodefault never-interactive
%{
#include "parser.hpp"

#include <cstdlib>
#include <limits>

using Parser = yy::parser;
static yy::location loc;
#define YY_DECL Parser::symbol_type yylex()
#define YY_USER_ACTION loc.step(); loc.columns(yyleng);
%}
%%
[ \t\r]+              ;
\n+                   { loc.lines(yyleng); }
"#"[^\n]*             ;
"fn"                  { return Parser::make_FN(loc); }
"const"               { return Parser::make_CONST(loc); }
"grid"                { return Parser::make_GRID(loc); }
"let"                 { return Parser::make_LET(loc); }
"return"              { return Parser::make_RETURN(loc); }
"if"                  { return Parser::make_IF(loc); }
"else"                { return Parser::make_ELSE(loc); }
"while"               { return Parser::make_WHILE(loc); }
"pixel"               { return Parser::make_PIXEL(loc); }
"flush"               { return Parser::make_FLUSH(loc); }
"random"              { return Parser::make_RANDOM(loc); }
"=="                  { return Parser::make_EQ(loc); }
"!="                  { return Parser::make_NE(loc); }
"<="                  { return Parser::make_LE(loc); }
">="                  { return Parser::make_GE(loc); }
"<<"                  { return Parser::make_SHL(loc); }
">>"                  { return Parser::make_SHR(loc); }
[0-9]+|0[xX][a-fA-F0-9]+ {
  int base = yyleng > 1 && (yytext[1] == 'x' || yytext[1] == 'X') ? 16 : 10;
  auto value = std::strtoull(yytext, nullptr, base);
  if (value > std::numeric_limits<uint32_t>::max())
    throw Parser::syntax_error(loc, "integer literal exceeds 32 bits");
  return Parser::make_NUMBER(static_cast<uint32_t>(value), loc);
}
[A-Za-z_][A-Za-z0-9_]* { return Parser::make_NAME(yytext, loc); }
[][(){};,=+*/%&|^<>-]  { return Parser::symbol_type(yytext[0], loc); }
.                      { throw Parser::syntax_error(loc, "unexpected character: " + std::string(yytext)); }
<<EOF>>                { loc.step(); return Parser::make_YYEOF(loc); }
%%
