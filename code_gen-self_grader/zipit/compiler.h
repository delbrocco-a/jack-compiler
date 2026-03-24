/************************************************************************
University of Leeds
School of Computing
COMP2932- Compiler Design and Construction
The Compiler Module

I confirm that the following code has been developed and written by me and it is entirely the result of my own work.
I also confirm that I have not copied any parts of this program from another person or any other source or facilitated someone to copy this program from me.
I confirm that I will not publish the program online or share it with anyone without permission of the module leader.

Student Name:
Student ID:
Email:
Date Work Commenced:
*************************************************************************/

#ifndef COMPILER_H
#define COMPILER_H
#define TEST_COMPILER

#include "parser.h"
#include <stdio.h>

// Global variables for VM file output
extern FILE* currentVMFile;
extern char currentClassName[256];

// Constants
#define ERROR 0
#define SUCCESS 1
#define EXT_LEN 5
#define EXT ".jack"

// Enum for arithmetic operations
typedef enum {
    ADD,
    SUB,
    NEG,
    EQ,
    GT,
    LT,
    AND,
    OR,
    NOT
} ArithmeticOp;

// Function prototypes
int InitCompiler();
int StopCompiler();
ParserInfo compile(char* dir_name);
ParserInfo compileFile(const char* filePath, const char* dirName);
int ExtCheck(char* file_name);
int openVMFile(const char* className, const char* dirName);
void closeVMFile();
void processClass(Token className, const char* dirName);
void extractClassName(const char* filePath, char* className);
char* strdup(const char *s);

// VM Code generation functions
void vmInit(FILE *output_file);
void vmPush(const char *segment, int index);
void vmPop(const char *segment, int index);
void vmOperator(const char *command);
void vmLabel(const char *label);
void vmGoTo(const char *label);
void vmIf(const char *label);
void vmCall(const char *name, int nArgs);
void vmFunction(const char *name, int nLocals);
void vmReturn();
void vmArith(ArithmeticOp op);

#endif // COMPILER_H