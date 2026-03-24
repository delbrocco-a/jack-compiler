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
Date Work Commenced: wouldn't you like to know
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

const char* KEYWORDS[] = 
{
  "class", "constructor", "method", "function",
  "int", "boolean", "char", "void",
  "var", "static", "field",
  "let", "do", "if", "else", "while", "return",
  "true", "false", "null",
  "this"
};

const char SYMBOLS[] = 
{
  '{', '}', '(', ')', '[', ']',
  '.', ',', ';', '&', '|', '~', '<', '>',
  '=', '+', '-', '*', '/', '\0'
};

#define STRING_ID '"'

const char COMMENT_CHAR[] = 
{
  '/', '*', '\0'
};

#define NEW_LN '\n'

// Global Variables ===========================================================

FILE* fptr  = NULL;
Token t;
int ln = 1;
char current_file[MAX_FL_LEN];

// Validation Functions =======================================================

int ExtCheck(char* file_name) 
{
  char* ext = ".jack";
  int file_len = strlen(file_name);
  
  if (file_len < 5) { // Need at least x.jack
    return ERROR;
  }
  
  int index = file_len - 5; // Position of the '.'
  for (int i = 0; i < 5; ++i) {
    if (file_name[index + i] != ext[i]) {
      return ERROR;
    }
  }
  return SUCCESS;
}

void SkipWhitespace() 
{
  int c;
  while ((c = fgetc(fptr)) != EOF) {
    if (isspace(c)) {
      if (c == NEW_LN) ln++;
    } else {
      ungetc(c, fptr);
      return;
    }
  }
}

void SkipLineComment() 
{
  int c;
  while ((c = fgetc(fptr)) != EOF && c != NEW_LN) { 
    // Continue reading until end of line or EOF
  }
  if (c == NEW_LN) ln++;
}

int SkipBlockComment() 
{
  int c, prev = 0;
  while ((c = fgetc(fptr)) != EOF) {
    if (c == NEW_LN) ln++;
    if (c == '/' && prev == '*') return SUCCESS; // Comment ended properly
    prev = c;
  }
  return ERROR; // EOF in comment
}

