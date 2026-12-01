#ifndef CONSTANTS_H
#define CONSTANTS_H

enum TokenId 
{
    EPSILON  = 0,
    DOLLAR   = 1,
    t_ID = 2,
    t_IF_KEYWORD = 3,
    t_ELSE_KEYWORD = 4,
    t_DO_KEYWORD = 5,
    t_WHILE_KEYWORD = 6,
    t_FOR_KEYWORD = 7,
    t_INT_KEYWORD = 8,
    t_FLOAT_KEYWORD = 9,
    t_BOOLEAN_KEYWORD = 10,
    t_STRING_KEYWORD = 11,
    t_RETURN_KEYWORD = 12,
    t_CIN_KEYWORD = 13,
    t_COUT_KEYWORD = 14,
    t_VOID_KEYWORD = 15,
    t_PLUS_OPERATOR = 16,
    t_MINUS_OPERATOR = 17,
    t_MULT_OPERATOR = 18,
    t_DIVISOR_OPERATOR = 19,
    t_EXPONENTIATION_OPERATOR = 20,
    t_MOD_OPERATOR = 21,
    t_GREATER_THAN = 22,
    t_LESS_THAN = 23,
    t_GREATER_OR_EQUALS = 24,
    t_LESS_OR_EQUALS = 25,
    t_DIFFERENTE_FROM = 26,
    t_EQUALS = 27,
    t_ASSIGNMENT = 28,
    t_AND = 29,
    t_OR = 30,
    t_NEGATION = 31,
    t_BIT_AND = 32,
    t_BIT_OR = 33,
    t_BIT_NOT = 34,
    t_BIT_XOR = 35,
    t_BIT_LEFT_SHIFT = 36,
    t_BIT_RIGHT_SHIFT = 37,
    t_LITERAL_BINARY = 38,
    t_LITERAL_INT = 39,
    t_LITERAL_HEXA = 40,
    t_LITERAL_FLOAT = 41,
    t_LITERAL_STRING = 42,
    t_LITERAL_CHAR = 43,
    t_COMMENT = 44,
    t_MULTIPLE_LINES_COMMENT = 45,
    t_LSB = 46,
    t_RSB = 47,
    t_LP = 48,
    t_RP = 49,
    t_RB = 50,
    t_LB = 51,
    t_SEMICOLON = 52,
    t_COLON = 53,
    t_DOT = 54,
    t_COMMA = 55,
    t_VECTOR = 56,
    t_VECTOR_COMPONENT = 57,
    t_TOKEN_58 = 58, //"~"
    t_INCREMENT_OPERATOR = 59,
    t_DECREMENT_OPERATOR = 60
};

const int STATES_COUNT = 59;

extern int SCANNER_TABLE[STATES_COUNT][256];

extern int TOKEN_STATE[STATES_COUNT];

extern int SPECIAL_CASES_INDEXES[62];

extern const char *SPECIAL_CASES_KEYS[13];

extern int SPECIAL_CASES_VALUES[13];

extern const char *SCANNER_ERROR[STATES_COUNT];

const int FIRST_SEMANTIC_ACTION = 121;

const int SHIFT  = 0;
const int REDUCE = 1;
const int ACTION = 2;
const int ACCEPT = 3;
const int GO_TO  = 4;
const int ERROR  = 5;

extern const int PARSER_TABLE[333][195][2];

extern const int PRODUCTIONS[123][2];

extern const char *PARSER_ERROR[333];

#endif
