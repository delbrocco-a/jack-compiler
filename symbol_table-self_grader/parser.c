#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "parser.h"
#include "lexer.h"
#include "../compiler/symbols.h"
#include "../compiler/compiler.h"

Token currentToken;
// Add these at the top with other global variables
char currentClass[128];
char currentSubroutine[128];
int labelCounter = 0;
extern FILE *vm_output;
int ifLabelCount = 0;
int whileLabelCount = 0;

// Add this helper function
char* generateUniqueLabel(const char* prefix) {
    static char labelBuffer[128];
    sprintf(labelBuffer, "%s_%s_%d", currentClass, prefix, labelCounter++);
    return strdup(labelBuffer);
}

ParserInfo parseClass();
ParserInfo parseClassVarDec();
ParserInfo parseType();
ParserInfo parseSubroutineDec();
ParserInfo parseParameterList();
ParserInfo parseSubroutineBody();
ParserInfo parseVarDec();
ParserInfo parseStatements();
ParserInfo parseLet();
ParserInfo parseIf();
ParserInfo parseWhile();
ParserInfo parseDo();
ParserInfo parseReturn();
ParserInfo parseExpression();
ParserInfo parseTerm();
int parseExpressionList();

// Assisting Functions ========================================================

int isSymbol(char symbol) {
// Returns whether current token is the given symbol
  return (currentToken.tp == SYMBOL && currentToken.lx[0] == symbol);
}

ParserInfo advance() {
// Moves onto next token

  ParserInfo pi;
  pi.er = none;
  
  currentToken = GetNextToken();
  
  // Checks for errors in getting next token
  if (currentToken.tp == ERR)
  {
    pi.er = lexerErr;
    pi.tk = currentToken;
  }

  return pi;
}

ParserInfo expect(TokenType expectedType, SyntaxErrors error) {
// Verification of Token Type, used to chain together rules
// NB : This function reads and removes from Token stream

  ParserInfo pi;
  pi.er = none;
  
  // Verify that type is expected
  if (currentToken.tp != expectedType) {
    pi.er = error;
    pi.tk = currentToken;
    return pi;
  }
  
  // Save token in case of error
  Token saved = currentToken;
  
  pi = advance(); // NB
  
  // Return (advance()) incorrect use of token
  if (pi.er != none) {
    return pi;
  }
  
  pi.tk = saved;
  return pi;
}

ParserInfo expectSymbol(char symbol, SyntaxErrors error) {
// Verification of Symbol, used when statement constructed with symbols
// NB : This function reads and removes from Token stream

  ParserInfo pi;
  pi.er = none;
  
  // Verifies that symbol is expected
  if (!isSymbol(symbol)) {
    pi.er = error;
    pi.tk = currentToken;
    return pi;
  }
  
  // Save token in case of error
  Token saved = currentToken;
  
  pi = advance(); // NB
  
  // Return (advance()) incorrect use of token
  if (pi.er != none) {
    return pi;
  }
  
  pi.tk = saved;
  return pi;
}

// Parse Case Functions =======================================================

ParserInfo parseClass() {
// Parses Class declarations

  ParserInfo pi;
  pi.er = none;
  
  // Check for, and then consume, keyword
  if (currentToken.tp != RESWORD || strcmp(currentToken.lx, "class") != 0) {
    pi.er = classExpected;
    pi.tk = currentToken;
    return pi;
  }

  pi = advance();
  if (pi.er != none) return pi;
  
  InitSymbolTable();
  initClass(currentToken.lx);
  strcpy(currentClass, currentToken.lx);
  appendToGlobal(Symbol(currentToken.lx, CLASSTYPE, CLASS));

  // Check for class name identifier
  pi = expect(ID, idExpected);
  if (pi.er != none) return pi;
  
  // Check for opening brace '{'
  pi = expectSymbol('{', openBraceExpected);
  if (pi.er != none) return pi;
  
  // Parse class variable declarations (0 or more)
  while (currentToken.tp == RESWORD && 
         (strcmp(currentToken.lx, "static") == 0 ||
          strcmp(currentToken.lx, "field") == 0)) {
    pi = parseClassVarDec();
    if (pi.er != none) return pi;
  }
  // Parse subroutine declarations (0 or more)
  while (currentToken.tp == RESWORD && 
         (strcmp(currentToken.lx, "constructor") == 0 || 
          strcmp(currentToken.lx, "function") == 0 || 
          strcmp(currentToken.lx, "method") == 0)) {
    pi = parseSubroutineDec();
    if (pi.er != none) return pi;
  }
  // Check for closing brace '}'
  pi = expectSymbol('}', closeBraceExpected);
  if (pi.er != none) return pi;
  
  // Check for end of file
  if (currentToken.tp != EOFile) {
    pi.er = syntaxError;
    pi.tk = currentToken;
    return pi;
  }
  
  // Successfully parsed class
  pi.er = none;
  return pi;
}

