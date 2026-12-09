/*Author: Abdoul Malik Salifou Abdoulaye
*Exercise: Unit converter Lab-2
Description: Implement three conversion of your choice.And compare a the result of a floating-point division and an integer.
*In this exercise I went for inches to centimeter, miles to kilometers and yards to meters and ever conversions stays at 2 decimals
*/
#include <stdio.h>
double inches_to_centimeters(double inches);

double miles_to_kilometers(double miles);

double yards_to_meters(double yards);

//conversion from inches to centimeters//
double inches_to_centimeters(double inches)
{
  double centimeters = inches*2.54;
  return centimeters;
}

//conversion from miles to kilometers//
double miles_to_kilometers(double miles)
{
  double kilometers = miles*1.60;
  return kilometers;
}

//conversion from yards to meters//
double yards_to_meters(double yards)
{
  double meters = yards*0.91;
  return meters;
}

int main(void)

{

//the difference between a floating_point and an integer is the printed value. One prints 3.50 (floating_point) and the other one prints 3 (integer_value)//
int integer_value = 7 / 2;
double floating_point = 7.0 / 2;

printf("Integer division: %d\n", integer_value);
printf("Floating point division: %.2f\n", floating_point);
 double inches, miles, yards;
   printf("Enter inches:\n");
if (scanf("%lf", &inches) != 1 || inches < 0) {
    printf("Enter a positive number.\n");
    return 0;
}

printf("Enter miles:\n");
if (scanf("%lf", &miles) != 1 || miles < 0) {
    printf("Enter a positive number.\n");
    return 0;
}

printf("Enter yards:\n");
if (scanf("%lf", &yards) != 1 || yards < 0) {
    printf("Enter a positive number.\n");
    return 0;
}

//print the output//
printf("conversion in cm: %.2f\n",  inches_to_centimeters(inches));
printf("Conversion in miles: %.2f\n", miles_to_kilometers(miles));
printf("Conversion in yards: %.2f\n",  yards_to_meters(yards));
return 0;


}
