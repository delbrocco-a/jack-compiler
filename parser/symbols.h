#ifndef SYMBOLS_H
#define SYMBOLS_H

#include "lexer.h"
#include "parser.h"

// Symbol Table Entry =========================================================

typedef enum {
    VOID,
    INT,
    CHAR,
    BOOLEAN,
} SymType;

typedef enum {
    NONE,
    STATIC,
    FIELD,
    ARGUMENT,
    VARIABLE,
    CLASS,
    SUBROUTINE
} SymKind;

typedef struct SymTblEntry {
    char* id;
    int index;
    SymType type;
    SymKind kind;
} SymTblEntry;

// Symbol Table Scopes ========================================================

typedef struct {
    char* id;
    SymTblEntry entries[100];
    int statics;
    int fields;
    int size;
} Global;

typedef struct {
    char* id;
    int size;
    int args;
    int vars;
    int isMethod;
    int isConstr;
    SymType returns;
    SymTblEntry entries[100];
} Local;

// Symbol Table Functions =====================================================

int InitSymbolTable();
SymTblEntry Symbol(char* name, SymType type, SymKind kind);
int StopSymbolTable();

Global initClass(char* name);
Local initSubroutine(char* name, SymType returns, int isMethod, int isConstr);

int appendToGlobal(Global global, SymTblEntry symbol);
int appendSymTo(Local local, SymTblEntry symbol);

SymTblEntry* globalLookup(char* symbol, Global global);
SymTblEntry* localLookup(char* symbol, Local local);

#endif