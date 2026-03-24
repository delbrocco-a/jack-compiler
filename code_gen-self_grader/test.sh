cp ../compiler/symbols.* . ; cp ../compiler/compiler.* .;
cp ../lexer/lexer.c .; cp ../parser/parser.c .;
gcc -std=c99 lexer.h parser.h symbols.h compiler.h lexer.c parser.c symbols.c compiler.c CodeGrader.c -g -o compiler;
./compiler;