SymType switchType(char* type) {
  if (strcmp(type, "int") == 0)     return INTEGER;
  if (strcmp(type, "char") == 0)    return CHARACTER;
  if (strcmp(type, "boolean") == 0) return BOOLEAN;
  return VOID;
}

// Fix for switchKind function
SymKind switchKind(char* kind) {
  if (strcmp(kind, "static") == 0) return STATIC;
  if (strcmp(kind, "field") == 0)  return FIELD;
  return NONE;
}

// Fix for isMethod function
int isMethod(char* subtype) {
  if (strcmp(subtype, "method") == 0) return 1;
  return 0;
}

// Fix for isConstr function
int isConstr(char* subtype) {
  if (strcmp(subtype, "constructor") == 0) return 1;
  return 0;
}

// Fix for symbol lookup and usage pattern
// Add this helper function to safely check symbol entries
int isValidSymbol(SymTblEntry entry) {
  return (entry.id != NULL && strcmp(entry.id, "nullSTE") != 0);
}

// Example of fixed variable lookup and usage:
SymTblEntry lookupSymbol(char* name) {
  SymTblEntry entry = localLookup(name);
  if (!isValidSymbol(entry)) {
    entry = globalLookup(name);
  }
  return entry;
}

ParserInfo parseClassVarDec() {
// Parses paticular type of class decleartions (static or field)

  ParserInfo pi;
  pi.er = none;
  SymType type;
  SymKind kind;

  kind = switchKind(currentToken.lx);
  
  // Check if starts with 'static' or 'field'
  if (currentToken.tp != RESWORD || (kind != FIELD && kind != STATIC)) {
    pi.er = classVarErr;
    pi.tk = currentToken;
    return pi;
  }
  
  // Advance past 'static' or 'field'
  pi = advance();
  if (pi.er != none) return pi;
  
  // Parse type
  pi = parseType();
  if (pi.er != none) return pi;

  type = switchType(currentToken.lx);
  appendToGlobal(Symbol(currentToken.lx, type, kind));
  
  // Parse first variable name
  pi = expect(ID, idExpected);
  if (pi.er != none) return pi;
  
  // Parse additional variable names (if any)
  while (isSymbol(',')) {
    pi = advance();
    if (pi.er != none) return pi;
    
    appendToGlobal(Symbol(currentToken.lx, type, kind));

    // Parse variable name
    pi = expect(ID, idExpected);
    if (pi.er != none) return pi;
  }
  
  // Check for semicolon
  pi = expectSymbol(';', semicolonExpected);
  if (pi.er != none) return pi;
  
  return pi;
}

ParserInfo parseType() {
// Parse variable/object type

  ParserInfo pi;
  pi.er = none;
  
  // Parse depending on type
  if (currentToken.tp == RESWORD && 
      (strcmp(currentToken.lx, "int") == 0 || 
       strcmp(currentToken.lx, "char") == 0 || 
       strcmp(currentToken.lx, "boolean") == 0)) {
    // Valid primitive type
    pi = advance();
    if (pi.er != none) return pi;
  } else if (currentToken.tp == ID) {
    // Class type (identifier)
    pi = advance();
    if (pi.er != none) return pi;
  } else {
    pi.er = illegalType;
    pi.tk = currentToken;
    return pi;
  }
  
  return pi;
}

