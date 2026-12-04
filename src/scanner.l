/* ============================================================
 * scanner.l  -  Analisador Lexico do C-  (Flex)
 * ------------------------------------------------------------
 * Reconhece: palavras-chave, ID, NUM, operadores, delimitadores
 * e comentários de bloco e de linha (n aninhados, podem ter varias linhas).
 * Conta linhas com yylineno. Em erro léxico aborta no formato:
 *     ERRO LEXICO: "lexema" - LINHA: X
 *
 * OBS: os nomes de token (IF, ELSE, NUM, ID, ...) vem do parser.y
 *      via "parser.tab.h".
 * ============================================================ */

%option noyywrap
%option yylineno

%{
#include "globals.h"
#include "ast.h"
#include "parser.tab.h"   /* gerado por: bison -d parser.y */

/* yylval.name / yylval.val são definidos pelo %union do parser.y */
%}

digito    [0-9]
letra     [a-zA-Z]
ID        ({letra}|_)({letra}|_|{digito})*
NUM       {digito}+

%%

[ \t\r]+            ;                 /* espaços em branco: ignora       */
\n                  ;                 /* yylineno já incrementa sozinho  */
"//"[^\n]*          ;                 /* comentário de uma linha: ignora */
"/*"                { /* comentário: consome ate "*\/" */
                        int c;
                        for (;;) {
                            c = input();
                            if (c == EOF) {
                                printf("ERRO LEXICO: \"/*\" - LINHA: %d\n", yylineno);
                                exit(1);               /* comentário n fechado */
                            }
                            if (c == '*') {
                                c = input();
                                if (c == '/') break;    /* fim do comentário     */
                                if (c == EOF) {
                                    printf("ERRO LEXICO: \"/*\" - LINHA: %d\n", yylineno);
                                    exit(1);
                                }
                                unput(c);
                            }
                        }
                    }

"else"              { return ELSE;   }
"if"                { return IF;     }
"int"               { return INT;    }
"return"            { return RETURN; }
"void"              { return VOID;   }
"while"             { return WHILE;  }

{ID}                { yylval.name = copyString(yytext); return ID;  }
{NUM}               { yylval.val  = atoi(yytext);       return NUM; }

"+"                 { return PLUS;   }
"-"                 { return MINUS;  }
"*"                 { return TIMES;  }
"/"                 { return OVER;   }
"<="                { return LE;     }
"<"                 { return LT;     }
">="                { return GE;     }
">"                 { return GT;     }
"=="                { return EQ;     }
"!="                { return NE;     }
"="                 { return ASSIGN; }
";"                 { return SEMI;   }
","                 { return COMMA;  }
"("                 { return LPAREN; }
")"                 { return RPAREN; }
"["                 { return LBRACK; }
"]"                 { return RBRACK; }
"{"                 { return LBRACE; }
"}"                 { return RBRACE; }

.                   { /* qualquer outra coisa = erro léxico */
                        printf("ERRO LEXICO: \"%s\" - LINHA: %d\n", yytext, yylineno);
                        exit(1);
                    }

%%
