#include <stdio.h>
#include <math.h>

#define EPS 1e-9

int main()
{
    double a, b, c, H;
    double D, r1, r2;
    double roots[2];
    int count = 0, i;
    double chosen = -1;

    printf("Flood Warning Forecast System\n");

    printf("Enter a, b, c: ");
    scanf("%lf %lf %lf", &a, &b, &c);

    printf("Enter warning threshold H: ");
    scanf("%lf", &H);

    /* Threshold already reached at time zero */
    if (fabs(c - H) < EPS)
    {
        chosen = 0;

        printf("\nThreshold already reached at time zero.\n");
        printf("Chosen time: %.2f hours\n", chosen);
        printf("Provenance: h(0) = H\n");

        return 0;
    }

    /* Linear equation */
    if (fabs(a) < EPS)
    {
        if (fabs(b) < EPS)
        {
            printf("\nNo valid solution.\n");
            return 0;
        }

        r1 = (H - c) / b;

        if (r1 >= 0 && r1 <= 24)
        {
            chosen = r1;
            printf("\nAdmissible roots: 1\n");
            printf("Chosen time: %.2f hours\n", chosen);
            printf("Provenance: Linear equation\n");
        }
        else
        {
            printf("\nNo admissible root in [0,24].\n");
        }

        return 0;
    }

    /* Quadratic equation */
    D = b * b - 4 * a * (c - H);

    if (D < 0)
    {
        printf("\nNo real roots.\n");
        return 0;
    }

    if (fabs(D) < EPS)
    {
        r1 = -b / (2 * a);

        if (r1 >= 0 && r1 <= 24)
            roots[count++] = r1;
    }
    else
    {
        r1 = (-b - sqrt(D)) / (2 * a);
        r2 = (-b + sqrt(D)) / (2 * a);

        if (r1 >= 0 && r1 <= 24)
            roots[count++] = r1;

        if (r2 >= 0 && r2 <= 24)
            roots[count++] = r2;
    }

    if (count == 0)
    {
        printf("\nNo admissible roots in [0,24].\n");
    }
    else
    {
        /* Select earliest admissible root */
        chosen = roots[0];

        for (i = 1; i < count; i++)
        {
            if (roots[i] < chosen)
                chosen = roots[i];
        }

        printf("\nAdmissible roots: %d\n", count);

        for (i = 0; i < count; i++)
            printf("Root %d: %.2f hours\n", i + 1, roots[i]);

        printf("Earliest warning time: %.2f hours\n", chosen);
        printf("Provenance: Earliest admissible root\n");
    }

    return 0;
}
