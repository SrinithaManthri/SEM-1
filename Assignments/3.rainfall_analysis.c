#include <stdio.h>

#define MAX 8
#define TOP 3

int main()
{
    int rainfall[MAX][MAX];
    int total[MAX];
    int valid[MAX];
    int rank[MAX];
    int sectors, hours;
    int i, j, count = 0;
    int temp, pos;

    printf("Rainfall Sector Analysis\n");

    printf("Enter number of sectors (max 8): ");
    scanf("%d", &sectors);

    printf("Enter number of hours (max 8): ");
    scanf("%d", &hours);

    if (sectors < 1 || sectors > MAX ||
        hours < 1 || hours > MAX)
    {
        printf("Invalid matrix size.\n");
        return 1;
    }

    /* Input rainfall matrix */
    printf("\nEnter rainfall values (-1 for missing):\n");

    for (i = 0; i < sectors; i++)
    {
        printf("Sector %d: ", i + 1);

        for (j = 0; j < hours; j++)
        {
            scanf("%d", &rainfall[i][j]);

            if (rainfall[i][j] < -1)
            {
                printf("Invalid rainfall value.\n");
                return 1;
            }
        }
    }

    /* Calculate valid totals */
    for (i = 0; i < sectors; i++)
    {
        total[i] = 0;
        valid[i] = 0;

        for (j = 0; j < hours; j++)
        {
            if (rainfall[i][j] != -1)
            {
                total[i] += rainfall[i][j];
                valid[i] = 1;
            }
        }
    }

    /* Display sector totals */
    printf("\n--- Sector Rainfall Totals ---\n");

    for (i = 0; i < sectors; i++)
    {
        if (valid[i])
            printf("Sector %d: %d\n", i + 1, total[i]);
        else
            printf("Sector %d: No valid total\n", i + 1);
    }

    /* Create ranking list of eligible sectors */
    for (i = 0; i < sectors; i++)
    {
        if (valid[i])
            rank[count++] = i;
    }

    /* Selection sort ranking indices only */
    for (i = 0; i < count - 1; i++)
    {
        pos = i;

        for (j = i + 1; j < count; j++)
        {
            if (total[rank[j]] > total[rank[pos]] ||
                (total[rank[j]] == total[rank[pos]] &&
                 rank[j] < rank[pos]))
            {
                pos = j;
            }
        }

        temp = rank[i];
        rank[i] = rank[pos];
        rank[pos] = temp;
    }

    /* Display first three ranks */
    printf("\n--- Top 3 Rainfall Sectors ---\n");

    if (count == 0)
    {
        printf("No eligible sectors to rank.\n");
    }
    else
    {
        int limit = count < TOP ? count : TOP;

        for (i = 0; i < limit; i++)
        {
            printf("Rank %d: Sector %d - Total %d\n",
                   i + 1,
                   rank[i] + 1,
                   total[rank[i]]);
        }
    }

    return 0;
}
