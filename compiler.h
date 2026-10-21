
#ifndef COMPILER_H
#define COMPILER_H
#define MAX_INSTRUCTIONS 1000
#define MAX_SYMBOLS 500
#define MAX_TEXT 100
typedef struct {
    char place[MAX_TEXT];
    char type[20];
} Expr;
typedef struct {
    int kind;              /* 0 = assignment, 1 = binary, 2 = print */
    char lhs[MAX_TEXT];
    char op1[MAX_TEXT];
    char op[20];
    char op2[MAX_TEXT];
} Instruction;
extern Instruction instructions[MAX_INSTRUCTIONS];
extern int instruction_count;
extern int lexical_error_count;
extern int syntax_error_count;
extern int semantic_error_count;
void emit_assign(const char *lhs, const char *value);
void emit_binary(const char *lhs, const char *a,
                 const char *op, const char *b);
void emit_print(const char *mode, const char *value,
                const char *format);
void add_symbol(const char *name, const char *type,
                int line, int column);
int find_symbol(const char *name);
Expr make_identifier(const char *name, int line, int column);
Expr make_binary(Expr a, const char *op, Expr b,
                 int line, int column);
void check_assignment(const char *name, const char *value_type,
                      int line, int column);
void optimize_code(void);
void print_intermediate_code(void);
void print_optimized_code(void);
#endif
