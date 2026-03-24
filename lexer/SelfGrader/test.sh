cp ../lexer.c .; cp ../lexer.h .;
cc -std=c99 lexer.h lexer.c LexerGrader.c -o mylexertests;
./mylexertests;
