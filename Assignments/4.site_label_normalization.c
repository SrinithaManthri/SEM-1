#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define CAPACITY 32

/* Remove leading, trailing and repeated spaces */
void normalize(const char original[], char normalized[])
{
    int i = 0, j = 0;
    int spacePending = 0;

    while (original[i] != '\0')
    {
        if (isspace((unsigned char)original[i]))
        {
            if (j > 0)
                spacePending = 1;
        }
        else
        {
            if (spacePending && j < CAPACITY - 1)
                normalized[j++] = ' ';

            spacePending = 0;

            if (j < CAPACITY - 1)
                normalized[j++] = original[i];
        }

        i++;
    }

    normalized[j] = '\0';
}

/* Append bounded alert suffix */
int appendAlert(char display[], const char suffix[])
{
    size_t len = strlen(display);
    size_t suffixLen = strlen(suffix);

    if (len + suffixLen >= CAPACITY)
        return 0;

    strcat(display, suffix);
    return 1;
}

/* Read a bounded line */
int readLine(char buffer[], size_t size)
{
    int ch;

    if (fgets(buffer, size, stdin) == NULL)
        return 0;

    if (strchr(buffer, '\n') != NULL)
    {
        buffer[strcspn(buffer, "\n")] = '\0';
    }
    else
    {
        ch = getchar();

        if (ch != '\n' && ch != EOF)
        {
            while (ch != '\n' && ch != EOF)
                ch = getchar();

            return -1; /* Input too long */
        }
    }

    return 1;
}

int main()
{
    char original1[CAPACITY];
    char original2[CAPACITY];
    char normalized1[CAPACITY];
    char normalized2[CAPACITY];
    char display1[CAPACITY];
    char display2[CAPACITY];

    int status;

    printf("Site Label Normalization System\n\n");

    printf("Enter first site label: ");
    status = readLine(original1, CAPACITY);

    if (status != 1)
    {
        printf("Invalid or oversized input.\n");
        return 1;
    }

    printf("Enter second site label: ");
    status = readLine(original2, CAPACITY);

    if (status != 1)
    {
        printf("Invalid or oversized input.\n");
        return 1;
    }

    /* Preserve original labels and create normalized copies */
    normalize(original1, normalized1);
    normalize(original2, normalized2);

    /* Reject blank labels */
    if (normalized1[0] == '\0' ||
        normalized2[0] == '\0')
    {
        printf("\nBlank site label detected.\n");
        return 1;
    }

    /* Copy normalized labels into display buffers */
    strcpy(display1, normalized1);
    strcpy(display2, normalized2);

    /* Compare complete normalized labels */
    if (strcmp(normalized1, normalized2) == 0)
        printf("\nBoth sites have matching normalized labels.\n");
    else
        printf("\nSite labels are different.\n");

    /* Add bounded alert suffix */
    if (appendAlert(display1, " [ALERT]"))
        printf("First display: %s\n", display1);
    else
        printf("First display: Suffix does not fit.\n");

    if (appendAlert(display2, " [ALERT]"))
        printf("Second display: %s\n", display2);
    else
        printf("Second display: Suffix does not fit.\n");

    /* Original input is never overwritten */
    printf("\n--- Original Labels ---\n");
    printf("First: %s\n", original1);
    printf("Second: %s\n", original2);

    return 0;
}
