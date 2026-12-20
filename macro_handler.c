
#include "analyzer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_MACROS 100
#define MAX_PARAMS 10
#define MAX_CONDITIONS 50

typedef struct
{
    char name[100];
    char value[500];
    char params[MAX_PARAMS][50];
    int param_count;
    int function_like;
} Macro;

Macro macros[MAX_MACROS];
int macro_count = 0;

/* Add text to output */

static char *append(char *output, const char *text)
{
    size_t old_len = output ? strlen(output) : 0;
    size_t new_len = strlen(text);

    char *temp = realloc(output, old_len + new_len + 1);

    if (temp == NULL)
    {
        free(output);
        return NULL;
    }

    memcpy(temp + old_len, text, new_len + 1);

    return temp;
}

/* Remove extra spaces */

static char *trim(char *str)
{
    while (isspace((unsigned char)*str))
        str++;

    size_t len = strlen(str);

    while (len > 0 && isspace((unsigned char)str[len - 1]))
        str[--len] = '\0';

    return str;
}

/* Find macro */

static int find_macro(const char *name)
{
    int i;

    for (i = 0; i < macro_count; i++)
    {
        if (strcmp(macros[i].name, name) == 0)
            return i;
    }

    return -1;
}

/* Define macro */

static void define_macro(char *text)
{
    Macro m = {0};
    char *p = text;
    int i;

    while (isspace((unsigned char)*p))
        p++;

    i = 0;

    while (isalnum((unsigned char)*p) || *p == '_')
    {
        if (i < 99)
            m.name[i++] = *p;

        p++;
    }

    m.name[i] = '\0';

    if (i == 0)
        return;

    /* Function-like macro */

    if (*p == '(')
    {
        m.function_like = 1;
        p++;

        while (*p && *p != ')')
        {
            while (isspace((unsigned char)*p))
                p++;

            i = 0;

            while (isalnum((unsigned char)*p) || *p == '_')
            {
                if (i < 49)
                    m.params[m.param_count][i++] = *p;

                p++;
            }

            m.params[m.param_count][i] = '\0';

            if (i > 0)
            {
                m.param_count++;

                if (m.param_count >= MAX_PARAMS)
                    return;
            }

            while (isspace((unsigned char)*p))
                p++;

            if (*p == ',')
                p++;
            else
                break;
        }

        if (*p != ')')
            return;

        p++;
    }

    p = trim(p);

    strncpy(m.value, p, sizeof(m.value) - 1);

    int index = find_macro(m.name);

    if (index == -1)
    {
        if (macro_count >= MAX_MACROS)
            return;

        macros[macro_count++] = m;
    }
    else
    {
        macros[index] = m;
    }
}

/* Remove macro */

static void undef_macro(char *name)
{
    int index = find_macro(trim(name));
    int i;

    if (index == -1)
        return;

    for (i = index; i < macro_count - 1; i++)
        macros[i] = macros[i + 1];

    macro_count--;
}

/* Replace function macro parameters */

static char *replace_parameters(Macro *m, char args[][500])
{
    char *result = NULL;
    char word[100];
    int i = 0, j;

    while (m->value[i])
    {
        if (isalpha((unsigned char)m->value[i]) ||
            m->value[i] == '_')
        {
            j = 0;

            while (isalnum((unsigned char)m->value[i]) ||
                   m->value[i] == '_')
            {
                if (j < 99)
                    word[j++] = m->value[i];

                i++;
            }

            word[j] = '\0';

            int found = 0;

            for (int k = 0; k < m->param_count; k++)
            {
                if (strcmp(word, m->params[k]) == 0)
                {
                    result = append(result, args[k]);
                    found = 1;
                    break;
                }
            }

            if (!found)
                result = append(result, word);
        }
        else
        {
            char temp[2] = {m->value[i++], '\0'};
            result = append(result, temp);
        }

        if (result == NULL)
            return NULL;
    }

    if (result == NULL)
        result = calloc(1, 1);

    return result;
}

/* Expand macros */