ParserInfo parseSubroutineDec() {
// Parse declaration of subroutine

  ParserInfo pi;
  pi.er = none;
  char subType[20];
  char type[20];
  int isMethod = 0;
  int isConstr = 0;
  
  // Store subroutine type
  strcpy(subType, currentToken.lx);
  isMethod = strcmp(subType, "method") == 0;
  isConstr = strcmp(subType, "constructor") == 0;

  pi = advance();
  if (pi.er != none) return pi;
  
  // Skip return type parsing, same as before
  if (currentToken.tp == RESWORD && strcmp(currentToken.lx, "void") == 0) {
      pi = advance();
  } else {
      strcpy(type, currentToken.lx);
      pi = parseType();
  }
  if (pi.er != none) return pi;
  
  // Store subroutine name for VM generation
  strcpy(currentSubroutine, currentToken.lx);
  
  // Initialize local symbol table
  initSubroutine(currentToken.lx, switchType(type), isMethod, isConstr);
  
  // Get subroutine name
  pi = expect(ID, idExpected);
  if (pi.er != none) return pi;
  
  // Check for opening parenthesis
  pi = expectSymbol('(', openParenExpected);
  if (pi.er != none) return pi;
  
  // Parse parameter list
  pi = parseParameterList();
  if (pi.er != none) return pi;
  
  // Check for closing parenthesis
  if (!isSymbol(')')) {
    pi.er = closeParenExpected;
    pi.tk = currentToken;
    return pi;
  }
  
  pi = advance();
  if (pi.er != none) return pi;
  
  // Parse subroutine body
  pi = parseSubroutineBody();
  if (pi.er != none) return pi;
  
  return pi;
}

ParserInfo parseParameterList() {
// Parse parameter list, found in decleration of use of functions

  ParserInfo pi;
  pi.er = none;
  SymType type;
  
  // Esure parameter list is not empty
  if (!isSymbol(')')) {

    // Parse first parameter
    pi = parseType();
    if (pi.er != none) {
      if (isSymbol('{')) pi.er = closeParenExpected;
      return pi;
    }

    type = switchType(currentToken.lx);
    appendToLocal(Symbol(currentToken.lx, type, ARGUMENT));

    pi = expect(ID, idExpected);
    if (pi.er != none) return pi;
    
    // Parse parameters
    while (isSymbol(',')) {
      pi = advance();
      if (pi.er != none) return pi;
      
      type = switchType(currentToken.lx);

      // Parse parameter type
      pi = parseType();
      if (pi.er != none) return pi;

      appendToLocal(Symbol(currentToken.lx, type, ARGUMENT));

      // Parse parameter name
      pi = expect(ID, idExpected);
      if (pi.er != none) return pi;
    }
  }
  
  return pi;
}

// Modify parseSubroutineBody to generate function VM code
ParserInfo parseSubroutineBody() {
    ParserInfo pi;
    pi.er = none;
    int nLocals = 0;
    
    pi = expectSymbol('{', openBraceExpected);
    if (pi.er != none) return pi;
    
    // Count local variables
    while (currentToken.tp == RESWORD && strcmp(currentToken.lx, "var") == 0) {
        pi = parseVarDec();
        if (pi.er != none) return pi;
        nLocals++;
    }
    
    // Generate function declaration
    char functionName[256];
    sprintf(functionName, "%s.%s", currentClass, currentSubroutine);
    vmFunction(functionName, nLocals);
    
    // If method, set up this pointer
    if (local.isMethod) {
        vmPush("argument", 0);
        vmPop("pointer", 0);
    }
    
    // If constructor, allocate memory for object
    if (local.isConstr) {
        vmPush("constant", global.fields);
        vmCall("Memory.alloc", 1);
        vmPop("pointer", 0);
    }
    
    // Parse statements
    pi = parseStatements();
    if (pi.er != none) return pi;
    
    pi = expectSymbol('}', closeBraceExpected);
    if (pi.er != none) return pi;
    
    return pi;
}

