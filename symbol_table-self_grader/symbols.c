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

Student Name: Alexander Del Brocco
Student ID: 201 689 492
Email: sc22ajdb@Leeds.ac.uk
******************************************************************************/

#include "symbols.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// Define the global variables
ClassST global;             // Global (class) symbol table
SubroutineST local;         // Local (subroutine) symbol table

// General Methods ============================================================

int InitSymbolTable() {
  // Initialize global and local symbol tables
  global.id = NULL;
  global.size = 0;
  global.statics = 0;
  global.fields = 0;
  
  local.id = NULL;
  local.size = 0;
  local.args = 0;
  local.vars = 0;
  local.isMethod = 0;
  local.isConstr = 0;
  
  return 0;
}

char* strdup(const char *s) {
  size_t len = strlen(s) + 1;  // +1 for the null terminator
  char *new_str = malloc(len);
  
  if (new_str == NULL) {
      return NULL;  // Return NULL if memory allocation fails
  }
  
  return memcpy(new_str, s, len);  // Copy string and return pointer
}

// Global Methods =============================================================

int appendToGlobal(SymTblEntry symbol) {
  global.entries[global.size++] = symbol;
  if (symbol.kind == STATIC) ++global.statics;
  if (symbol.kind == FIELD ) ++global.fields ;
  return global.size;
}

SymTblEntry globalLookup(char* symbol) {
  // Check if symbol is NULL
  if (symbol == NULL) {
      return Symbol("nullSTE", VOID, NONE);
  }
  
  // Check if global table is properly initialized
  if (global.entries == NULL || global.size < 0) {
      return Symbol("nullSTE", VOID, NONE);
  }
  
  // Safe lookup through entries
  for (int i = 0; i < global.size; ++i) {
      // Check if current entry ID is valid before strcmp
      if (global.entries[i].id != NULL && 
          strcmp(global.entries[i].id, symbol) == 0) {
          return global.entries[i];
      }
  }

  // Return default value if not found
  return Symbol("nullSTE", VOID, NONE);
}

// Local Methods ==============================================================

int appendToLocal(SymTblEntry symbol) {
  local.entries[local.size++] = symbol;
  if (symbol.kind == ARGUMENT) ++local.args;
  if (symbol.kind == VARIABLE) ++local.vars;
  return local.size;
}

SymTblEntry localLookup(char* symbol) {
  // Check if symbol is NULL
  if (symbol == NULL) {
      return Symbol("nullSTE", VOID, NONE);
  }
  
  // Check if local table is properly initialized
  if (local.entries == NULL || local.size < 0) {
      return Symbol("nullSTE", VOID, NONE);
  }
  
  // Safe lookup through entries
  for (int i = 0; i < local.size; ++i) {
      // Check if current entry ID is valid before strcmp
      if (local.entries[i].id != NULL && 
          strcmp(local.entries[i].id, symbol) == 0) {
          return local.entries[i];
      }
  }
  
  // Return default value if not found
  return Symbol("nullSTE", VOID, NONE);
}

void initClass(char* name) {
  // Free previous class name if it exists
  if (global.id != NULL) {
    free(global.id);
  }
  
  // Allocate memory for the class name and copy it
  global.id = strdup(name);
  if (global.id == NULL) {
    fprintf(stderr, "Memory allocation failed in initClass\n");
    exit(1);
  }
  
  // Initialize counters
  global.statics = 0;
  global.fields = 0;
  global.size = 0;
  
  // Clear entries array
  memset(global.entries, 0, sizeof(global.entries));
}

void initSubroutine(char* name, SymType returns, int isMethod, int isConstr) {
  // Free previous subroutine name if it exists
  if (local.id != NULL) {
    free(local.id);
  }
  
  // Allocate memory for the subroutine name and copy it
  local.id = strdup(name);
  if (local.id == NULL) {
    fprintf(stderr, "Memory allocation failed in initSubroutine\n");
    exit(1);
  }
  
  // Initialize all members
  local.size = 0;
  local.args = 0;
  local.vars = 0;
  local.isMethod = isMethod;
  local.isConstr = isConstr;
  local.returns = returns;  // This was missing in the original
  
  // Clear entries array
  memset(local.entries, 0, sizeof(local.entries));
}

// You'll also need to update Symbol function to properly handle strings
SymTblEntry Symbol(char* name, SymType type, SymKind kind) {
  SymTblEntry ste;
  
  // Allocate memory for the symbol name and copy it
  ste.id = strdup(name);
  if (ste.id == NULL) {
    fprintf(stderr, "Memory allocation failed in Symbol\n");
    exit(1);
  }
  
  ste.index = 0;
  ste.type = type;
  ste.kind = kind;
  return ste;
}

// Don't forget to free allocated memory when done
int StopSymbolTable() {
  // Free global symbol table
  if (global.id != NULL) {
    free(global.id);
    global.id = NULL;
  }
  
  for (int i = 0; i < global.size; i++) {
    if (global.entries[i].id != NULL) {
      free(global.entries[i].id);
      global.entries[i].id = NULL;
    }
  }
  
  // Free local symbol table
  if (local.id != NULL) {
    free(local.id);
    local.id = NULL;
  }
  
  for (int i = 0; i < local.size; i++) {
    if (local.entries[i].id != NULL) {
      free(local.entries[i].id);
      local.entries[i].id = NULL;
    }
  }
  
  return 0;
}