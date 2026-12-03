%%
[ \t\n]+                // Ignorar
"("                     // Open Parenthesis
")"                     // Close Parenthesis
"{"                     // Open Curly
"}"                     // Close Curly
"+"                     // Add
"*"                     // Multiplication
"="                     // Equal
\/\/.*                  // Line Comment
0[Xx][a-fA-F0-9]+       // Hex Constant
0[bB][01]+              // Binary Constant
0[oO][0-7]+             // Octal Constant
[a-zA-Z_][a-zA-Z0-9_]*  // Identifier
[0-9]+\.[0-9]+          // Real Constant
[0-9]+                  // Decimal Constant
\"[^"]*\"               // String 
\/\*([^*]|\**[^\/])*\*\/        // Block Comment
%%