void SkipComments() 
{
  int c;
  while(1) {
    c = fgetc(fptr);
    if (isspace(c)) {
      if (c == NEW_LN) ln++;
      continue;
    }
    if (c == '/') {
      int next = fgetc(fptr);
      if (next == '/') {
        SkipLineComment();
      } else if (next == '*') {
        if (SkipBlockComment() == ERROR) {
          // EOF in comment - will be handled in GetNextToken
          t.tp = ERR;
          t.ec = EofInCom;
          strcpy(t.lx, "End of File");
        }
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
}

int IsKeyword(char* token) 
{
  for (int i = 0; i < sizeof(KEYWORDS) / sizeof(KEYWORDS[0]); ++i) 
  {
    if (strcmp(token, KEYWORDS[i]) == 0) return SUCCESS;
  }
  return ERROR;
}

int IsSymbol(char symbol) 
{
  for (int i = 0; SYMBOLS[i] != '\0'; ++i)
  {
    if (symbol == SYMBOLS[i]) return SUCCESS;
  }
  return ERROR;
}

char stringConst[MAX_LX_LEN];

char* GetStringConst(int *errCode) 
{
  int c;
  *errCode = 0; // No error initially
  
  // First character should be "
  c = fgetc(fptr);
  if (c != STRING_ID) {
    ungetc(c, fptr);
    return FALSE;
  }
  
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
  
  // String too long
  return FALSE;
}

char integerConst[MAX_LX_LEN];

char* GetIntegerConst()
{
  int c = fgetc(fptr);
  if (!isdigit(c)) {
    ungetc(c, fptr);
    return FALSE;
  }
  
  int i = 0;
  integerConst[i++] = c;
  
  while (i < MAX_LX_LEN-1 && (c = fgetc(fptr)) != EOF && isdigit(c)) {
    integerConst[i++] = c;
  }
  
  if (c != EOF) ungetc(c, fptr);
  integerConst[i] = EOS;
  
  return integerConst;
}

char identifier[MAX_LX_LEN];

char* GetIdentifier()
{
  int c = fgetc(fptr);
  if (!(isalpha(c) || c == '_')) {
    ungetc(c, fptr);
    return FALSE;
  }
  
  int i = 0;
  identifier[i++] = c;
  
  while (i < MAX_LX_LEN-1 && (c = fgetc(fptr)) != EOF && (isalnum(c) || c == '_')) {
    identifier[i++] = c;
  }
  
  if (c != EOF) ungetc(c, fptr);
  identifier[i] = EOS;
  
  return identifier;
}

// IMPLEMENT THE FOLLOWING functions
//***********************************

// file_name is the name of the source file
// This requires opening the file and making any necessary initialisations of
// the lexer
// If an error occurs, the function should return 0
// if everything goes well the function should return 1
int InitLexer(char* file_name)
{
  if (fptr != NULL) {
    fclose(fptr);
  }
  
  fptr = fopen(file_name, "r");
  if (!fptr || ExtCheck(file_name) == ERROR) {
    return ERROR;
  }
  
  strncpy(current_file, file_name, MAX_FL_LEN-1);
  current_file[MAX_FL_LEN-1] = EOS;
  ln = 1; // Reset line counter
  
  return SUCCESS;
}

// Get the next token from the source file
Token GetNextToken()
{
  Token t;
  t.tp = ERR;
  strncpy(t.fl, current_file, MAX_FL_LEN-1);
  t.fl[MAX_FL_LEN-1] = EOS;
  
  // Process all whitespace and comments first
  while (1) {
    SkipWhitespace();
    
    // Save current position to check if we're at a comment
    long pos = ftell(fptr);
    int current_ln = ln;
    
    SkipComments();
    
    // If we didn't move or we moved because of an error in block comment
    if (ftell(fptr) == pos || (t.tp == ERR && t.ec == EofInCom)) {
      break;
    }
    
    // If we get here, we processed a comment and need to continue skipping whitespace
  }
  
  t.ln = ln; // Current line number
  
  int c = fgetc(fptr);
  if (c == EOF) {
    t.tp = EOFile;
    strcpy(t.lx, "End of File");
    return t;
  }
  
  // Check for string constant
  if (c == STRING_ID) {
    ungetc(c, fptr);
    int errCode;
    char* str = GetStringConst(&errCode);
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
  if (isdigit(c)) {
    ungetc(c, fptr);
    char* num = GetIntegerConst();
    if (num) {
      t.tp = INT;
      strncpy(t.lx, num, MAX_LX_LEN-1);
      t.lx[MAX_LX_LEN-1] = EOS;
    }
    return t;
  }
  
  // Check for identifier or keyword
  if (isalpha(c) || c == '_') {
    ungetc(c, fptr);
    char* id = GetIdentifier();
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
  if (IsSymbol(c) == SUCCESS) {
    t.tp = SYMBOL;
    t.lx[0] = c;
    t.lx[1] = EOS;
    return t;
  }
  
  // If we get here, it's an error - illegal symbol
  t.tp = ERR;
  t.ec = IllSym;
  strcpy(t.lx, "Error: illegal symbol in source file");
  
  return t;
}

// peek (look) at the next token in the source file without removing it from
// the stream
Token PeekNextToken()
{
  long pos = ftell(fptr);  // Save current file position
  int current_line = ln;   // Save current line number
  
  Token t = GetNextToken();  // Get the token
  
  fseek(fptr, pos, SEEK_SET);  // Restore file position
  ln = current_line;           // Restore line number
  
  return t;
}

// clean out at end, e.g. close files, free memory, ... etc
int StopLexer()
{
  if (fptr) {
    fclose(fptr);
    fptr = NULL;
  }
  return SUCCESS;
}

// do not remove the next line
#ifndef TEST
int main()
{
  char file_name[128];
  printf("Enter Jack file name: ");
  scanf("%s", file_name);
  
  if (InitLexer(file_name) == SUCCESS) {
    printf("File opened successfully\n");
    
    Token t;
    while ((t = GetNextToken()).tp != EOFile) {
      if (t.tp == ERR) {
        printf("Error on line %d: %s\n", t.ln, t.lx);
        break;
      }
      
      // Print token details
      printf("<%s, %d, %s, ", t.fl, t.ln, t.lx);
      
      switch (t.tp) {
        case RESWORD: printf("RESWORD"); break;
        case ID: printf("ID"); break;
        case INT: printf("INT"); break;
        case SYMBOL: printf("SYMBOL"); break;
        case STRING: printf("STRING"); break;
        default: printf("UNKNOWN"); break;
      }
      
      printf(">\n");
    }
    
    StopLexer();
  } else {
    printf("Failed to open file\n");
  }
  
  return SUCCESS;
}
#endif