#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Puzzle
{
    const char *word[8];
    size_t len[8];
    size_t width;
    int n;
    int digit[26];
    int leading[26];
    int used[10];
    int letters[10];
    int count;
};

static const char *skip_spaces(const char *s)
{
    while (isspace((unsigned char)*s))
        s++;
    return s;
}

static int parse(const char *s, struct Puzzle *p)
{
    int right = 0;

    for (int i = 0; i < 26; i++)
        p->digit[i] = -1;

    while (p->n < 8)
    {
        s = skip_spaces(s);
        const char *start = s;
        while (*s >= 'A' && *s <= 'Z')
        {
            int letter = *s - 'A';
            if (p->digit[letter] == -1)
            {
                if (p->count == 10)
                    return 0;
                p->letters[p->count++] = letter;
                p->digit[letter] = -2;
            }
            s++;
        }

        size_t len = (size_t)(s - start);
        if (len == 0)
            return 0;
        if (len > 1)
            p->leading[*start - 'A'] = 1;
        if (len > p->width)
            p->width = len;
        p->word[p->n] = start;
        p->len[p->n++] = len;

        s = skip_spaces(s);
        if (right)
        {
            for (int i = 0; i < p->count; i++)
                p->digit[p->letters[i]] = -1;
            return *s == '\0';
        }
        if (*s == '=' && p->n >= 2 && p->n <= 7)
            right = 1;
        else if (*s != '+')
            return 0;
        s++;
    }
    return 0;
}

static int check(const struct Puzzle *p)
{
    int carry = 0;
    int right = p->n - 1;

    for (size_t col = 0; col < p->width; col++)
    {
        int sum = carry;
        for (int i = 0; i < right; i++)
        {
            if (col < p->len[i])
                sum += p->digit[p->word[i][p->len[i] - 1 - col] - 'A'];
        }

        int digit = 0;
        if (col < p->len[right])
            digit = p->digit[p->word[right][p->len[right] - 1 - col] - 'A'];
        if (sum % 10 != digit)
            return 0;
        carry = sum / 10;
    }
    return carry == 0;
}

static int search(struct Puzzle *p, int i)
{
    if (i == p->count)
        return check(p);

    int letter = p->letters[i];
    for (int d = p->leading[letter]; d < 10; d++)
    {
        if (p->used[d])
            continue;
        p->digit[letter] = d;
        p->used[d] = 1;
        if (search(p, i + 1))
            return 1;
        p->digit[letter] = -1;
        p->used[d] = 0;
    }
    return 0;
}

/* The caller frees the returned string. NULL means no answer. */
char *solve(const char *s)
{
    struct Puzzle p = {0};
    if (!parse(s, &p) || !search(&p, 0))
        return NULL;

    char *ans = malloc(strlen(s) + 1);
    if (ans == NULL)
        return NULL;
    strcpy(ans, s);
    for (char *c = ans; *c != '\0'; c++)
    {
        if (*c >= 'A' && *c <= 'Z')
            *c = (char)('0' + p.digit[*c - 'A']);
    }
    return ans;
}

/* 1: line read, 0: end of file, -1: read or allocation error. */
static int read_line(FILE *file, char **line, size_t *cap)
{
    size_t len = 0;
    int c;

    while ((c = fgetc(file)) != EOF && c != '\n')
    {
        if (len + 1 >= *cap)
        {
            if (*cap > (size_t)-1 / 2)
                return -1;
            size_t new_cap = *cap ? *cap * 2 : 128;
            char *buf = realloc(*line, new_cap);
            if (buf == NULL)
                return -1;
            *line = buf;
            *cap = new_cap;
        }
        (*line)[len++] = (char)c;
    }
    if (ferror(file))
        return -1;
    if (len == 0 && c == EOF)
        return 0;
    if (len != 0 && (*line)[len - 1] == '\r')
        len--;
    if (*line != NULL)
        (*line)[len] = '\0';
    return 1;
}

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        fprintf(stderr, "Usage: %s puzzles.txt\n", argv[0]);
        return 1;
    }

    FILE *file = fopen(argv[1], "r");
    if (file == NULL)
    {
        perror(argv[1]);
        return 1;
    }

    char *line = NULL;
    size_t cap = 0;
    size_t num = 0;
    int status;
    int res = 0;
    while ((status = read_line(file, &line, &cap)) > 0)
    {
        num++;
        if (line == NULL || *skip_spaces(line) == '\0')
            continue;

        char *ans = solve(line);
        if (ans == NULL)
        {
            fprintf(stderr, "Line %zu: no answer\n", num);
            res = 1;
        }
        else
        {
            puts(ans);
            free(ans);
        }
    }

    if (status < 0)
    {
        fprintf(stderr, "Cannot read input\n");
        res = 1;
    }
    free(line);
    fclose(file);
    return res;
}
