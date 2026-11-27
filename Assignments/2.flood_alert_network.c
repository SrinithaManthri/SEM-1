#include <stdio.h>

#define MAX_SECTORS 20
#define MAX_RECORDS 100

#define NONE 0
#define AMBER 1
#define CRITICAL 2

int classifyAlert(int depth, int rise)
{
    if (depth >= 5 || rise >= 2)
        return CRITICAL;

    if (depth >= 3 || rise >= 1)
        return AMBER;

    return NONE;
}

const char *alertName(int level)
{
    if (level == CRITICAL)
        return "CRITICAL";

    if (level == AMBER)
        return "AMBER";

    return "NONE";
}

int main()
{
    int n, records, k;
    int sector, depth, rise;
    int highest[MAX_SECTORS] = {0};
    int i, alert, previous;

    printf("Flood Warning Network\n");

    printf("Enter number of sectors: ");
    scanf("%d", &n);

    printf("Enter number of records: ");
    scanf("%d", &records);

    printf("Enter policy change index (1-based): ");
    scanf("%d", &k);

    if (n <= 0 || n > MAX_SECTORS ||
        records <= 0 || records > MAX_RECORDS ||
        k < 1 || k > records)
    {
        printf("Invalid input.\n");
        return 1;
    }

    printf("\nEnter sector ID, depth, rise for each record.\n");
    printf("Sector IDs must be between 1 and %d.\n", n);
    printf("-1 represents missing readings.\n\n", n);

    for (i = 1; i <= records; i++)
    {
        printf("Record %d: ", i);
        scanf("%d %d %d", &sector, &depth, &rise);

        if (sector < 1 || sector > n ||
            depth < -1 || rise < -1)
        {
            printf("Invalid record. Program stopped.\n");
            return 1;
        }

        previous = highest[sector - 1];

        /* Classify the available readings */
        alert = classifyAlert(depth, rise);

        /* Policy change starts at record k */
        if (i >= k)
        {
            /* Missing readings must not lower an alert */
            if (depth == -1 && rise == -1)
                alert = previous;
        }

        /* Aggregate highest alert for sector */
        if (alert > highest[sector - 1])
            highest[sector - 1] = alert;

        printf("Record Alert: %s\n",
               alertName(alert));

        printf("Sector %d Highest Alert: %s\n\n",
               sector,
               alertName(highest[sector - 1]));
    }

    printf("\n--- FINAL SECTOR ALERTS ---\n");

    for (i = 0; i < n; i++)
    {
        printf("Sector %d: %s\n",
               i + 1,
               alertName(highest[i]));
    }

    return 0;
}
