cp ../lexer/lexer.c . ; cp ../parser/parser.c . ;
gcc lexer.h parser.h lexer.c parser.c ParserGrader.c -o parser;
./parser;
