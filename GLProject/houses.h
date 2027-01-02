
#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <GLFW/glfw3.h>
#include "Box.h"


class houses
{
private:
    


public:
glm::vec3 pos ;
 glm::vec3 scale; 
  float r_f_tall;
houses(glm::vec3 pos , glm::vec3 scale , float r_f_tall);
    ~houses();

    void draw(GLuint sh, bool door=false,bool window=false );
};

houses::houses( glm::vec3 poss , glm::vec3 scalee , float r_f_talll):pos(poss),scale(scalee),r_f_tall(r_f_talll)
{
}

houses::~houses()
{
}


void houses::draw(GLuint sh , bool door , bool window){
Box base_wall(this->pos ,this->scale , glm::vec4(0.0f,0.0f,0.0f,1.0f));
base_wall.draw(sh);
Box opposite_wall(glm::vec3(this->pos.x , this->pos.y , this->pos.z + this->r_f_tall ) , this->scale , glm::vec4(0.0f,0.0f,0.0f,1.0f) );
opposite_wall.draw(sh);
if(!door || !window){


}

if(door){
float wall_t = (r_f_tall * 0.5f) - 1.0f;
float iz =  (this->scale.x * 0.5f);
Box right1_wall(glm::vec3(this->pos.x + iz   , this->pos.y , this->pos.z + (wall_t * 0.5)) ,glm::vec3(wall_t ,this->scale.y,this->scale.z ) , glm::vec4(0.0f,0.0f,0.0f,1.0f) );
Box right2_wall(glm::vec3(this->pos.x + iz , this->pos.y , opposite_wall.getpos().z - (wall_t*0.5)) ,glm::vec3(wall_t ,this->scale.y,this->scale.z ) , glm::vec4(0.0f,0.0f,0.0f,1.0f) );

right1_wall.rotate(glm::vec3(0.0f,90.0f,0.0f));
right2_wall.rotate(glm::vec3(0.0f,90.0f,0.0f));

right1_wall.draw(sh);
right2_wall.draw(sh);


}



}