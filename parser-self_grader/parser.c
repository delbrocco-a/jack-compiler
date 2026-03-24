#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "parser.h"

Token currentToken;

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
ParserInfo parseExpressionList();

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
  
  // Check for class name identifier
  pi = expect(ID, idExpected);
  if (pi.er != none) return pi;
  
  // Check for opening brace '{'
  pi = expectSymbol('{', openBraceExpected);
  if (pi.er != none) return pi;
  
  // Parse class variable declarations (0 or more)
  while (currentToken.tp == RESWORD && 
         (strcmp(currentToken.lx, "static") == 0 || strcmp(currentToken.lx, "field") == 0)) {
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

ParserInfo parseClassVarDec() {
// Parses paticular type of class decleartions (static or field)

  ParserInfo pi;
  pi.er = none;
  
  // Check if starts with 'static' or 'field'
  if (currentToken.tp != RESWORD || 
      (strcmp(currentToken.lx, "static") != 0 && strcmp(currentToken.lx, "field") != 0)) {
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
  
  // Parse first variable name
  pi = expect(ID, idExpected);
  if (pi.er != none) return pi;
  
  // Parse additional variable names (if any)
  while (isSymbol(',')) {
    pi = advance();
    if (pi.er != none) return pi;
    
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
  
  // Check if starts with 'constructor', 'function', or 'method'
  if (currentToken.tp != RESWORD || 
      (strcmp(currentToken.lx, "constructor") != 0 && 
       strcmp(currentToken.lx, "function") != 0 && 
       strcmp(currentToken.lx, "method") != 0)) {
    pi.er = subroutineDeclarErr;
    pi.tk = currentToken;
    return pi;
  }
  
  // Advance past subroutine type
  pi = advance();
  if (pi.er != none) return pi;
  
  // Check for return type ('void' or a type)
  if (currentToken.tp == RESWORD && strcmp(currentToken.lx, "void") == 0) {
    // 'void' return type
    pi = advance();
    if (pi.er != none) return pi;
  } else {
    // Parse type
    pi = parseType();
    if (pi.er != none) return pi;
  }
  
  // Parse subroutine name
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
  
  // Esure parameter list is not empty
  if (!isSymbol(')')) {

    // Parse first parameter
    pi = parseType();
    if (pi.er != none) {
      if (isSymbol('{')) pi.er = closeParenExpected;
      return pi;
    }
    
    pi = expect(ID, idExpected);
    if (pi.er != none) return pi;
    
    // Parse parameters
    while (isSymbol(',')) {
      pi = advance();
      if (pi.er != none) return pi;
      
      // Parse parameter type
      pi = parseType();
      if (pi.er != none) return pi;
      
      // Parse parameter name
      pi = expect(ID, idExpected);
      if (pi.er != none) return pi;
    }
  }
  
  return pi;
}

ParserInfo parseSubroutineBody() {
// Parse the main body of subroutines

  ParserInfo pi;
  pi.er = none;
  
  // Check for opening brace
  pi = expectSymbol('{', openBraceExpected);
  if (pi.er != none) return pi;
  
  // Parse variable declarations (0 or more)
  while (currentToken.tp == RESWORD && strcmp(currentToken.lx, "var") == 0) {
    pi = parseVarDec();
    if (pi.er != none) return pi;
  }
  
  // Parse statements
  pi = parseStatements();
  if (pi.er != none) return pi;
  
  // Check for closing brace
  pi = expectSymbol('}', closeBraceExpected);
  if (pi.er != none) return pi;
  
  return pi;
}

ParserInfo parseVarDec() {
// ParserInfo parseVarDec() {
  ParserInfo pi;
  pi.er = none;
  
  // Check for 'var' keyword
  if (currentToken.tp != RESWORD || strcmp(currentToken.lx, "var") != 0) {
    pi.er = syntaxError;
    pi.tk = currentToken;
    return pi;
  }
  
  // Advance past 'var'
  pi = advance();
  if (pi.er != none) return pi;
  
  // Parse type
  pi = parseType();
  if (pi.er != none) return pi;
  
  // Parse first variable name
  pi = expect(ID, idExpected);
  if (pi.er != none) return pi;
  
  // Parse additional variable names (if any)
  while (isSymbol(',')) {
    pi = advance();
    if (pi.er != none) return pi;
    
    // Parse variable name
    pi = expect(ID, idExpected);
    if (pi.er != none) return pi;
  }
  
  // Check for semicolon
  pi = expectSymbol(';', semicolonExpected);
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

ParserInfo parseLet() {
// Parse let statements

  ParserInfo pi;
  pi.er = none;
  
  // Check for, and then advance, for 'let' keyword
  if (currentToken.tp != RESWORD || strcmp(currentToken.lx, "let") != 0) {
    pi.er = syntaxError;
    pi.tk = currentToken;
    return pi;
  }
  
  pi = advance();
  if (pi.er != none) return pi;
  
  // Parse variable name
  pi = expect(ID, idExpected);
  if (pi.er != none) return pi;
  
  // Check for array indexing
  if (isSymbol('[')) {
    pi = advance();
    if (pi.er != none) return pi;
    
    // Parse index expression
    pi = parseExpression();
    if (pi.er != none) return pi;
    
    // Check for closing bracket
    pi = expectSymbol(']', closeBracketExpected);
    if (pi.er != none) return pi;
  }
  
  // Check for equals sign
  pi = expectSymbol('=', equalExpected);
  if (pi.er != none) return pi;
  
  // Parse right-hand side expression
  pi = parseExpression();
  if (pi.er != none) return pi;
  
  // Check for semicolon
  if (!isSymbol(';')) {
    pi.er = semicolonExpected;
    pi.tk = currentToken;
    return pi;
  }
  
  // Advance past ';'
  pi = advance();
  if (pi.er != none) return pi;
  
  return pi;
}

ParserInfo parseIf() {
// Parse conditional statements

  ParserInfo pi;
  pi.er = none;
  
  // Check for, and advance past, 'if' keyword
  if (currentToken.tp != RESWORD || strcmp(currentToken.lx, "if") != 0) {
    pi.er = syntaxError;
    pi.tk = currentToken;
    return pi;
  }
  
  pi = advance();
  if (pi.er != none) return pi;
  
  // Check for parenthesis, expression, and close
  pi = expectSymbol('(', openParenExpected);
  if (pi.er != none) return pi;
  
  pi = parseExpression();
  if (pi.er != none) return pi;
  
  pi = expectSymbol(')', closeParenExpected);
  if (pi.er != none) return pi;
  
  // Check for statement body
  pi = expectSymbol('{', openBraceExpected);
  if (pi.er != none) return pi;
  
  pi = parseStatements();
  if (pi.er != none) return pi;
  
  pi = expectSymbol('}', closeBraceExpected);
  if (pi.er != none) return pi;
  
  // Check for optional else clause
  if (currentToken.tp == RESWORD && strcmp(currentToken.lx, "else") == 0) {
    pi = advance();
    if (pi.er != none) return pi;
    
    pi = expectSymbol('{', openBraceExpected);
    if (pi.er != none) return pi;
    
    // Parse else-body statements
    pi = parseStatements();
    if (pi.er != none) return pi;
    
    // Check for closing brace
    pi = expectSymbol('}', closeBraceExpected);
    if (pi.er != none) return pi;
  }
  
  return pi;
}

ParserInfo parseWhile() {
// Parse loop statement (while)

  ParserInfo pi;
  pi.er = none;
  
  // Check for 'while' keyword
  if (currentToken.tp != RESWORD || strcmp(currentToken.lx, "while") != 0) {
    pi.er = syntaxError;
    pi.tk = currentToken;
    return pi;
  }
  
  pi = advance();
  if (pi.er != none) return pi;
  
  // Check for opening parenthesis, expression and then close
  pi = expectSymbol('(', openParenExpected);
  if (pi.er != none) return pi;
  
  pi = parseExpression();
  if (pi.er != none) return pi;
  
  pi = expectSymbol(')', closeParenExpected);
  if (pi.er != none) return pi;
  
  // Check for body
  pi = expectSymbol('{', openBraceExpected);
  if (pi.er != none) return pi;
  
  pi = parseStatements();
  if (pi.er != none) return pi;
  
  pi = expectSymbol('}', closeBraceExpected);
  if (pi.er != none) return pi;
  
  return pi;
}

ParserInfo parseDo() {
// Parse do statement (subroutine)
  ParserInfo pi;
  pi.er = none;
  
  // Check for 'do' keyword
  if (currentToken.tp != RESWORD || strcmp(currentToken.lx, "do") != 0) {
    pi.er = syntaxError;
    pi.tk = currentToken;
    return pi;
  }
  
  pi = advance();
  if (pi.er != none) return pi;
  
  // Parse subroutine identifier
  pi = expect(ID, idExpected);
  if (pi.er != none) return pi;
  
  // Check whether it's a method
  if (isSymbol('.')) {
    pi = advance();
    if (pi.er != none) return pi;
    
    // Parse method name
    pi = expect(ID, idExpected);
    if (pi.er != none) return pi;
  }
  
  // Parse expression
  pi = expectSymbol('(', openParenExpected);
  if (pi.er != none) return pi;
  
  pi = parseExpressionList();
  if (pi.er != none) return pi;
  
  pi = expectSymbol(')', closeParenExpected);
  if (pi.er != none) return pi;
  
  // Check for semicolon
  if (!isSymbol(';')) {
    pi.er = semicolonExpected;
    pi.tk = currentToken;
    return pi;
  }
  
  pi = advance();
  if (pi.er != none) return pi;
  
  return pi;
}

ParserInfo parseReturn() {
// Parse return statement

  ParserInfo pi;
  pi.er = none;
  
  // Check for 'return' keyword
  if (currentToken.tp != RESWORD || strcmp(currentToken.lx, "return") != 0) {
    pi.er = syntaxError;
    pi.tk = currentToken;
    return pi;
  }

  pi = advance();
  if (pi.er != none) return pi;
  
  // Check if return has an expression, then parse it
  if (!isSymbol(';')) {
    pi = parseExpression();
    if (pi.er != none) {
      if (isSymbol('}')) pi.er = semicolonExpected;
      return pi;
    }
  }
  
  // Check for semicolon
  if (!isSymbol(';')) {
    pi.er = semicolonExpected;
    pi.tk = currentToken;
    return pi;
  }
  
  pi = advance();
  if (pi.er != none) return pi;
  
  return pi;
}

ParserInfo parseExpression() {
// Parse expressions

  ParserInfo pi;
  pi.er = none;
  
  // Parse first term
  pi = parseTerm();
  if (pi.er != none) return pi;
  
  // Parse subsequent operations if any
  while (isSymbol('+') || isSymbol('-') || isSymbol('*') || isSymbol('/') || 
         isSymbol('&') || isSymbol('|') || isSymbol('<') || isSymbol('>') || 
         isSymbol('=')) {
    pi = advance();
    if (pi.er != none) return pi;
    
    // Parse next term
    pi = parseTerm();
    if (pi.er != none) return pi;
  }
  
  return pi;
}

ParserInfo parseTerm() {
// Parse Term (I can't describing these)

  ParserInfo pi;
  pi.er = none;
  
  // Check token type to determine term type
  switch (currentToken.tp) {
    case INT:
      pi = advance();
      break;
      
    case STRING:
      pi = advance();
      break;
      
    case RESWORD:
      if (strcmp(currentToken.lx, "true") == 0 || 
          strcmp(currentToken.lx, "false") == 0 || 
          strcmp(currentToken.lx, "null") == 0 || 
          strcmp(currentToken.lx, "this") == 0) {
        pi = advance();
      } else {
        pi.er = syntaxError;
        pi.tk = currentToken;
      }
      break;
      
    case ID:
      {
        // Save current token for error report
        Token savedId = currentToken;
        
        pi = advance();
        if (pi.er != none) return pi;
        
        // Check next token to determine which term variant this is
        if (isSymbol('[')) {
          pi = advance();
          if (pi.er != none) return pi;
          
          // Parse index
          pi = parseExpression();
          if (pi.er != none) return pi;
          
          pi = expectSymbol(']', closeBracketExpected);
          if (pi.er != none) return pi;
          
        // Subroutine
        } else if (isSymbol('.') || isSymbol('(')) {
          // If it's a method call with a dot
          if (isSymbol('.')) {
            pi = advance();
            if (pi.er != none) return pi;
            
            // Parse method name
            pi = expect(ID, idExpected);
            if (pi.er != none) return pi;
          }
          
          // Parse expression/s
          pi = expectSymbol('(', openParenExpected);
          if (pi.er != none) return pi;
          
          pi = parseExpressionList();
          if (pi.er != none) return pi;
          
          if (!isSymbol(')')) {
            pi.er = closeParenExpected;
            pi.tk = currentToken;
            return pi;
          }
          
          pi = advance();
          if (pi.er != none) return pi;
        }
        // Otherwise, it's just a var id, which we've done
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
      
      // Unary Operator
      } else if (isSymbol('-') || isSymbol('~')) {
        pi = advance();
        if (pi.er != none) return pi;
        
        // Parse operand term
        pi = parseTerm();
        if (pi.er != none) return pi;
        
      } else {
        // Invalid symbol in term
        pi.er = syntaxError;
        pi.tk = currentToken;
      }
      break;
      
    default:
      // Invalid token type for term
      pi.er = syntaxError;
      pi.tk = currentToken;
      break;
  }
  
  return pi;
}

ParserInfo parseExpressionList() {
// Parse expression list
  ParserInfo pi;
  pi.er = none;
  
  // Check if list is not empty
  if (!isSymbol(')')) {
    // Parse first expression
    pi = parseExpression();
    if (pi.er != none) return pi;
    
    // Parse additional expressions
    while (isSymbol(',')) {
      pi = advance();
      if (pi.er != none) return pi;
      
      // Parse next expression
      pi = parseExpression();
      if (pi.er != none) return pi;
    }
  }
  
  return pi;
}

// Principle (Autograder) Functions ===========================================

int InitParser(char* file_name) {
// Initialize the lexer, and get first token

  if (InitLexer(file_name) == 0) return 0;

  // Get the first token
  currentToken = GetNextToken();
  
  return 1;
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

int StopParser() {
  return StopLexer();
}

#ifndef TEST_PARSER
int main() { return 0; }
#endif