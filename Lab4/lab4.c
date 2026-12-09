/*Author:Abdoul Malik Salifou Abdoualye
*Exercise: Grading statistics (lab4)
*Description: this purpose of the exercise is to create a lab a program able to compute the mean, the minimum and maximum value and the median of an array of number entered once the program is running.
*/
#include<stdio.h>
#include<stdlib.h>

#define GRADES_MINIMUM 0.0
#define GRADES_MAXIMUM 100.0

double compute_mean (const double*grades, int count);
double compute_min(const double*grades, int count);
double compute_max(const double*grades, int count);
void sort_grades(double*grades,int count);
double compute_median(const double*sorted_grades, int count);

//sort the grades so we can compute the median//
void sort_grades(double*grades, int count)
{
    for (int i = 0; i < count - 1; i++)
    {
        for (int j = i + 1; j < count; j++)
        {
            if (grades[i] > grades[j])
            {
                double temp = grades[i];
                grades[i] = grades[j];
                grades[j] = temp;
            }
        }
    }
}

// Compute median
double compute_median(const double *grades, int count)
{
    if (count % 2 == 1)
    {
        return grades[count / 2];
    }
    else
    {
        return (grades[count / 2 - 1] +
                grades[count / 2]) / 2.0;
    }
}

// Compute mean
double compute_mean(const double *grades, int count)
{
    double sum = 0.0;

    for (int i = 0; i < count; i++)
    {
        sum = sum + grades[i];
    }

    return sum / count;
}

// Compute maximum
double compute_max(const double *grades, int count)
{
    double max = grades[0];

    for (int i = 1; i < count; i++)
    {
        if (grades[i] > max){
            max = grades[i];}
    }

    return max;
}

// Compute minimum
double compute_min(const double *grades, int count)
{
    double min = grades[0];

    for (int i = 1; i < count; i++)
    {
        if (grades[i] < min)
        {
            min = grades[i];}
    }

    return min;
}


int main(void)
{
    int count;

    printf("Enter the number of grades:\n ");
    scanf("%d", &count);

    double grades[count];

    printf("Enter the grades:\n");

    for (int i = 0; i < count; i++)
    {
        scanf("%lf", &grades[i]);
    }



    // Display results//
    printf("Mean: %.2f\n", compute_mean(grades, count));
sort_grades(grades, count);
    printf("Median: %.2f\n", compute_median(grades, count));
    printf("Maximum: %.2f\n", compute_max(grades, count));
    printf("Minimum: %.2f\n", compute_min(grades, count));

    return 0;
}
