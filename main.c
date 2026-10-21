
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include "compiler.h"

int yyparse(void);
extern FILE *yyin;

Instruction instructions[MAX_INSTRUCTIONS];
int instruction_count = 0;

int lexical_error_count = 0;
int syntax_error_count = 0;
int semantic_error_count = 0;

static Instruction optimized[MAX_INSTRUCTIONS];
static int optimized_count = 0;

typedef struct {
    char name[MAX_TEXT];
    char type[20];
} Symbol;

static Symbol symbols[MAX_SYMBOLS];
static int symbol_count = 0;

typedef struct {
    char name[MAX_TEXT];
    char value[MAX_TEXT];
    int valid;
} Constant;

static Constant env[MAX_SYMBOLS];
static int env_count = 0;

/* Find a variable in the symbol table */
int find_symbol(const char *name)
{
    for (int i = 0; i < symbol_count; i++) {
        if (strcmp(symbols[i].name, name) == 0)
            return i;
    }
    return -1;
}

/* Display semantic errors */
static void report_semantic(const char *cause, int line, int column)
{
    semantic_error_count++;

    printf("\nSemantic Error\n\n");
    printf("Line: %d\n", line);
    printf("Column: %d\n", column);
    printf("Cause: %s\n", cause);
}

/* Add a variable declaration */
void add_symbol(const char *name, const char *type,
                int line, int column)
{
    if (find_symbol(name) >= 0) {
        char message[200];

        snprintf(message, sizeof(message),
                 "Variable '%s' is already declared.", name);

        report_semantic(message, line, column);
        return;
    }

    if (symbol_count >= MAX_SYMBOLS)
        return;

    snprintf(symbols[symbol_count].name, MAX_TEXT, "%s", name);
    snprintf(symbols[symbol_count].type, 20, "%s", type);

    symbol_count++;
}

/* Check whether a string represents a number */
static int is_number(const char *s)
{
    if (s == NULL || *s == '\0')
        return 0;

    char *end;
    strtod(s, &end);

    return end != s && *end == '\0';
}

/* Check whether a string represents an identifier */
static int is_identifier(const char *s)
{
    if (s == NULL ||
        !(isalpha((unsigned char)s[0]) || s[0] == '_'))
        return 0;

    for (int i = 1; s[i]; i++) {
        if (!(isalnum((unsigned char)s[i]) || s[i] == '_'))
            return 0;
    }

    return 1;
}

/* Type checking for assignments */
void check_assignment(const char *name, const char *value_type,
                      int line, int column)
{
    int index = find_symbol(name);

    if (index < 0) {
        char message[200];

        snprintf(message, sizeof(message),
                 "Variable '%s' is not declared.", name);

        report_semantic(message, line, column);
        return;
    }

    if (strcmp(value_type, "unknown") != 0 &&
        strcmp(symbols[index].type, value_type) != 0) {

        semantic_error_count++;

        printf("\nSemantic Error\n\n");
        printf("Line: %d\n", line);
        printf("Column: %d\n", column);
        printf("Cause: Type mismatch.\n");
        printf("Expected: %s\n", symbols[index].type);
        printf("Found: %s\n", value_type);
    }
}

/* Resolve an identifier expression */
Expr make_identifier(const char *name, int line, int column)
{
    Expr result;

    snprintf(result.place, MAX_TEXT, "%s", name);

    int index = find_symbol(name);

    if (index < 0) {
        char message[200];

        snprintf(message, sizeof(message),
                 "Variable '%s' is not declared.", name);

        report_semantic(message, line, column);
        strcpy(result.type, "unknown");
    } else {
        snprintf(result.type, sizeof(result.type), "%s",
                 symbols[index].type);
    }

    return result;
}

/* Generate an assignment instruction */
void emit_assign(const char *lhs, const char *value)
{
    if (instruction_count >= MAX_INSTRUCTIONS)
        return;

    Instruction *x = &instructions[instruction_count++];

    memset(x, 0, sizeof(*x));

    x->kind = 0;
    snprintf(x->lhs, MAX_TEXT, "%s", lhs);
    snprintf(x->op1, MAX_TEXT, "%s", value);
}