// Parse statements: statement*
ParserInfo parseStatements() {
  ParserInfo pi;
  pi.er = none;
  
  // Parse statements until closing brace or error
  while (currentToken.tp == RESWORD) {
    if (strcmp(currentToken.lx, "let") == 0) {
      pi = parseLet();
    } else if (strcmp(currentToken.lx, "if") == 0) {
      pi = parseIf();
    } else if (strcmp(currentToken.lx, "while") == 0) {
      pi = parseWhile();
    } else if (strcmp(currentToken.lx, "do") == 0) {
      pi = parseDo();
    } else if (strcmp(currentToken.lx, "return") == 0) {
      pi = parseReturn();
    } else {
      // Not a statement keyword
      break;
    }
    
    if (pi.er != none) return pi;
  }
  
  return pi;
}

ParserInfo parseVarDec() {
  // ParserInfo parseVarDec() {
  
    ParserInfo pi;
    pi.er = none;
    SymType type;
  
    // Check for 'var' keyword
    if (currentToken.tp != RESWORD || strcmp(currentToken.lx, "var") != 0) {
      pi.er = syntaxError; 
      pi.tk = currentToken;
      return pi; 
    }

    // Advance past 'var' 
    pi = advance();
    if (pi.er != none) return pi;  

    type = switchType(currentToken.lx);

    // Parse type
    pi = parseType();
    if (pi.er != none) return pi;  
  
    // Parse first variable name
    appendToLocal(Symbol(currentToken.lx, type, VARIABLE)); 

    pi = expect(ID, idExpected);
    if (pi.er != none) return pi;
  
    // Parse additional variable names (if any)
    while (isSymbol(',')) {
      pi = advance();
      if (pi.er != none) return pi;

      appendToLocal(Symbol(currentToken.lx, type, VARIABLE));

      // Parse variable name
      pi = expect(ID, idExpected);
      if (pi.er != none) return pi;
    }
  
    // Check for semicolon
    pi = expectSymbol(';', semicolonExpected);
    if (pi.er != none) return pi;
  
    return pi;
  
  }
  

// Modify parseLet for VM code generation
ParserInfo parseLet() {
  ParserInfo pi;
  pi.er = none;
  int isArray = 0;
  SymTblEntry entry;
  
  // Parse "let" keyword
  pi = advance();
  if (pi.er != none) return pi;
  
  char varName[128];
  strcpy(varName, currentToken.lx);
  entry = lookupSymbol(varName);
  
  // Verify that the symbol exists
  if (!isValidSymbol(entry)) {
    printf("%s \n", currentToken.lx);
    printf("%s\n", entry.id);
    pi.er = syntaxError;
    pi.tk = currentToken;
    return pi;
  }

  // Parse variable name
  pi = expect(ID, idExpected);
  if (pi.er != none) return pi;

  // Check for array indexing
  if (isSymbol('[')) {
      isArray = 1;
      pi = advance();
      if (pi.er != none) return pi;
      
      // Push base address of array
      if (entry.kind == STATIC) vmPush("static", entry.index);
      else if (entry.kind == FIELD) vmPush("this", entry.index);
      else if (entry.kind == ARGUMENT) vmPush("argument", entry.index);
      else if (entry.kind == VARIABLE) vmPush("local", entry.index);
      
      // Parse index expression
      pi = parseExpression();
      if (pi.er != none) return pi;
      
      // Add base + index
      vmArith(ADD);
      
      pi = expectSymbol(']', closeBracketExpected);
      if (pi.er != none) return pi;
  }
  
  // Check for equals sign
  pi = expectSymbol('=', equalExpected);
  if (pi.er != none) return pi;
  
  // Parse expression on right side
  pi = parseExpression();
  if (pi.er != none) return pi;
  
  // If array, store value to calculated address
  if (isArray) {
      vmPop("temp", 0);  // Save value temporarily
      vmPop("pointer", 1); // Set THAT to point to array element
      vmPush("temp", 0);   // Restore value
      vmPop("that", 0);    // Store value in array element
  } else {
      // Store value in variable
      if (entry.kind == STATIC) vmPop("static", entry.index);
      else if (entry.kind == FIELD) vmPop("this", entry.index);
      else if (entry.kind == ARGUMENT) vmPop("argument", entry.index);
      else if (entry.kind == VARIABLE) vmPop("local", entry.index);
  }
  
  // Check for semicolon
  pi = expectSymbol(';', semicolonExpected);
  if (pi.er != none) return pi;
  
  return pi;
}

