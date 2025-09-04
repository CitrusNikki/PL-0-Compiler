#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>

#define MAX_ID_LEN 100
#define MAX_DIG_LEN 5
#define MAX_SIZE 500

// Token types
typedef enum {
    modsym = 1 // Modulus: pop two values from the stack, divide second by first and push the remainder
    , identsym, numbersym, plussym, minussym,
    multsym, slashsym, fisym, eqsym, neqsym, lessym, leqsym,
    gtrsym, geqsym, lparentsym, rparentsym, commasym, semicolonsym,
    periodsym, becomessym, beginsym, endsym, ifsym, thensym,
    whilesym, dosym, callsym, constsym, varsym, procsym, writesym,
    readsym, elsesym, invalid_symbol
} token_type;

// Token structure
typedef struct {
    token_type type;
    char lexeme[MAX_ID_LEN + 1];
    int strOrNum; // 0-str 1-num 3-symbol
} token;
token tokenArr[MAX_SIZE];

// Symbol table struct
typedef struct {
    int kind; //conts = 1, var = 2, proc = 3
    char name[12]; //name up to 11 chars
    int val; // number
    int level; // L level
    int addr; // M address
    int mark; // initialized to 0 and set to 1 if the variable becomes unavailable
} symbol;
symbol symbolTable[MAX_SIZE];

// Instructions
typedef struct {
    int op;
    int l;
    int m;
} instruction;
instruction code[MAX_SIZE];

//global variables
int token_count = 0;
int symbol_count = 0;
int code_index = 0;
int current_level = 0;
int current_token_index = 0;

FILE * fileOutput;

// Reserved words
const char *resWords[] = {
    "begin", "end", "if", "then", "while", "do", "call", "const", "var", "procedure", "write", "read", "else", "fi"
};
token_type reserved_tokens[] = {
    beginsym, endsym, ifsym, thensym, whilesym, dosym, callsym, constsym, varsym, procsym, writesym, readsym, elsesym,
    fisym
};


void scan(FILE *file);

void printFile(FILE *file);

void saveToken(token_type type, const char *lexeme, int strOrNum);

int reserved(const char *lexeme, token_type *type);

int symbolcheck(char *n);

void constDeclaration();

int varsDeclaration();

void procDeclaration();

void saveSymbol(int kind, char *name, int value, int level, int address);

void expression();

void term();

void factor();

void condition();

void emit();

void block();

void program();

void statement();

void assemblyPrint();

void get_next_token();
void tablePrint();
void filePrint();

void error(const char *message);


int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Usage: %s <source file>\n", argv[0]);
        return 1;
    }


    fileOutput = fopen("elf.txt", "w");
    if (!fileOutput) {
        printf("Error opening output file.\n");
        return 1;
    }

    FILE *file = fopen(argv[1], "r");
    if (!file) {
        printf("Error opening input file.\n");
        return 1;
    }

    // printFile(file);
    scan(file);
    fclose(file);

    // Check for other errors
    for (int i = 0; i < token_count; i++)
    {
        if(tokenArr[i].type == invalid_symbol)
        {
            error("invalid symbol");
        }
        if(strlen(tokenArr[i].lexeme) > 11 && (tokenArr[i].strOrNum) == 0) //checks if ident len is too long
        {
            error("ident is too long");
        }
        if(strlen(tokenArr[i].lexeme) > 5 && (tokenArr[i].strOrNum) == 1) //checks of number len is too long
        {
            error("number is too long");
        }
    }


    // Run text files
    program();


    // Print all code
    assemblyPrint();
    tablePrint();
    filePrint();

    return 0;
}

void printFile(FILE *file) {
    printf("Source Program:\n");
    char ch;
    while ((ch = fgetc(file)) != EOF) {
        putchar(ch);
    }
    printf("\n\n");

    // Reset file pointer to the beginning for scanning
    rewind(file);
}