/* Generate a binary operation */
void emit_binary(const char *lhs, const char *a,
                 const char *op, const char *b)
{
    if (instruction_count >= MAX_INSTRUCTIONS)
        return;

    Instruction *x = &instructions[instruction_count++];

    memset(x, 0, sizeof(*x));

    x->kind = 1;
    snprintf(x->lhs, MAX_TEXT, "%s", lhs);
    snprintf(x->op1, MAX_TEXT, "%s", a);
    snprintf(x->op, sizeof(x->op), "%s", op);
    snprintf(x->op2, MAX_TEXT, "%s", b);
}

/* Generate a print instruction */
void emit_print(const char *mode, const char *value,
                const char *format)
{
    if (instruction_count >= MAX_INSTRUCTIONS)
        return;

    Instruction *x = &instructions[instruction_count++];

    memset(x, 0, sizeof(*x));

    x->kind = 2;
    snprintf(x->lhs, MAX_TEXT, "%s", mode);
    snprintf(x->op1, MAX_TEXT, "%s", value);
    snprintf(x->op2, MAX_TEXT, "%s", format);
}

/* Validate and generate an arithmetic expression */
Expr make_binary(Expr a, const char *op, Expr b,
                 int line, int column)
{
    Expr result;

    strcpy(result.type, "unknown");
    strcpy(result.place, "0");

    int a_numeric =
        !strcmp(a.type, "int") || !strcmp(a.type, "float");

    int b_numeric =
        !strcmp(b.type, "int") || !strcmp(b.type, "float");

    if (!a_numeric || !b_numeric) {
        report_semantic(
            "Arithmetic operator requires numeric operands.",
            line, column);
        return result;
    }

    if (!strcmp(op, "%") &&
        (strcmp(a.type, "int") != 0 ||
         strcmp(b.type, "int") != 0)) {
        report_semantic(
            "Modulo operator requires integer operands.",
            line, column);
        return result;
    }

    strcpy(result.type,
        (!strcmp(a.type, "float") || !strcmp(b.type, "float"))
        ? "float" : "int");

    snprintf(result.place, MAX_TEXT, "t%d",
             instruction_count + 1);

    emit_binary(result.place, a.place, op, b.place);

    return result;
}

/* Find a value in the propagation environment */
static int env_find(const char *name)
{
    for (int i = 0; i < env_count; i++) {
        if (strcmp(env[i].name, name) == 0)
            return i;
    }

    return -1;
}

/* Save a known constant or copy */
static void env_set(const char *name, const char *value)
{
    int i = env_find(name);

    if (i < 0) {
        if (env_count >= MAX_SYMBOLS)
            return;

        i = env_count++;

        snprintf(env[i].name, MAX_TEXT, "%s", name);
    }

    snprintf(env[i].value, MAX_TEXT, "%s", value);
    env[i].valid = 1;
}

/* Invalidate a propagated value */
static void env_clear(const char *name)
{
    int i = env_find(name);

    if (i >= 0)
        env[i].valid = 0;
}

/* Replace identifiers with known values */
static void resolve_value(char *value)
{
    for (int count = 0;
         count < 20 && is_identifier(value);
         count++) {

        int i = env_find(value);

        if (i < 0 || !env[i].valid ||
            strcmp(env[i].name, env[i].value) == 0)
            break;

        char next[MAX_TEXT];

        snprintf(next, sizeof(next), "%s", env[i].value);
        snprintf(value, MAX_TEXT, "%s", next);
    }
}

/* Add a variable to the live-variable list */
static void add_live(char live[][MAX_TEXT], int *count,
                     const char *name)
{
    if (!is_identifier(name))
        return;

    for (int i = 0; i < *count; i++) {
        if (strcmp(live[i], name) == 0)
            return;
    }

    if (*count < MAX_INSTRUCTIONS) {
        snprintf(live[*count], MAX_TEXT, "%s", name);
        (*count)++;
    }
}