// Modify parseIf for VM code generation
ParserInfo parseIf() {
  ParserInfo pi;
  pi.er = none;
  char elseLabel[128], endLabel[128];
  int thisIf = ifLabelCount++;
  
  sprintf(elseLabel, "IF_ELSE_%d", thisIf);
  sprintf(endLabel, "IF_END_%d", thisIf);
  
  // Parse "if" keyword
  pi = advance();
  if (pi.er != none) return pi;
  
  // Parse condition
  pi = expectSymbol('(', openParenExpected);
  if (pi.er != none) return pi;
  
  pi = parseExpression();
  if (pi.er != none) return pi;
  
  pi = expectSymbol(')', closeParenExpected);
  if (pi.er != none) return pi;
  
  // Negate condition to jump to else part
  vmArith(NOT);
  vmIf(elseLabel);
  
  // Parse if body
  pi = expectSymbol('{', openBraceExpected);
  if (pi.er != none) return pi;
  
  pi = parseStatements();
  if (pi.er != none) return pi;
  
  pi = expectSymbol('}', closeBraceExpected);
  if (pi.er != none) return pi;
  
  // Jump over else part
  vmGoTo(endLabel);
  vmLabel(elseLabel);
  
  // Optional else part
  if (currentToken.tp == RESWORD && strcmp(currentToken.lx, "else") == 0) {
      pi = advance();
      if (pi.er != none) return pi;
      
      pi = expectSymbol('{', openBraceExpected);
      if (pi.er != none) return pi;
      
      pi = parseStatements();
      if (pi.er != none) return pi;
      
      pi = expectSymbol('}', closeBraceExpected);
      if (pi.er != none) return pi;
  }
  
  vmLabel(endLabel);
  return pi;
}

// Modify parseWhile for VM code generation
ParserInfo parseWhile() {
  ParserInfo pi;
  pi.er = none;
  char condLabel[128], endLabel[128];
  int thisWhile = whileLabelCount++;
  
  sprintf(condLabel, "WHILE_COND_%d", thisWhile);
  sprintf(endLabel, "WHILE_END_%d", thisWhile);
  
  // Label for loop condition
  vmLabel(condLabel);
  
  // Parse "while" keyword
  pi = advance();
  if (pi.er != none) return pi;
  
  // Parse condition
  pi = expectSymbol('(', openParenExpected);
  if (pi.er != none) return pi;
  
  pi = parseExpression();
  if (pi.er != none) return pi;
  
  pi = expectSymbol(')', closeParenExpected);
  if (pi.er != none) return pi;
  
  // Negate condition to exit loop
  vmArith(NOT);
  vmIf(endLabel);
  
  // Parse loop body
  pi = expectSymbol('{', openBraceExpected);
  if (pi.er != none) return pi;
  
  pi = parseStatements();
  if (pi.er != none) return pi;
  
  pi = expectSymbol('}', closeBraceExpected);
  if (pi.er != none) return pi;
  
  // Jump back to condition
  vmGoTo(condLabel);
  vmLabel(endLabel);
  
  return pi;
}