void scan(FILE *file) {
    char c;
    int comment = 0;


    while ((c = fgetc(file)) != EOF) {
        if (isspace(c)) continue;

        // Ignore block comments /* ... */
        if (c == '/') {
            char next = fgetc(file);
            if (next == '*') {
                while ((c = fgetc(file)) != EOF) {
                    if (c == '*' && (c = fgetc(file)) == '/') {
                        break;
                    }
                }
                continue;
            } else {
                ungetc(next, file);
            }
        }

        // Identifiers and reserved words
        if (isalpha(c)) {
            char temp[MAX_ID_LEN + 1] = {c};
            int len = 1;
            while (isalnum(c = fgetc(file)) && !isspace(c)) {
                temp[len++] = c;
            }
            temp[len] = '\0';
            if (!isspace(c)) ungetc(c, file);

            token_type type;
            if (reserved(temp, &type) == 1) //checks if string is a reserved word
            {
                if (strcmp(temp, "var") != 0)
                    saveToken(type, temp, 0);
                else
                    saveToken(varsym, temp, 0);
            } else //not a reserved word
            {
                if (strcmp(temp, "mod") == 0)
                    saveToken(modsym, "mod", 3);
                else
                    saveToken(identsym, temp, 0);
            }
        }
        // Numbers
        else if (isdigit(c)) {
            char temp[MAX_DIG_LEN + 1] = {c};
            int len = 1;
            while (isdigit(c = fgetc(file)) && !isspace(c)) {
                temp[len++] = c;
            }

            temp[len] = '\0';
            if (!isspace(c)) ungetc(c, file);
            saveToken(numbersym, temp, 1);
        }


        // Special symbols
        else {
            char symbol[3] = {c, '\0', '\0'};
            switch (c) {
                case '+': saveToken(plussym, symbol, 3);
                    break;
                case '-': saveToken(minussym, symbol, 3);
                    break;
                case '*': saveToken(multsym, symbol, 3);
                    break;
                case '/': saveToken(slashsym, symbol, 3);
                    break;
                case '=': saveToken(eqsym, symbol, 3);
                    break;
                case '<':
                    c = fgetc(file);
                    if (c == '=') saveToken(leqsym, "<=", 3);
                    else if (c == '>') saveToken(neqsym, "<>", 3);
                    else {
                        ungetc(c, file);
                        saveToken(lessym, "<", 3);
                    }
                    break;
                case '>':
                    c = fgetc(file);
                    if (c == '=') saveToken(geqsym, ">=", 3);
                    else {
                        ungetc(c, file);
                        saveToken(gtrsym, ">", 3);
                    }
                    break;
                case '(':
                    saveToken(lparentsym, symbol, 3);
                    break;
                case ')':
                    saveToken(rparentsym, symbol, 3);
                    break;
                case ',': saveToken(commasym, symbol, 3);
                    break;
                case ';': saveToken(semicolonsym, symbol, 3);
                    break;
                case '.':
                    saveToken(periodsym, symbol, 3);
                    break;
                case ':':
                    c = fgetc(file);
                    if (c == '=') saveToken(becomessym, ":=", 3);
                    else saveToken(invalid_symbol, symbol, -1);
                    break;
                default:
                    saveToken(invalid_symbol, symbol, -1);
                    break;
            }
        }
    }

}

//Save the token into the token array
void saveToken(token_type type, const char *lexeme, int strOrNum) {
    tokenArr[token_count].type = type;
    strncpy(tokenArr[token_count].lexeme, lexeme, MAX_ID_LEN);
    tokenArr[token_count].strOrNum = strOrNum;

    //printf("SAVE TEST: %d, %s\n", tokenArr[token_count].type, tokenArr[token_count].lexeme);

    token_count++;
}

