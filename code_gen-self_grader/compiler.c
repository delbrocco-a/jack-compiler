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

#include "compiler.h"
#include "symbols.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>

// Define global variables
FILE* currentVMFile = NULL;
char currentClassName[256] = "";
FILE* vm_output = NULL;

// Open VM file for output - uses className to determine file name
int openVMFile(const char* className, const char* dirName) {
    char vmFileName[512];
    snprintf(vmFileName, sizeof(vmFileName), "%s/%s.vm", dirName, className);
    
    currentVMFile = fopen(vmFileName, "w");
    if (currentVMFile == NULL) {
        printf("Failed to create VM output file: %s\n", vmFileName);
        return 0;
    }
    
    // vmInit(currentVMFile);
    strcpy(currentClassName, className);
    return 1;
}

// Close the current VM file
void closeVMFile() {
    if (currentVMFile != NULL) {
        fclose(currentVMFile);
        currentVMFile = NULL;
    }
}

int ExtCheck(char* file_name) {
// SUCCESS if file type/extension is correct

    // Check the file name is long enough
    int name_len = strlen(file_name);
    if (name_len < EXT_LEN) return ERROR;

    // Get the index of where the extension should start
    int index = name_len - EXT_LEN;

    // Validate file name extension
    if (strcmp(file_name + index, EXT) == 0) return SUCCESS;
    return ERROR;
}

// Initialize the compiler
int InitCompiler() {
    // Initialize symbol table
    InitSymbolTable();
    
    return 1;
}

// Process class declaration and generate VM code
void processClass(Token className, const char* dirName) {
    char classNameStr[128];
    strcpy(classNameStr, className.lx);
    
    // Start class scope in symbol table
    initClass(classNameStr);
    
    // Open output VM file
    openVMFile(classNameStr, dirName);
    
    // Class-level VM code could be generated here if needed
}

void extractClassName(const char* filePath, char* className) {
    // Get just the file name part
    const char* fileName = strrchr(filePath, '/');
    if (fileName != NULL) {
        fileName++; // Skip the '/'
    } else {
        fileName = filePath;
    }
    
    // Copy up to the '.'
    strcpy(className, "");
    int i = 0;
    while (fileName[i] != '\0' && fileName[i] != '.') {
        className[i] = fileName[i];
        i++;
    }
    className[i] = '\0';
}

// Compile a .jack file
ParserInfo compileFile(const char* filePath, const char* dirName) {
    ParserInfo result;
    char className[128];
    
    // Extract class name from file path
    extractClassName(filePath, className);
    
    // Initialize the parser for this file
    if (!InitParser((char*)filePath)) {
        result.er = lexerErr;
        strcpy(result.tk.lx, "Failed to initialize parser");
        result.tk.ln = 0;
        strcpy(result.tk.fl, filePath);
        return result;
    }
    
    // Open the VM output file based on class name
    if (!openVMFile(className, dirName)) {
        result.er = syntaxError;
        strcpy(result.tk.lx, "Failed to create VM file");
        result.tk.ln = 0;
        strcpy(result.tk.fl, filePath);
        StopParser();
        return result;
    }
    
    // Run the parser - this should be extended to capture parse tree or AST
    // and then generate code from it, but for simplicity, we'll assume Parse()
    // has been modified to generate code directly
    result = Parse();
    
    return result;
}

// Compile all .jack files in a directory
ParserInfo compile(char* dir_name) {
    ParserInfo result;
    result.er = none;  // Initialize to no error
    
    DIR* dir;
    struct dirent* entry;
    char filePath[512];
    
    // Open the directory
    dir = opendir(dir_name);
    if (dir == NULL) {
        result.er = syntaxError;
        strcpy(result.tk.lx, "Cannot open directory");
        result.tk.ln = 0;
        strcpy(result.tk.fl, dir_name);
        return result;
    }
    
    // Process each .jack file in the directory
    while ((entry = readdir(dir)) != NULL) {
        // Check if this is a .jack file
        char* ext = strrchr(entry->d_name, '.');
        if (ext && strcmp(ext, ".jack") == 0) {
            // Construct the full file path
            snprintf(filePath, sizeof(filePath), "%s/%s", dir_name, entry->d_name);
            
            // Compile this file
            ParserInfo fileResult = compileFile(filePath, dir_name);
            
            // If there was an error, return it
            if (fileResult.er != none) {
                closedir(dir);
                return fileResult;
            }
        }
    }
    
    closedir(dir);
    return result;
}

// Stop the compiler and clean up
int StopCompiler() {
    // Make sure any open VM file is closed
    // Close the VM file
    closeVMFile();

    // Clean up the parser
    StopParser();
    
    // Clean up symbol table
    StopSymbolTable();
    
    return 1;
}

void vmInit(FILE *output_file) {
    vm_output = output_file;
}

void vmPush(const char *segment, int index) {
    fprintf(vm_output, "push %s %d\n", segment, index);
}

void vmPop(const char *segment, int index) {
    fprintf(vm_output, "pop %s %d\n", segment, index);
}

void vmOperator(const char *command) {
    fprintf(vm_output, "%s\n", command);
}

void vmLabel(const char *label) {
    fprintf(vm_output, "label %s\n", label);
}

void vmGoTo(const char *label) {
    fprintf(vm_output, "goto %s\n", label);
}

void vmIf(const char *label) {
    fprintf(vm_output, "if-goto %s\n", label);
}

void vmCall(const char *name, int nArgs) {
    fprintf(vm_output, "call %s %d\n", name, nArgs);
}

void vmFunction(const char *name, int nLocals) {
    fprintf(vm_output, "function %s %d\n", name, nLocals);
}

void vmReturn() {
    fprintf(vm_output, "return\n");
}

void vmArith(ArithmeticOp op) {
    switch(op) {
        case ADD: fprintf(vm_output, "add\n"); break;
        case SUB: fprintf(vm_output, "sub\n"); break;
        case NEG: fprintf(vm_output, "neg\n"); break;
        case EQ:  fprintf(vm_output, "eq\n");  break;
        case GT:  fprintf(vm_output, "gt\n");  break;
        case LT:  fprintf(vm_output, "lt\n");  break;
        case AND: fprintf(vm_output, "and\n"); break;
        case OR:  fprintf(vm_output, "or\n");  break;
        case NOT: fprintf(vm_output, "not\n"); break;
    }
}

#ifndef TEST_COMPILER
int main() {
    InitCompiler();
    ParserInfo p = compile("Pong");
    // printError(p);  // Uncomment if you have printError function
    StopCompiler();
    return 1;
}
#endif