/* Remove a variable from the live-variable list */
static void remove_live(char live[][MAX_TEXT], int *count,
                        const char *name)
{
    for (int i = 0; i < *count; i++) {
        if (strcmp(live[i], name) == 0) {
            for (int j = i; j < *count - 1; j++)
                strcpy(live[j], live[j + 1]);

            (*count)--;
            return;
        }
    }
}

/* Optimize the intermediate code */
void optimize_code(void)
{
    env_count = 0;
    optimized_count = 0;

    /* Forward pass: propagation, folding and simplification */
    for (int n = 0; n < instruction_count; n++) {
        Instruction cur = instructions[n];

        if (cur.kind == 2) {
            resolve_value(cur.op1);

            optimized[optimized_count] = cur;

            snprintf(optimized[optimized_count].op1,
                     MAX_TEXT, "%s", cur.op1);

            optimized_count++;
            continue;
        }

        if (cur.kind == 0) {
            resolve_value(cur.op1);

            optimized[optimized_count] = cur;

            snprintf(optimized[optimized_count].op1,
                     MAX_TEXT, "%s", cur.op1);

            optimized_count++;

            env_set(cur.lhs, cur.op1);
            continue;
        }

        resolve_value(cur.op1);
        resolve_value(cur.op2);

        /* x + 0 and x - 0 */
        if ((!strcmp(cur.op, "+") ||
             !strcmp(cur.op, "-")) &&
            is_number(cur.op2) &&
            strtod(cur.op2, NULL) == 0) {

            Instruction a = {0};

            snprintf(a.lhs, MAX_TEXT, "%s", cur.lhs);
            snprintf(a.op1, MAX_TEXT, "%s", cur.op1);

            optimized[optimized_count++] = a;
            env_set(cur.lhs, cur.op1);
            continue;
        }

        /* 0 + x */
        if (!strcmp(cur.op, "+") &&
            is_number(cur.op1) &&
            strtod(cur.op1, NULL) == 0) {

            Instruction a = {0};

            snprintf(a.lhs, MAX_TEXT, "%s", cur.lhs);
            snprintf(a.op1, MAX_TEXT, "%s", cur.op2);

            optimized[optimized_count++] = a;
            env_set(cur.lhs, cur.op2);
            continue;
        }

        /* x * 1 and x / 1 */
        if ((!strcmp(cur.op, "*") ||
             !strcmp(cur.op, "/")) &&
            is_number(cur.op2) &&
            strtod(cur.op2, NULL) == 1) {

            Instruction a = {0};

            snprintf(a.lhs, MAX_TEXT, "%s", cur.lhs);
            snprintf(a.op1, MAX_TEXT, "%s", cur.op1);

            optimized[optimized_count++] = a;
            env_set(cur.lhs, cur.op1);
            continue;
        }

        /* x * 0 or 0 * x */
        if (!strcmp(cur.op, "*") &&
            ((is_number(cur.op1) &&
              strtod(cur.op1, NULL) == 0) ||
             (is_number(cur.op2) &&
              strtod(cur.op2, NULL) == 0))) {

            Instruction a = {0};

            snprintf(a.lhs, MAX_TEXT, "%s", cur.lhs);
            strcpy(a.op1, "0");

            optimized[optimized_count++] = a;
            env_set(cur.lhs, "0");
            continue;
        }

        /* Constant folding */
        if (is_number(cur.op1) && is_number(cur.op2)) {
            double a = strtod(cur.op1, NULL);
            double b = strtod(cur.op2, NULL);
            double v = 0;
            int valid = 1;

            if (!strcmp(cur.op, "+"))
                v = a + b;
            else if (!strcmp(cur.op, "-"))
                v = a - b;
            else if (!strcmp(cur.op, "*"))
                v = a * b;
            else if (!strcmp(cur.op, "/") && b != 0)
                v = a / b;
            else
                valid = 0;

            if (valid) {
                char number[MAX_TEXT];

                if (floor(v) == v)
                    snprintf(number, sizeof(number), "%.0f", v);
                else
                    snprintf(number, sizeof(number), "%.8g", v);

                Instruction folded = {0};

                snprintf(folded.lhs, MAX_TEXT, "%s", cur.lhs);
                snprintf(folded.op1, MAX_TEXT, "%s", number);

                optimized[optimized_count++] = folded;
                env_set(cur.lhs, number);
                continue;
            }
        }

        optimized[optimized_count++] = cur;

        /* A computed value is no longer a known constant */
        env_clear(cur.lhs);
    }

    /* Backward pass: dead-code elimination */
    char live[MAX_INSTRUCTIONS][MAX_TEXT];
    int live_count = 0;

    Instruction kept[MAX_INSTRUCTIONS];
    int kept_count = 0;

    for (int i = optimized_count - 1; i >= 0; i--) {
        Instruction cur = optimized[i];

        if (cur.kind == 2) {
            add_live(live, &live_count, cur.op1);
            kept[kept_count++] = cur;
            continue;
        }

        int needed = 0;

        for (int j = 0; j < live_count; j++) {
            if (strcmp(live[j], cur.lhs) == 0)
                needed = 1;
        }

        if (!needed)
            continue;

        remove_live(live, &live_count, cur.lhs);

        add_live(live, &live_count, cur.op1);

        if (cur.kind == 1)
            add_live(live, &live_count, cur.op2);

        kept[kept_count++] = cur;
    }

    optimized_count = 0;

    for (int i = kept_count - 1; i >= 0; i--)
        optimized[optimized_count++] = kept[i];
}