//checks if string is a reserved word, returns 1 if yes
int reserved(const char *lexeme, token_type *type) {
    for (int i = 0; i < sizeof(resWords) / sizeof(resWords[0]); i++) {
        if (strcmp(lexeme, resWords[i]) == 0) {
            *type = reserved_tokens[i];
            //printf("Test: %s =? %s\n", lexeme, resWords[i]);
            return 1;
        }
    }
    return 0;
}

//Saves symbol
void saveSymbol(int kind, char *name, int value, int level, int address) {
    symbolTable[symbol_count].kind = kind;
    strcpy(symbolTable[symbol_count].name, name);
    symbolTable[symbol_count].val = value;
    symbolTable[symbol_count].level = level;
    symbolTable[symbol_count].addr = address;
    symbolTable[symbol_count].mark = 0;

    symbol_count++;
}

//takes in a string and checks if it exists
int symbolcheck(char *n) {
    for (int i = symbol_count - 1; i >= 0; i--) {
        if ( (strcmp(n, symbolTable[i].name) == 0) && symbolTable[i].level <= current_level && symbolTable[i].mark == 0) { // Check all valid outer scopes
            return i;
        }
    }
    return -1;
}

int symbolcheckcurrentlvl(char *n) {
    for (int i = symbol_count - 1; i >= 0; i--) {
        if ( (strcmp(n, symbolTable[i].name) == 0) && symbolTable[i].level == current_level && symbolTable[i].mark == 0) { // Check all valid outer scopes
            return i;
        }
    }
    return -1;
}

void get_next_token() {
    if (current_token_index >= token_count) {
        error("no tokens left");
    }
    current_token_index++;
}

void program() {
    //emit(7, 0, 13);
    
    block();

    if (tokenArr[current_token_index].type != periodsym) {
        error("program must end with period");
        return;
    }


    //emit halt
    emit(9, 0, 3);
}

void block() {
    int symidx;
    int JPCidx;

    //Reserve space to skip over procedure declarations
    JPCidx = code_index;
    emit(7, 0, 0);      //emit JMP

    constDeclaration();
    int numVars = varsDeclaration();

    //Process procedure declarations (if any)
    procDeclaration();
    
    //Update the reserved jump to point to the start of the main code
    code[JPCidx].m = code_index * 3 + 10;

    // emit INC (M = 3 + numVars)
    emit(6, 0, 3 + numVars);
    statement();
   
    // Invalidate all symbols on this level
    for (int i = 0; i < symbol_count; i++) { //for (each symbol in symbolTable)
        if (symbolTable[i].level == current_level ) //if (symbol.level == currentLevel) 
            symbolTable[i].mark = 1;
    }
}

void error(const char *message) {
    // Write the error message to elf.txt
    fprintf(fileOutput, "Error: %s", message);

    // Print the error message to the console
    printf("Error: %s\n", message);

    // Exit the program immediately
    exit(0);
}

void constDeclaration() {
    if (tokenArr[current_token_index].type == constsym) {
        do {
            get_next_token();
            if (tokenArr[current_token_index].type != identsym) {
                error("const, var, and read keywords must be followed by identifier");
                return;
            }

            if (symbolcheckcurrentlvl(tokenArr[current_token_index].lexeme) != -1) {
                error("symbol name has already been declared");
                return;
            }

            get_next_token();

            //check if next token is '='
            if (tokenArr[current_token_index].type != eqsym) {
                error("constants must be assigned with =");
                return;
            }

            get_next_token();

            //check if number
            if (tokenArr[current_token_index].type != numbersym) {
                error("constants must be assigned an integer value");
                return;
            }
            //save the constant
            // printf("TEST 1: %d %s\n", tokenArr[idx].type, tokenArr[idx].lexeme);
            saveSymbol(1, tokenArr[current_token_index - 2].lexeme, atoi(tokenArr[current_token_index].lexeme), current_level, 0);

            get_next_token();
        } while (tokenArr[current_token_index].type == commasym);

        //check for ;
        if (tokenArr[current_token_index].type != semicolonsym) {
            error("constant and variable declarations must be followed by a semicolon");
        }
        get_next_token();
    }
}

