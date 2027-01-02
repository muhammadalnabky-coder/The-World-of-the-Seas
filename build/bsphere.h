#pragma once


class bsphere
{
private:
    /* data */
    float s_x ; 
    float s_y ; 
    float s_z ;
    float s_radius;
public:
    bsphere(float x , float y , float z , float radius );

    

  bool iscoll( bsphere s1 ,bsphere s2 );
 void  setcenter(float x, float y, float z , float radius);

};