/* Print Three Address Code */
void print_intermediate_code(void)
{
    printf("\n--- INTERMEDIATE CODE (TAC) ---\n");

    for (int i = 0; i < instruction_count; i++) {
        Instruction *x = &instructions[i];

        if (x->kind == 0)
            printf("%s = %s\n", x->lhs, x->op1);

        else if (x->kind == 1)
            printf("%s = %s %s %s\n",
                   x->lhs, x->op1, x->op, x->op2);

        else if (!strcmp(x->lhs, "printf"))
            printf("printf(%s, %s)\n", x->op2, x->op1);

        else
            printf("print(%s)\n", x->op1);
    }
}

/* Print optimized code */
void print_optimized_code(void)
{
    printf("\n--- OPTIMIZED OUTPUT ---\n");

    for (int i = 0; i < optimized_count; i++) {
        Instruction *x = &optimized[i];

        if (x->kind == 0)
            printf("%s = %s;\n", x->lhs, x->op1);

        else if (x->kind == 1)
            printf("%s = %s %s %s;\n",
                   x->lhs, x->op1, x->op, x->op2);

        else if (!strcmp(x->lhs, "printf"))
            printf("printf(%s, %s);\n", x->op2, x->op1);

        else
            printf("print(%s);\n", x->op1);
    }
}

/* Display the original source file */
static void print_source(const char *path)
{
    FILE *f = fopen(path, "r");

    if (!f) {
        printf("Could not reopen input file.\n");
        return;
    }

    printf("\n--- ORIGINAL INPUT CODE ---\n");

    char line[512];

    while (fgets(line, sizeof(line), f))
        fputs(line, stdout);

    fclose(f);
}

/* Main compiler driver */
int main(int argc, char *argv[])
{
    if (argc != 2) {
        printf("Usage: ./compiler.exe input.mc\n");
        return 1;
    }

    print_source(argv[1]);

    yyin = fopen(argv[1], "r");

    if (!yyin) {
        perror("Error opening input file");
        return 1;
    }

    int result = yyparse();

    fclose(yyin);

    printf("\n--- ERROR SUMMARY ---\n");
    printf("Lexical Errors  : %d\n", lexical_error_count);
    printf("Syntax Errors   : %d\n", syntax_error_count);
    printf("Semantic Errors : %d\n", semantic_error_count);

    if (result != 0 ||
        lexical_error_count > 0 ||
        syntax_error_count > 0 ||
        semantic_error_count > 0) {

        printf("Optimization skipped because errors were detected.\n");
        return 1;
    }

    print_intermediate_code();

    optimize_code();

    print_optimized_code();

    return 0;
}