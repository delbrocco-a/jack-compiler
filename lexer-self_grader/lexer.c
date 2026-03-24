/******************************************************************************
University of Leeds
School of Computing
COMP2932- Compiler Design and Construction
Lexer Module

I confirm that the following code has been developed and written by me and it
is entirely the result of my own work.
I also confirm that I have not copied any parts of this program from another
person or any other source or facilitated someone to copy this program from me.
I confirm that I will not publish the program online or share it with anyone
without permission of the module leader.

Student Name: Alexander Del Brocco
Student ID: 201492689
Email: sc22ajdb@Leeds.ac.uk
Date Work Commenced:
******************************************************************************/


#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "lexer.h"

// YOU CAN ADD YOUR OWN FUNCTIONS, DECLARATIONS AND VARIABLES HERE

// Constants ==================================================================

#define FALSE   NULL
#define EOS  '\0'

#define ERROR   0
#define SUCCESS 1

#define MAX_FL_LEN 32
#define MAX_LX_LEN 128

#define NEW_LN '\n'
#define STRING_ID '"'
#define EXT ".jack"
#define EXT_LEN 5
#define KEYWORDS 21

const char* KEYWORD[] = {
// Valid keywords in the JACK language:

  "class", "constructor", "method", "function",
  "int", "boolean", "char", "void",
  "var", "static", "field",
  "let", "do", "if", "else", "while", "return",
  "true", "false", "null",
  "this"
};

const char SYMBOLS[] = {
// Valid symbols in the JACK language:

  '{', '}', '(', ')', '[', ']',
  '.', ',', ';', '&', '|', '~', '<', '>',
  '=', '+', '-', '*', '/', '\0'
};

const char CMMT_CHAR = '/';
const char BLCK_CHAR = '*';

// Global Variables ===========================================================

FILE* fptr = NULL;
int ln = 1;

// Validation Functions =======================================================

int ExtCheck(char* file_name) {
// SUCCESS if file type/extension is correct

  // Check the file name is long enough
  int name_len = strlen(file_name);
  if (name_len < EXT_LEN) return ERROR;

  // Get the index of where the extension should start
  int index = name_len - EXT_LEN;

  // Validate file name extension
  if (strcmp(file_name, EXT)) return SUCCESS;
  return ERROR;
}

// Skippers ===================================================================

void SkipWhitespace(int c, FILE* fptr) {
// Moves to next char that isn't a black space
// NB : Function records new lines in global

  // Loop until not whitespace
  while ((c = fgetc(fptr)) != EOF) {
    if (!isspace(c)) break;
    if (c == NEW_LN) ++ln; // NB
  }

  ungetc(c, fptr);
}

// Comment --------------------------------------------------------------------

void SkipLineComment(int c, FILE* fptr) {
// Moves to next char that isn't within line comment
// NB : Function loops UNTIL but NOT INCLUDING the new line

  while ((c = fgetc(fptr)) != EOF && c != NEW_LN);
  ungetc(c, fptr); // NB 
}

int SkipBlockComment(int c, FILE* fptr) {
// Moves to next char that isn't within block comment
// NB : Function watches for EOF within block comment

  int prev = 0;
  while ((c = fgetc(fptr)) != EOF) {
    if (c == '/' && prev == '*') return SUCCESS;
    if (c == NEW_LN) ln++;
    prev = c;
  }

  return ERROR; // NB : Comment contains EOF
}

int SkipComments(int c, FILE* fptr) {
// Moves to next char that isn't contained by some form of comment
// NB : Function ERROR exit denotes EOF in block comment

  while(1) {
    c = fgetc(fptr);
    if (isspace(c)) {
      if (c == NEW_LN) ln++;
      continue;
    }
    if (c == CMMT_CHAR) {
      int next = fgetc(fptr);
      if (next == CMMT_CHAR) {
        SkipLineComment(c, fptr);
      } else if (next == BLCK_CHAR) {
        if (SkipBlockComment(c, fptr) == ERROR) {
          // EOF in comment - will be handled in GetNextToken
          return ERROR;
        } else break;
      } else {
        ungetc(next, fptr);
        ungetc(c, fptr);
        break;
      }
    } else {
      ungetc(c, fptr);
      break;
    }
  }
  return SUCCESS;
}

// Token Validators ===========================================================

int IsKeyword(char* token) {
// Returns validity of token, as a keyword

  // If match found, return SUCCESS
  for (int i = 0; i < KEYWORDS; ++i)
    if (strcmp(token, KEYWORD[i]) == 0) 
      return SUCCESS;

  return ERROR;
}

int IsSymbol(char symbol) {
// Returns validity of token, as a symbol

  // If match found, return SUCCESS
  for (int i = 0; SYMBOLS[i] != '\0'; ++i)
    if (symbol == SYMBOLS[i]) 
      return SUCCESS;

  return ERROR;
}

/* These should really be inside their functions, however for some reason
   this causes them to segfault, unless they are global                */

char stringConst[MAX_LX_LEN];
char integerConst[MAX_LX_LEN];
char identifier[MAX_LX_LEN];

// Constant Getters ===========================================================

char* GetStringConst(int c, int *errCode) {
// Returns valid string constant, throwing a non zero error code otherwise

  *errCode = 0;
  c = fgetc(fptr);

  // Check for " or string const indicator
  if (c != STRING_ID) {
    ungetc(c, fptr);
    return FALSE;
  }
  
  // Read String, catching potential errors, such as newlines or EOFs
  for (int i = 0; i < MAX_LX_LEN-1; ++i) {
    c = fgetc(fptr);
    if (c == EOF) {
      *errCode = EofInStr;
      return FALSE;
    }
    if (c == NEW_LN) {
      ln++;
      *errCode = NewLnInStr;
      return FALSE;
    }
    if (c == STRING_ID) {
      stringConst[i] = EOS;
      return stringConst;
    }
    stringConst[i] = c;
  }

  return FALSE;
}

