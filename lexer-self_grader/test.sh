
cp ../lexer/lexer.c .;
clear;
gcc -std=c99 lexer.h lexer.c LexerGrader.c -o lexer;
./lexer;
clear;
cp ../lexer/lexer.c .;
cc -std=c99 lexer.h lexer.c LexerGrader.c -o mylexertests;
chmod +x mylexertests;
./mylexertests;