//declares variables
int varsDeclaration() {
    int numVars = 0;

    if (tokenArr[current_token_index].type == varsym) {
        do {
            numVars++;

            //check if valid (type == 2)
            get_next_token();
            if (tokenArr[current_token_index].type != identsym) {
                error("const, var, and read keywords must be followed by identifier");
                return 0;
            }

            // Check is declared already
            if (symbolcheckcurrentlvl(tokenArr[current_token_index].lexeme) != -1) {
                error("symbol name has already been declared");
                return 0;
            }

            // Valid variable
            //Add to symbol table (kind 2, ident, var# + 2)
            saveSymbol(2, tokenArr[current_token_index].lexeme, 0, current_level, numVars + 2);

            get_next_token();

        } while (tokenArr[current_token_index].type == commasym);

        //check for ;
        if (tokenArr[current_token_index].type != semicolonsym) {
            error("constant and variable declarations must be followed by a semicolon");
            return 0;
        }
        get_next_token();
    }
    return numVars;
}


void procDeclaration() {

    if (tokenArr[current_token_index].type == procsym) 
        do {
            get_next_token();  // Move past 'procedure'
            if (tokenArr[current_token_index].type != identsym) {
                error("procedure name expected");
                return;
            }
            
            // Add the procedure to the symbol table with current level info
            //saveSymbol(3, name=current_token.lexeme, level=currentLevel, address=currentCodeIndex * 3 + 10)
            saveSymbol(3, tokenArr[current_token_index].lexeme, 0, current_level, code_index * 3 + 10);
            get_next_token();

            //check for ;
            if (tokenArr[current_token_index].type != semicolonsym) {
                error("semicolon expected after procedure header");
                return;
            }

            get_next_token();
            current_level++;    // **Enter the procedure block**
            block();        // Process the procedure body

            //check for ;
            if (tokenArr[current_token_index].type != semicolonsym) {
                error("semicolon expected after procedure body");
                return;
            }

            get_next_token();
            emit(2, 0, 0);  // Emit a return from procedure

            current_level--;          // **Exit the procedure block**

    } while (tokenArr[current_token_index].type == procsym);

    return;
}