// Modify parseDo for VM code generation
ParserInfo parseDo() {
  ParserInfo pi;
  pi.er = none;
  char fullName[256];
  int nArgs = 0;
  int isMethod = 0;
  
  // Parse "do" keyword
  pi = advance();
  if (pi.er != none) return pi;
  
  // Parse subroutine call
  // First part could be class name or variable name
  pi = expect(ID, idExpected);
  if (pi.er != none) return pi;
  
  strcpy(fullName, currentToken.lx);
  
  // Check for method call
  if (isSymbol('.')) {
      pi = advance();
      if (pi.er != none) return pi;
      
      SymTblEntry entry = lookupSymbol(currentToken.lx);

      // Get the method name
      pi = expect(ID, idExpected);
      if (pi.er != none) return pi;
      
      // Check if calling method on object variable
      if (isValidSymbol(entry)) {
        // Safe to access entry.kind, entry.index, etc.
        if (entry.kind == STATIC) vmPush("static", entry.index);
        else if (entry.kind == FIELD) vmPush("this", entry.index);
        else if (entry.kind == ARGUMENT) vmPush("argument", entry.index);
        else if (entry.kind == VARIABLE) vmPush("local", entry.index);
      }
      
      if (strcmp(entry.id, "nullSTE")) {
          // It's a method call on an object
          isMethod = 1;
          
          // Push object reference as first argument
          if (entry.kind == STATIC) vmPush("static", entry.index);
          else if (entry.kind == FIELD) vmPush("this", entry.index);
          else if (entry.kind == ARGUMENT) vmPush("argument", entry.index);
          else if (entry.kind == VARIABLE) vmPush("local", entry.index);
          
          // Build function name using object's class type
          char methodName[128];
          strcpy(methodName, currentToken.lx);
          sprintf(fullName, "%s.%s", entry.type, methodName); 
      } else {
          // Function call on a class
          char methodName[128];
          strcpy(methodName, currentToken.lx);
          sprintf(fullName, "%s.%s", fullName, methodName);
      }
  } else {
      // Method call on this object
      isMethod = 1;
      vmPush("pointer", 0); // push this
      sprintf(fullName, "%s.%s", currentClass, fullName);
  }
  
  // Parse argument list
  pi = expectSymbol('(', openParenExpected);
  if (pi.er != none) return pi;
  
  // Count expressions in arg list
  nArgs = parseExpressionList();
  if (isMethod) nArgs++; // Add 'this' as implicit argument
  
  pi = expectSymbol(')', closeParenExpected);
  if (pi.er != none) return pi;
  
  // Generate call
  vmCall(fullName, nArgs);
  
  // Pop and discard return value
  vmPop("temp", 0);
  
  // Check for semicolon
  pi = expectSymbol(';', semicolonExpected);
  if (pi.er != none) return pi;
  
  return pi;
}

// Modify parseReturn for VM code generation
ParserInfo parseReturn() {
  ParserInfo pi;
  pi.er = none;
  
  // Parse "return" keyword
  pi = advance();
  if (pi.er != none) return pi;
  
  // Check if return has an expression
  if (!isSymbol(';')) {
      pi = parseExpression();
      if (pi.er != none) return pi;
  } else {
      // Void return - push 0
      vmPush("constant", 0);
  }
  
  // Generate return instruction
  vmReturn();
  
  // Check for semicolon
  pi = expectSymbol(';', semicolonExpected);
  if (pi.er != none) return pi;
  
  return pi;
}

// Add implementation of parseExpressionList that returns count
int parseExpressionList() {
  ParserInfo pi;
  int count = 0;
  
  // Check if list is not empty
  if (!isSymbol(')')) {
      // Parse first expression
      pi = parseExpression();
      count = 1;
      
      // Parse additional expressions
      while (isSymbol(',')) {
          pi = advance();
          
          // Parse next expression
          pi = parseExpression();
          count++;
      }
  }
  
  return count;
}

// Modify parseExpression for VM code generation
ParserInfo parseExpression() {
  ParserInfo pi;
  pi.er = none;
  char op;
  
  // Parse first term
  pi = parseTerm();
  if (pi.er != none) return pi;
  
  // Parse subsequent operations if any
  while (isSymbol('+') || isSymbol('-') || isSymbol('*') || isSymbol('/') || 
         isSymbol('&') || isSymbol('|') || isSymbol('<') || isSymbol('>') || 
         isSymbol('=')) {
      
      // Save operator
      op = currentToken.lx[0];
      
      pi = advance();
      if (pi.er != none) return pi;
      
      // Parse next term
      pi = parseTerm();
      if (pi.er != none) return pi;
      
      // Generate VM code for operation
      switch (op) {
          case '+': vmArith(ADD); break;
          case '-': vmArith(SUB); break;
          case '*': vmCall("Math.multiply", 2); break;
          case '/': vmCall("Math.divide", 2); break;
          case '&': vmArith(AND); break;
          case '|': vmArith(OR); break;
          case '<': vmArith(LT); break;
          case '>': vmArith(GT); break;
          case '=': vmArith(EQ); break;
      }
  }
  
  return pi;
}

