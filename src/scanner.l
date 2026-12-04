/* ============================================================
 * scanner.l  -  Analisador Lexico do C-  (Flex)
 * ------------------------------------------------------------
 * [Pessoa A]
 * Reconhece: palavras-chave, ID, NUM, operadores, delimitadores
 * e comentarios de bloco e de linha (nao aninhados, podem ter varias linhas).
 * Conta linhas com yylineno. Em erro lexico aborta no formato:
 *     ERRO LEXICO: "lexema" - LINHA: X
 *
 * OBS: os nomes de token (IF, ELSE, NUM, ID, ...) vem do parser.y
 *      via "parser.tab.h". Mantenha-os sincronizados com o Bison.
 * ============================================================ */

%option noyywrap
%option yylineno

%{
#include "globals.h"
#include "ast.h"
#include "parser.tab.h"   /* gerado por: bison -d parser.y */

/* yylval.name / yylval.val sao definidos pelo %union do parser.y */
%}

digito    [0-9]
letra     [a-zA-Z]
ID        ({letra}|_)({letra}|_|{digito})*
NUM       {digito}+

%%

[ \t\r]+            ;                 /* espacos em branco: ignora       */
\n                  ;                 /* yylineno ja incrementa sozinho  */
"//"[^\n]*          ;                 /* comentario de uma linha: ignora */
"/*"                { /* comentario: consome ate "*\/" */
                        int c;
                        for (;;) {
                            c = input();
                            if (c == EOF) {
                                printf("ERRO LEXICO: \"/*\" - LINHA: %d\n", yylineno);
                                exit(1);               /* comentario nao fechado */
                            }
                            if (c == '*') {
                                c = input();
                                if (c == '/') break;    /* fim do comentario     */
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

.                   { /* qualquer outra coisa = erro lexico */
                        printf("ERRO LEXICO: \"%s\" - LINHA: %d\n", yytext, yylineno);
                        exit(1);
                    }

%%
