#include <stdio.h>

#define MAX_HOURS 24

#define SUCCESS 0
#define INVALID_INPUT 1
#define NULL_POINTER 2

/* Structure for replaceable alert policies */
typedef struct
{
    int amberThreshold;
    int criticalThreshold;
} AlertPolicy;

/* 1. Independent validation function */
int validateData(const int data[], int n)
{
    int i, validCount = 0;

    if (data == NULL || n <= 0 || n > MAX_HOURS)
        return INVALID_INPUT;

    for (i = 0; i < n; i++)
    {
        if (data[i] >= 0)
            validCount++;
        else if (data[i] != -1)
            return INVALID_INPUT;
    }

    /* At least one valid reading is required */
    if (validCount == 0)
        return INVALID_INPUT;

    return SUCCESS;
}

/* 2. Peak detection function */
int findPeak(const int data[], int n, int *peakHour, int *peakValue)
{
    int i, maxValue = -1, maxHour = -1;

    if (data == NULL || peakHour == NULL ||
        peakValue == NULL || n <= 0)
        return NULL_POINTER;

    for (i = 0; i < n; i++)
    {
        if (data[i] >= 0 && data[i] > maxValue)
        {
            maxValue = data[i];
            maxHour = i;
        }
    }

    if (maxHour == -1)
        return INVALID_INPUT;

    /* Commit both peak outputs */
    *peakHour = maxHour;
    *peakValue = maxValue;

    return SUCCESS;
}

/* 3. Replaceable alert policy function */
int calculateAlert(int peakValue, AlertPolicy policy,
                   int *alertLevel)
{
    if (alertLevel == NULL)
        return NULL_POINTER;

    if (peakValue >= policy.criticalThreshold)
        *alertLevel = 2;
    else if (peakValue >= policy.amberThreshold)
        *alertLevel = 1;
    else
        *alertLevel = 0;

    return SUCCESS;
}

/* 4. Combined computation function */
int processSector(const int data[], int n,
                  AlertPolicy policy,
                  int *resultPeakHour,
                  int *resultAlertLevel)
{
    int localPeakHour, localPeakValue;
    int localAlertLevel;
    int status;

    if (resultPeakHour == NULL ||
        resultAlertLevel == NULL ||
        resultPeakHour == resultAlertLevel)
        return NULL_POINTER;

    /* Validate first */
    status = validateData(data, n);

    if (status != SUCCESS)
        return status;

    /* Detect peak using local storage */
    status = findPeak(data, n,
                      &localPeakHour,
                      &localPeakValue);

    if (status != SUCCESS)
        return status;

    /* Calculate alert using selected policy */
    status = calculateAlert(localPeakValue,
                            policy,
                            &localAlertLevel);

    if (status != SUCCESS)
        return status;

    /* Commit both outputs together after success */
    *resultPeakHour = localPeakHour;
    *resultAlertLevel = localAlertLevel;

    return SUCCESS;
}

/* Alert level display */
const char *alertName(int level)
{
    if (level == 2)
        return "CRITICAL";
    if (level == 1)
        return "AMBER";
    return "NORMAL";
}

int main()
{
    int sectors, hours, i, j, status;
    int peakHour, alertLevel;

    int rainfall[MAX_HOURS];

    /* Example old and new policies */
    AlertPolicy oldPolicy = {10, 20};
    AlertPolicy newPolicy = {15, 30};

    printf("Peak Detection and Alert System\n");

    printf("Enter number of sectors: ");
    scanf("%d", &sectors);

    printf("Enter number of hours per sector (max 24): ");
    scanf("%d", &hours);

    if (sectors <= 0 || hours <= 0 ||
        hours > MAX_HOURS)
    {
        printf("Invalid dimensions.\n");
        return 1;
    }

    for (i = 0; i < sectors; i++)
    {
        printf("\nSector %d\n", i + 1);

        for (j = 0; j < hours; j++)
        {
            printf("Hour %d rainfall: ", j);
            scanf("%d", &rainfall[j]);
        }

        /* Each sector gets independent result storage */
        peakHour = -1;
        alertLevel = -1;

        /* Select policy */
        if (i < sectors / 2)
            status = processSector(rainfall, hours,
                                  oldPolicy,
                                  &peakHour,
                                  &alertLevel);
        else
            status = processSector(rainfall, hours,
                                  newPolicy,
                                  &peakHour,
                                  &alertLevel);

        if (status == SUCCESS)
        {
            printf("\nPeak Hour: %d\n", peakHour);
            printf("Alert Level: %s\n",
                   alertName(alertLevel));
        }
        else
        {
            printf("\nInvalid sector data.\n");
        }
    }

    return 0;
}
