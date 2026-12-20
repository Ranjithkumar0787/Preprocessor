
#include "analyzer.h"
#include <stdlib.h>
#include <string.h>

char *remove_comments(const char *source)
{
    char *result;
    int i = 0, j = 0;
    int state = 0;

    if (source == NULL)
        return NULL;

    result = malloc(strlen(source) + 1);

    if (result == NULL)
        return NULL;

    while (source[i] != '\0')
    {
        if (state == 0)
        {
            if (source[i] == '"')
            {
                state = 1;
                result[j++] = source[i++];
            }
            else if (source[i] == '\'')
            {
                state = 2;
                result[j++] = source[i++];
            }
            else if (source[i] == '/' && source[i + 1] == '/')
            {
                state = 3;
                result[j++] = ' ';
                i += 2;
            }
            else if (source[i] == '/' && source[i + 1] == '*')
            {
                state = 4;
                result[j++] = ' ';
                i += 2;
            }
            else
            {
                result[j++] = source[i++];
            }
        }
        else if (state == 1 || state == 2)
        {
            result[j++] = source[i];

            if (source[i] == '\\' && source[i + 1] != '\0')
            {
                result[j++] = source[i + 1];
                i += 2;
            }
            else
            {
                if ((state == 1 && source[i] == '"') ||
                    (state == 2 && source[i] == '\''))
                    state = 0;

                i++;
            }
        }
        else if (state == 3)
        {
            if (source[i] == '\n')
            {
                result[j++] = '\n';
                state = 0;
            }

            i++;
        }
        else if (state == 4)
        {
            if (source[i] == '*' && source[i + 1] == '/')
            {
                result[j++] = ' ';
                state = 0;
                i += 2;
            }
            else
            {
                if (source[i] == '\n')
                    result[j++] = '\n';

                i++;
            }
        }
    }

    result[j] = '\0';

    return result;
}