// Modify parseTerm for VM code generation
ParserInfo parseTerm() {
  ParserInfo pi;
  pi.er = none;
  
  // Check token type to determine term type
  switch (currentToken.tp) {
    case ID:
          {
              // Save variable name
              char varName[128];
              strcpy(varName, currentToken.lx);
              
              pi = advance();
              if (pi.er != none) return pi;
              
              // Array indexing
              if (isSymbol('[')) {
                  // Push array base address
                  SymTblEntry entry = lookupSymbol(varName);
                  if (isValidSymbol(entry)) {
                    // Safe to access entry.kind, entry.index, etc.
                    if (entry.kind == STATIC) vmPush("static", entry.index);
                    else if (entry.kind == FIELD) vmPush("this", entry.index);
                    else if (entry.kind == ARGUMENT) vmPush("argument", entry.index);
                    else if (entry.kind == VARIABLE) vmPush("local", entry.index);
                  }
                  
                  if (entry.kind == STATIC) vmPush("static", entry.index);
                  else if (entry.kind == FIELD) vmPush("this", entry.index);
                  else if (entry.kind == ARGUMENT) vmPush("argument", entry.index);
                  else if (entry.kind == VARIABLE) vmPush("local", entry.index);
                  
                  pi = advance();
                  if (pi.er != none) return pi;
                  
                  // Parse index expression
                  pi = parseExpression();
                  if (pi.er != none) return pi;
                  
                  // Add base + index
                  vmArith(ADD);
                  
                  // Get the value at array[index]
                  vmPop("pointer", 1);
                  vmPush("that", 0);
                  
                  pi = expectSymbol(']', closeBracketExpected);
                  if (pi.er != none) return pi;
              }
              // Method or function call
              else if (isSymbol('.') || isSymbol('(')) {
                  char fullName[256];
                  int nArgs = 0;
                  int isMethod = 0;
                  
                  strcpy(fullName, varName);
                  
                  // Method call with dot notation
                  if (isSymbol('.')) {
                      pi = advance();
                      if (pi.er != none) return pi;
                      
                      SymTblEntry entry = lookupSymbol(currentToken.lx);

                      // Get method name
                      pi = expect(ID, idExpected);
                      if (pi.er != none) return pi;
                      
                      // Check if it's a method call on an object
                      if (strcmp(entry.id, "nullSTE")) entry = globalLookup(varName);
                      
                      if (strcmp(entry.id, "nullSTE")) {
                          // It's a method call on an object
                          isMethod = 1;
                          
                          // Push object reference as first argument
                          if (entry.kind == STATIC) vmPush("static", entry.index);
                          else if (entry.kind == FIELD) vmPush("this", entry.index);
                          else if (entry.kind == ARGUMENT) vmPush("argument", entry.index);
                          else if (entry.kind == VARIABLE) vmPush("local", entry.index);
                          
                          // Build function name using object's class type
                          char methodName[128];
                          strcpy(methodName, currentToken.lx);
                          sprintf(fullName, "%s.%s", entry.type, methodName);
                      } else {
                          // Function call on a class
                          char funcName[128];
                          strcpy(funcName, currentToken.lx);
                          sprintf(fullName, "%s.%s", varName, funcName);
                      }
                  } else {
                      // Method call on this object
                      isMethod = 1;
                      vmPush("pointer", 0); // push this
                      sprintf(fullName, "%s.%s", currentClass, varName);
                  }
                  
                  // Parse argument list
                  pi = expectSymbol('(', openParenExpected);
                  if (pi.er != none) return pi;
                  
                  // Count expressions in arg list
                  nArgs = parseExpressionList();
                  if (isMethod) nArgs++; // Add 'this' as implicit argument
                  
                  pi = expectSymbol(')', closeParenExpected);
                  if (pi.er != none) return pi;
                  
                  // Generate call
                  vmCall(fullName, nArgs);
              }
              // Simple variable
              else {
                  // Look up variable and push its value
                  SymTblEntry entry = localLookup(varName);
                  if (strcmp(entry.id, "nullSTE")) entry = globalLookup(varName);
                  
                  if (entry.kind == STATIC) vmPush("static", entry.index);
                  else if (entry.kind == FIELD) vmPush("this", entry.index);
                  else if (entry.kind == ARGUMENT) vmPush("argument", entry.index);
                  else if (entry.kind == VARIABLE) vmPush("local", entry.index);
              }
          }
          break;
      case INT:
          // Push constant
          vmPush("constant", atoi(currentToken.lx));
          pi = advance();
          break;
          
      case STRING:
          {
              // Create new string object
              int length = strlen(currentToken.lx) - 2; // Remove quotes
              vmPush("constant", length);
              vmCall("String.new", 1);
              
              // Append each character
              for (int i = 1; i < strlen(currentToken.lx) - 1; i++) {
                  vmPush("constant", currentToken.lx[i]);
                  vmCall("String.appendChar", 2);
              }
              pi = advance();
          }
          break;
          
      case RESWORD:
          if (strcmp(currentToken.lx, "true") == 0) {
              vmPush("constant", 0);
              vmArith(NOT); // -1 represents true
              pi = advance();
          } 
          else if (strcmp(currentToken.lx, "false") == 0 || 
                   strcmp(currentToken.lx, "null") == 0) {
              vmPush("constant", 0);
              pi = advance();
          } 
          else if (strcmp(currentToken.lx, "this") == 0) {
              vmPush("pointer", 0);
              pi = advance();
          } 
          else {
              pi.er = syntaxError;
              pi.tk = currentToken;
          }
          break;
      case SYMBOL:
          if (isSymbol('(')) {
              pi = advance();
              if (pi.er != none) return pi;
              
              // Parse expression
              pi = parseExpression();
              if (pi.er != none) return pi;
              
              pi = expectSymbol(')', closeParenExpected);
              if (pi.er != none) return pi;
          }
          // Unary operator
          else if (isSymbol('-') || isSymbol('~')) {
              char op = currentToken.lx[0];
              
              pi = advance();
              if (pi.er != none) return pi;
              
              // Parse operand
              pi = parseTerm();
              if (pi.er != none) return pi;
              
              // Apply unary operator
              if (op == '-') vmArith(NEG);
              else if (op == '~') vmArith(NOT);
          } else {
              pi.er = syntaxError;
              pi.tk = currentToken;
          }
          break;
          
      default:
          pi.er = syntaxError;
          pi.tk = currentToken;
          break;
  }
  
  return pi;
}

