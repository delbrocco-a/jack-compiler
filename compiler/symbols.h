/******************************************************************************
University of Leeds
School of Computing
COMP2932- Compiler Design and Construction
The Symbol Tables Module

I confirm that the following code has been developed and written by me and it
is entirely the result of my own work. I also confirm that I have not copied
any parts of this program from another person or any other source or
facilitated someone to copy this program from me. I confirm that I will not
publish the program online or share it with anyone without permission of the
module leader.

Student Name:
Student ID:
Email:
******************************************************************************/

#ifndef SYMBOLS_H
#define SYMBOLS_H

// Type definitions for the symbol tables

// Symbol Types
typedef enum {
    VOID,
    INTEGER,
    BOOLEAN,
    CHARACTER,
    CLASSTYPE
} SymType;

// Symbol Kinds (storage/scope)
typedef enum {
    NONE,
    STATIC,
    FIELD,
    ARGUMENT,
    VARIABLE,
    CLASS
} SymKind;

// Symbol Table Entry structure
typedef struct {
    char* id;     // Symbol name
    SymType type; // Symbol type
    SymKind kind; // Symbol kind (storage class)
    int index;    // Index for VM memory segment
} SymTblEntry;

// Class (global) symbol table structure
typedef struct {
    char* id;                       // Class name
    SymTblEntry entries[1000];      // Array of symbol entries
    int size;                       // Number of entries
    int statics;                    // Number of static variables
    int fields;                     // Number of field variables
} ClassST;

// Subroutine (local) symbol table structure
typedef struct {
    char* id;                       // Subroutine name
    SymTblEntry entries[1000];      // Array of symbol entries
    int size;                       // Number of entries
    int args;                       // Number of argument variables
    int vars;                       // Number of local variables
    int isMethod;                   // Is this a method (1) or function (0)
    int isConstr;                   // Is this a constructor (1) or not (0)
    SymType returns;                // Return type of subroutine
} SubroutineST;

// Declare global variables
extern ClassST global;              // Global (class) symbol table
extern SubroutineST local;          // Local (subroutine) symbol table

// Function prototypes
int InitSymbolTable();
int StopSymbolTable();

void initClass(char* name);
void initSubroutine(char* name, SymType returns, int isMethod, int isConstr);

int appendToGlobal(SymTblEntry symbol);
int appendToLocal(SymTblEntry symbol);

SymTblEntry globalLookup(char* symbol);
SymTblEntry localLookup(char* symbol);

SymTblEntry Symbol(char* name, SymType type, SymKind kind);

#endif // SYMBOLS_H