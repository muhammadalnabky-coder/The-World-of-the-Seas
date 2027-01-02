#include "bsphere.h"
#include <math.h>
bsphere::bsphere(float x, float y, float z, float radius):
s_z(z),s_y(y),s_x(x),s_radius(radius)
{
}

bool bsphere::iscoll(bsphere s1, bsphere s2)
{
float x1 =s1.s_x;
float x2 = s2.s_x;
float y1 = s1.s_y;
float y2 = s2.s_y;
float z1 = s1.s_z;
float z2 = s2.s_z;

float sum = (x1 -x2)*(x1-x2) + (y1 - y2)*(y1 -y2) + (z1-z2)*(z1-z2);
float distance = sqrt(sum);

 if (distance <= (s1.s_radius + s2.s_radius)){
    return true ;
  }


    return false;
}

void  bsphere::setcenter(float x, float y, float z , float radius)
{
    this->s_x = x;
    this->s_y= y;
    this->s_z = z;
    this->s_radius=radius;

}