// Principle (Autograder) Functions ===========================================

int InitParser(char* file_name) {
  // Initialize the lexer, and get first token
  if (InitLexer(file_name) == 0) return 0;
  
  // Extract class name for VM file
  char className[128];
  char* lastSlash = strrchr(file_name, '/');
  char* baseName = lastSlash ? lastSlash + 1 : file_name;
  char* dot = strrchr(baseName, '.');
  
  int nameLen = dot ? (dot - baseName) : strlen(baseName);
  strncpy(className, baseName, nameLen);
  className[nameLen] = '\0';
  
  // Open VM file for output
  char vmFileName[256];
  sprintf(vmFileName, "%s.vm", className);
  vm_output = fopen(vmFileName, "w");
  
  if (!vm_output) return 0;
  
  // Get the first token
  currentToken = GetNextToken();
  
  return 1;
}

// Add to StopParser
int StopParser() {
  if (vm_output) {
      fclose(vm_output);
  }
  return StopLexer();
}

ParserInfo Parse() {
// Parse (essentially main) fuction
  ParserInfo pi;

  // Check for lexical error before starting to parse
  if (currentToken.tp == ERR) {
    pi.er = lexerErr;
    pi.tk = currentToken;
    return pi;
  }
  
  return parseClass();
}

#ifndef TEST_PARSER
// int main() { return 0; }
#endif