char* GetIntegerConst(int c) {
// Returns valid integer constant, throwing a non zero error code otherwise

  // Check character is actually a digit
  c = fgetc(fptr);
  if (!isdigit(c)) {
    ungetc(c, fptr);
    return FALSE;
  }
  
  int i = 0;
  integerConst[i++] = c;
  
  // Read integer
  while (i < MAX_LX_LEN-1 && (c = fgetc(fptr)) != EOF && isdigit(c))
    integerConst[i++] = c;
  
  // Watch for EOF
  if (c != EOF) ungetc(c, fptr);
  integerConst[i] = EOS;

  return integerConst;
}

char* GetIdentifier(int c) {
// Returns valid identifier, throwing a non zero error code otherwise

  // Check if first character is actually part of a valid identifier
  c = fgetc(fptr);
  if (!(isalpha(c) || c == '_')) {
    ungetc(c, fptr);
    return FALSE;
  }
  
  int i = 0;
  identifier[i++] = c;
  
  // Read identifier, so long as it's made up of valid characters
  while (i < MAX_LX_LEN-1 &&
        (c = fgetc(fptr)) != EOF && 
        (isalnum(c) || c == '_')
    ) identifier[i++] = c;
  
  // Watch for EOF
  if (c != EOF) ungetc(c, fptr);
  identifier[i] = EOS;
    
  return identifier;
}

// Principle (Autograder) Functions ===========================================

int InitLexer(char* file_name) {
// SUCCESS on initialisation of lexer

  // Ensure any previous file has been close
  if (fptr != NULL) fclose(fptr);
  
  // Attempt to open provided file
  fptr = fopen(file_name, "r");

  if (!fptr || ExtCheck(file_name) == ERROR) return ERROR;
  
  // Reset line marker, return on successful init
  ln = 1;
  return SUCCESS;
}

Token GetNextToken() {
// Returns next token

  Token t;
  t.tp = ERR;
  
  int cursor;

  // Process all whitespace and comments first
  while (1) {

    // Process Whitespace
    SkipWhitespace(cursor, fptr);
    
    // Save current position (this is to check if the pointer has moved)
    long pos = ftell(fptr);

    // Attempt to skip comments
    // NB : Here we catch the EOF in block comment error
    int eofincom = SkipComments(cursor, fptr);
    if (eofincom == ERROR) {
      t.tp = ERR;
      t.ln = ln;
      t.ec = EofInCom;
      strcpy(t.lx, "Error: unexpected eof in comment");  
      return t;
    }
    
    // Break if position remains static (pointer no longer moving)
    if (ftell(fptr) == pos) {
      break;
    }
  }
  
  // Record line number
  t.ln = ln;
  
  // Check EOF
  cursor = fgetc(fptr);
  if (cursor == EOF) {
    t.tp = EOFile;
    strcpy(t.lx, "End of File");
    return t;
  }
  
  int errCode;

  // Check for string constant
  if (cursor == STRING_ID) {
    ungetc(cursor, fptr);
    char* str = GetStringConst(cursor, &errCode);
    if (str) {
      t.tp = STRING;
      strncpy(t.lx, str, MAX_LX_LEN-1);
      t.lx[MAX_LX_LEN-1] = EOS;
    } else {
      t.tp = ERR;
      t.ec = errCode;
      if (errCode == EofInStr) {
        strcpy(t.lx, "Error: unexpected eof in string constant");
      } else if (errCode == NewLnInStr) {
        strcpy(t.lx, "Error: new line in string constant");
      }
    }
    return t;
  }
  
  // Check for integer constant
  if (isdigit(cursor)) {
    ungetc(cursor, fptr);
    char* num = GetIntegerConst(cursor);
    if (num) {
      t.tp = INT;
      strncpy(t.lx, num, MAX_LX_LEN-1);
      t.lx[MAX_LX_LEN-1] = EOS;
    }
    return t;
  }
  
  // Check for identifier or keyword
  if (isalpha(cursor) || cursor == '_') {
    ungetc(cursor, fptr);
    char* id = GetIdentifier(cursor);
    if (id) {
      if (IsKeyword(id) == SUCCESS) {
        t.tp = RESWORD;
      } else {
        t.tp = ID;
      }
      strncpy(t.lx, id, MAX_LX_LEN-1);
      t.lx[MAX_LX_LEN-1] = EOS;
    }
    return t;
  }
  
  // Check for symbol
  if (IsSymbol(cursor) == SUCCESS) {
    t.tp = SYMBOL;
    t.lx[0] = cursor;
    t.lx[1] = EOS;
    return t;
  }
  
  // If we get here, it's an error - illegal symbol
  t.tp = ERR;
  t.ec = IllSym;
  strcpy(t.lx, "Error: illegal symbol in source file");
  
  return t;
}

Token PeekNextToken() {
// Imaginery GetNextToken() - returns next Token, but resets file position

  // Save file positioning
  long pos = ftell(fptr);
  int current_line = ln;
  
  Token t = GetNextToken();
  
  // Return file positioning
  fseek(fptr, pos, SEEK_SET);
  ln = current_line;
  
  return t;
}

int StopLexer() {
// Gracefully shutdown lexer

  if (fptr) {
    fclose(fptr);
    fptr = NULL;
  }
  
  return SUCCESS;
}

// Place holder main function

#ifndef TEST
int main() { return SUCCESS; }
#endif