void statement() {
    int symidx;
    int JPCidx;
    int JMPidx;

    // checking for identifier
    if (tokenArr[current_token_index].type == identsym) {

        symidx = symbolcheck(tokenArr[current_token_index].lexeme);
        if (symidx == -1) {
            error("undeclared identifier");
            return;
        }
        if (symbolTable[symidx].kind != 2) {
            //not a var
            error("only variable values may be altered");
            return;
        }

        get_next_token();

        if (tokenArr[current_token_index].type != becomessym) {
            error("assignment statements must use :=");
            return;
        }
        get_next_token();
        expression();

        int relative_level = current_level - symbolTable[symidx].level;
        emit(4, relative_level, symbolTable[symidx].addr);
        return;
    }

    if (tokenArr[current_token_index].type == callsym) { //{Newly added}
        get_next_token();
        
        if (tokenArr[current_token_index].type != identsym) {
            error("const, var, and read keywords must be followed by identifier"); 
            return;
        }

        symidx = symbolcheck(tokenArr[current_token_index].lexeme);
        if (symidx == -1) {
            error("undeclared identifier");
            return;
        }
        if (symbolTable[symidx].kind != 3) {
            //not a proc
            error("call must be followed by an identifier");
            return;
        }

        int relative_level = current_level - symbolTable[symidx].level;
        emit(5, relative_level, symbolTable[symidx].addr);

        get_next_token();
        return;
    }
    //checking for begin statement
    if (tokenArr[current_token_index].type == beginsym) {
        do {
            get_next_token();
            statement(current_token_index);
        } while (tokenArr[current_token_index].type == semicolonsym);

        if (tokenArr[current_token_index].type != endsym) {
            error("begin must be followed by end");
            return;
        }
        get_next_token();
        return;
    }

    //checking for if statement
    if (tokenArr[current_token_index].type == ifsym) {
        get_next_token();
        condition();
        JPCidx = code_index;
        emit(8, current_level, 0);      //emit JPC

        if (tokenArr[current_token_index].type != thensym) {
            error("if must be followed by then");
            return;
        }
        
        get_next_token();   //move to the 'then' part
        statement();        //process the 'then' statment
        
        //record position for unconditional statement
        JMPidx = code_index;
        emit(7, current_level, 0);      //emit JMP to jump over 'else'

        //set the jump condition for the false condition
        code[JPCidx].m = code_index * 3 + 10;

        if (tokenArr[current_token_index].type != elsesym) {
            error("missing else");
            return;
        }

        get_next_token(); //move to 'else' part
        statement(); //process 'else' statment
        
        code[JMPidx].m = code_index * 3 + 10;

        if (tokenArr[current_token_index].type != fisym) {
            error("if must end with fi");
            return;
        }
        get_next_token();
        
        return;
    }

    //checking for whileloop
    if (tokenArr[current_token_index].type == whilesym) {

        get_next_token();

        int loopIdx = code_index;

        condition();

        if (tokenArr[current_token_index].type != dosym) {
            error("while must be followed by do");
            return;
        }

        get_next_token();

        JPCidx = code_index;
        //emit JPC
        emit(8, current_level, 0);

        statement();
        //emit JPC(M = dx)
        emit(7, current_level, 10 + loopIdx * 3);
        code[JPCidx].m = code_index * 3 + 10; //current code index(idx)
        return;
    }

    //checking for READ
    if (tokenArr[current_token_index].type == readsym) {

        get_next_token();

        if (tokenArr[current_token_index].type != identsym) {
            error("const, var, and read keywords must be followed by identifier");
            return;
        }

        symidx = symbolcheck(tokenArr[current_token_index].lexeme);
        if (symidx == -1) {
            error("undeclared identifier");
            return;
        }
        if (symbolTable[symidx].kind != 2) {
            //not a var
            error("only variable values may be altered");
            return;
        }
        get_next_token();
        //emit read
        emit(9, 0, 2);

        int relative_level = current_level - symbolTable[symidx].level;

        //emit STO(M = table[symIDX].addr)
        emit(4, relative_level, symbolTable[symidx].addr);
        return;
    }

    //checking for WRITE
    if (tokenArr[current_token_index].type == writesym) {
        get_next_token();
        expression();
        //emit write
        emit(9, 0, 1);
        return;
    }
}

void expression() {

    term();

    while (tokenArr[current_token_index].type == plussym || tokenArr[current_token_index].type == minussym) {
        if (tokenArr[current_token_index].type == plussym) {
            get_next_token();
            term();
            emit(2, 0, 1);
        } else {
            get_next_token();
            term();
            emit(2, 0, 2);
        }
    }
}

void term() {
    factor();

    while (tokenArr[current_token_index].type == multsym || tokenArr[current_token_index].type == slashsym || tokenArr[current_token_index].type == modsym) {
        if (tokenArr[current_token_index].type == multsym) {
            get_next_token();
            factor();
            emit(2, 0, 3);
        } else if (tokenArr[current_token_index].type == slashsym) {
            get_next_token();
            factor();
            emit(2, 0, 4);
        } else {
            get_next_token();
            factor();
            emit(2, 0, 11);
        }
    }
}