static char *expand_macros(const char *line, int depth)
{
    char *result = NULL;
    char word[100];
    int i = 0, j;

    if (depth > 20)
        return strdup(line);

    while (line[i])
    {
        /* Preserve strings and characters */

        if (line[i] == '"' || line[i] == '\'')
        {
            char quote = line[i];

            char temp[2] = {line[i++], '\0'};
            result = append(result, temp);

            while (line[i])
            {
                char c = line[i++];

                char value[2] = {c, '\0'};
                result = append(result, value);

                if (c == '\\' && line[i])
                {
                    value[0] = line[i++];
                    result = append(result, value);
                }
                else if (c == quote)
                    break;
            }
        }
        else if (isalpha((unsigned char)line[i]) ||
                 line[i] == '_')
        {
            j = 0;

            while (isalnum((unsigned char)line[i]) ||
                   line[i] == '_')
            {
                if (j < 99)
                    word[j++] = line[i];

                i++;
            }

            word[j] = '\0';

            int index = find_macro(word);

            if (index == -1)
            {
                result = append(result, word);
            }
            else
            {
                Macro *m = &macros[index];

                if (!m->function_like)
                {
                    char *expanded = expand_macros(m->value, depth + 1);

                    if (expanded == NULL)
                        goto fail;

                    result = append(result, expanded);
                    free(expanded);
                }
                else
                {
                    int pos = i;

                    while (isspace((unsigned char)line[pos]))
                        pos++;

                    if (line[pos] != '(')
                    {
                        result = append(result, word);
                    }
                    else
                    {
                        char args[MAX_PARAMS][500] = {{0}};
                        int count = 0;
                        int level = 0;
                        int start = pos + 1;

                        pos++;

                        while (line[pos] && count < MAX_PARAMS)
                        {
                            if (line[pos] == '(')
                                level++;

                            else if (line[pos] == ')')
                            {
                                if (level == 0)
                                {
                                    int len = pos - start;

                                    if (len > 0 || count > 0)
                                    {
                                        if (len > 499)
                                            goto fail;

                                        strncpy(args[count], line + start, len);
                                        count++;
                                    }

                                    break;
                                }

                                level--;
                            }
                            else if (line[pos] == ',' && level == 0)
                            {
                                int len = pos - start;

                                if (len > 499)
                                    goto fail;

                                strncpy(args[count], line + start, len);
                                count++;
                                start = pos + 1;
                            }

                            pos++;
                        }

                        if (line[pos] != ')' ||
                            count != m->param_count)
                        {
                            result = append(result, word);
                        }
                        else
                        {
                            char *replacement = replace_parameters(m, args);

                            if (replacement == NULL)
                                goto fail;

                            char *expanded = expand_macros(replacement, depth + 1);

                            free(replacement);

                            if (expanded == NULL)
                                goto fail;

                            result = append(result, expanded);

                            free(expanded);
                        }

                        i = pos + 1;
                    }
                }
            }
        }
        else
        {
            char temp[2] = {line[i++], '\0'};
            result = append(result, temp);
        }

        if (result == NULL)
            goto fail;
    }

    if (result == NULL)
        result = calloc(1, 1);

    return result;

fail:
    free(result);
    return NULL;
}

/* Check conditional expression */

static int check_condition(char *expression)
{
    expression = trim(expression);

    if (strncmp(expression, "defined", 7) == 0)
    {
        char *p = trim(expression + 7);

        if (*p == '(')
        {
            p++;
            p = trim(p);
        }

        char name[100];
        int i = 0;

        while ((isalnum((unsigned char)*p) || *p == '_') && i < 99)
            name[i++] = *p++;

        name[i] = '\0';

        return find_macro(name) != -1;
    }

    char *expanded = expand_macros(expression, 0);

    if (expanded == NULL)
        return 0;

    char *end;
    long value = strtol(expanded, &end, 0);

    while (isspace((unsigned char)*end))
        end++;

    int result = (*end == '\0' && end != expanded && value != 0);

    free(expanded);

    return result;
}

/* Main preprocessing function */

char *process_macros_and_conditionals(const char *source)
{
    char *output = NULL;
    char *line;
    const char *start = source;

    struct Condition
    {
        int parent;
        int condition;
        int else_used;
    };

    struct Condition stack[MAX_CONDITIONS];

    int level = 0;
    int active = 1;

    macro_count = 0;

    while (*start)
    {
        const char *end = strchr(start, '\n');

        int len = end ? end - start : strlen(start);

        line = malloc(len + 1);

        if (line == NULL)
            goto fail;

        memcpy(line, start, len);
        line[len] = '\0';

        char *p = trim(line);

        if (*p == '#')
        {
            p++;

            while (isspace((unsigned char)*p))
                p++;

            if (strncmp(p, "define", 6) == 0 &&
                isspace((unsigned char)p[6]))
            {
                if (active)
                    define_macro(p + 6);
            }
            else if (strncmp(p, "undef", 5) == 0 &&
                     isspace((unsigned char)p[5]))
            {
                if (active)
                    undef_macro(p + 5);
            }
            else if (strncmp(p, "ifdef", 5) == 0 &&
                     isspace((unsigned char)p[5]))
            {
                int condition = find_macro(trim(p + 5)) != -1;

                if (level >= MAX_CONDITIONS)
                {
                    free(line);
                    goto fail;
                }

                stack[level++] = (struct Condition){active, condition, 0};

                active = active && condition;
            }
            else if (strncmp(p, "ifndef", 6) == 0 &&
                     isspace((unsigned char)p[6]))
            {
                int condition = find_macro(trim(p + 6)) == -1;

                if (level >= MAX_CONDITIONS)
                {
                    free(line);
                    goto fail;
                }

                stack[level++] = (struct Condition){active, condition, 0};

                active = active && condition;
            }
            else if (strncmp(p, "if", 2) == 0 &&
                     isspace((unsigned char)p[2]))
            {
                int condition = check_condition(p + 2);

                if (level >= MAX_CONDITIONS)
                {
                    free(line);
                    goto fail;
                }

                stack[level++] = (struct Condition){active, condition, 0};

                active = active && condition;
            }
            else if (strcmp(p, "else") == 0)
            {
                if (level > 0 && !stack[level - 1].else_used)
                {
                    stack[level - 1].else_used = 1;

                    active = stack[level - 1].parent &&
                             !stack[level - 1].condition;
                }
            }
            else if (strcmp(p, "endif") == 0)
            {
                if (level > 0)
                {
                    active = stack[level - 1].parent;
                    level--;
                }
            }
            else if (active)
            {
                output = append(output, line);

                if (end)
                    output = append(output, "\n");
            }
        }
        else if (active)
        {
            char *expanded = expand_macros(line, 0);

            if (expanded == NULL)
            {
                free(line);
                goto fail;
            }

            output = append(output, expanded);

            free(expanded);

            if (end)
                output = append(output, "\n");
        }

        free(line);

        if (output == NULL && active)
            goto fail;

        start = end ? end + 1 : start + len;
    }

    if (output == NULL)
        output = calloc(1, 1);

    return output;

fail:
    free(output);
    return NULL;
}