void factor() {
    if (tokenArr[current_token_index].type == identsym) {

        int symidx = symbolcheck(tokenArr[current_token_index].lexeme);
        if (symidx == -1) {
            error("undeclared identifier");
            return;
        }
        //const
        if (symbolTable[symidx].kind == 1) {
            //emit LIT(M= symbolTable[symidx].Value)
            emit(1, current_level, symbolTable[symidx].val);
        }
        //var
        else if (symbolTable[symidx].kind == 2) {
            //emit LOD (M = table[symidx].addr)
            int relative_level = current_level - symbolTable[symidx].level;
            emit(3, relative_level, symbolTable[symidx].addr);
        }
        get_next_token();
    } else if (tokenArr[current_token_index].type == numbersym) {
        //emit LIT
        emit(1, 0, atoi(tokenArr[current_token_index].lexeme));
        get_next_token();
    } else if (tokenArr[current_token_index].type == lparentsym) {
        get_next_token();
        expression();
        if (tokenArr[current_token_index].type != rparentsym) {
            error("right parenthesis must follow left parenthesis");
            return;
        }
        get_next_token();
        return;
    } else {
        error("arithmetic equations must contain operands, parentheses, numbers, or symbols");
    }
}

void condition() {
    expression();

    if (tokenArr[current_token_index].type == eqsym) {
        get_next_token();
        expression();
        //emit EQL;
        emit(2, 0, 5);
    } else if (tokenArr[current_token_index].type == neqsym) {
        get_next_token();
        expression();
        //emit NEQ
        emit(2, 0, 6);
    } else if (tokenArr[current_token_index].type == lessym) {
        get_next_token();
        expression();
        //emit LEQ
        emit(2, 0, 7);
    } else if (tokenArr[current_token_index].type == gtrsym) {
        get_next_token();
        expression();
        //emit GTR
        emit(2, 0, 9);
    } else if (tokenArr[current_token_index].type == geqsym) {
        get_next_token();
        expression();
        //emit GEQ;
        emit(2, 0, 10);
    } else {
        error("condition must contain comparison operator");
    }
}



void emit(int op, int l, int m) {
    code[code_index].op = op;
    code[code_index].l = l;
    code[code_index].m = m;
    code_index++;
}

void printTokenList() {
    // Print token list REMOVE AT END
    printf("\nToken List:\n");
    for (int i = 0; i < token_count; i++) {
        // Skip invalid tokens
        if (tokenArr[i].type == -1) continue;

        // Print current token
        printf("%d ", tokenArr[i].type);

        // If it's identifier or number: print also the lexeme
        if (tokenArr[i].type == identsym || tokenArr[i].type == numbersym) {
            printf("%s ", tokenArr[i].lexeme);
        }
    }
    printf("\n");
}

void assemblyPrint() {
    printf("No errors, program is syntactically correct.\n\n");
    printf("Assembly Code:\n\n");
    printf("Line\tOP\tL\tM\n");

    // Array of operation names corresponding to op codes (1-9)
    const char *opNames[] = {"", "LIT", "OPR", "LOD", "STO", "CAL", "INC", "JMP", "JPC", "SYS"};

    for (int i = 0; i < code_index; i++) {
        int op = code[i].op;
        if (op >= 1 && op <= 9) {
            printf("%d\t%s\t%d\t%d\n", i, opNames[op], code[i].l, code[i].m);
        }
    }
}


void tablePrint() {
    printf("\nSymbol Table:\n\n");
    printf("Kind | Name        | Value | Level | Address | Mark\n");
    printf("---------------------------------------------------\n");
    for (int i = 0; i < symbol_count; i++) {
        //     kind |name|val |lvl |addr |mark
        printf("%4d | %11s | %5d | %5d | %7d | %4d\n",
               symbolTable[i].kind,
               symbolTable[i].name,
               symbolTable[i].val,
               symbolTable[i].level,
               symbolTable[i].addr,
               symbolTable[i].mark);
    }
}

void filePrint() {

    for (int i = 0; i < code_index; i++) {
        fprintf(fileOutput, "%d %d %d\n", code[i].op, code[i].l, code[i].m);
    }
}
