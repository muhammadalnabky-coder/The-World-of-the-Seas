#pragma once 
#include "Box.h"
#include "Cylinder.h"
#include <GLFW/glfw3.h>
#include "bsphere.h"
class rocket
{
private:
  Box wing1;  
  Box wing2;  
  Box wing3;  

  Cylinder head ;
  Box launch_box ;
    Box car_body ;
    Box car_front;

    Box military;


  Cylinder tyre_1 ;
  Cylinder tyre_3 ;
  Cylinder tyre_2;
  Cylinder tyre_4;

   




public:

  Cylinder body ;
   glm::vec3 prevpostion;
   float  prevangel;
   
 bsphere bsphe;
   float angel =-90.0f;

    rocket(glm::vec3 pos = glm::vec3(0.0f));
void update();

   void launche(float speed );


      void reset();


    ~rocket();
    void draw(GLuint sh );
};

rocket::rocket(glm::vec3 pos):body(0.5f,0.5f , 5.0f , 36),head(0.0f,0.5f,1.0f , 36),wing1(glm::vec3(1.0f),glm::vec3(0.5f , 0.7f ,0.1f ),glm::vec4(1.0f,0.0f,0.0f,1.0f))
,wing2(glm::vec3(1.0f),glm::vec3(0.5f , 0.7f ,0.1f ),glm::vec4(1.0f,0.0f,0.0f,1.0f)),wing3(glm::vec3(1.0f),glm::vec3(0.5f , 0.7f ,0.1f ),glm::vec4(1.0f,0.0f,0.0f,1.0f))
,launch_box(glm::vec3(1.0f),glm::vec3(2.0f , 4.5f ,1.1f )),car_body(glm::vec3(1.0f),glm::vec3(8.0f , 0.2f ,2.0f )),car_front(glm::vec3(1.0f),glm::vec3(2.0f , 1.5f ,1.5f )),bsphe(0.0f,0.0f,0.0f,0.0f),tyre_1(0.5f,0.5f , 0.3f , 36),tyre_2(0.5f,0.5f , 0.3f , 36),tyre_3(0.5f,0.5f , 0.3f , 36)
,tyre_4(0.5f,0.5f , 0.3f , 36),military(glm::vec3(1.0f, 1.5f, 0.02f)) // العرض، الارتفاع، السماكة
{


  prevpostion = pos ;
body.setPosition(pos);
body.setColor(glm::vec4(0.55f,0.55f,0.55f,1.0f));
body.setRotation(glm::vec3(-90.0f , 0.0f ,0.0f));
head.setPosition(glm::vec3(0.0f ,(body.height * 0.5f)+0.5f , 0.0f ));
head.setColor(glm::vec4(1.0f,0.2f,0.0f,1.0f));
head.parentMatrix=body.getTransformMatrix();
wing1.setPosition(glm::vec3(0.5f,-((body.height*0.5) -1.0f), 0.0f));
wing1.parentMatrix=body.getTransformMatrix();
wing2.setPosition(glm::vec3(-0.5f,-((body.height*0.5) -1.0f), 0.0f));
wing2.parentMatrix=body.getTransformMatrix();
 bsphe.setcenter(pos.x,pos.y,pos.z ,(body.height*0.5 ));
launch_box.setPosition(0.0f ,0.2f, 0.0f);
launch_box.setColor(glm::vec4(0.294f ,0.325f , 0.125f,0.6f ));
launch_box.parentMatrix=body.getTransformMatrix();
car_body.setPosition(0.0f , 0.0f , -1.05f );
car_body.setRotation(glm::vec3(0.0f ,90.0f , 90.0f  ));
car_front.setTexture(car_body.loadTexture("./Textures/m.png"));
car_body.setTexture(car_body.loadTexture("./Textures/m.png"));
launch_box.setTexture(car_body.loadTexture("./Textures/m.png"));

car_body.parentMatrix = body.getTransformMatrix();
car_front.setPosition(0.0f , (body.height * 0.5f)+2.4f , -0.3f );
car_front.setRotation(glm::vec3(0.0f ,90.0f , 90.0f  ));



car_front.parentMatrix = body.getTransformMatrix();


tyre_1.setPosition(glm::vec3(0.8f , (body.height * 0.5f)+2.4f , -1.2f ));
tyre_1.setColor(glm::vec4(0.0f , 0.0f , 0.0f , 1.0f));
tyre_1.setRotation(glm::vec3(0.0f , 0.0f , -90.0f ));
tyre_1.parentMatrix = body.getTransformMatrix();

tyre_2.setPosition(glm::vec3( - 0.8f , (body.height * 0.5f)+2.4f , -1.2f ));
tyre_2.setColor(glm::vec4(0.0f , 0.0f , 0.0f , 1.0f));
tyre_2.setRotation(glm::vec3(0.0f , 0.0f , -90.0f ));
tyre_2.parentMatrix = body.getTransformMatrix();

tyre_3.setPosition(glm::vec3( - 0.9f , (body.height * 0.5f) -2.8f , -1.3f ));
tyre_3.setColor(glm::vec4(0.0f , 0.0f , 0.0f , 1.0f));
tyre_3.setRotation(glm::vec3(0.0f , 0.0f , -90.0f ));
tyre_3.parentMatrix = body.getTransformMatrix();


tyre_4.setPosition(glm::vec3(  0.9f , (body.height * 0.5f) -2.8f , -1.3f ));
tyre_4.setColor(glm::vec4(0.0f , 0.0f , 0.0f , 1.0f));
tyre_4.setRotation(glm::vec3(0.0f , 0.0f , -90.0f ));
tyre_4.parentMatrix = body.getTransformMatrix();

military.setPosition(glm::vec3(0.0f, 0.0f, 0.55f)); // الإزاحة عن مركز الأسطوانة
military.setTexture (military.loadTexture("./Textures/s.png")); // معرّف الصورة المحمّلة (PNG بدون خلفية)
military.alphaCutout = true;
military.parentMatrix=body.getTransformMatrix();


}


void rocket::update(){



this->body.setRotation(glm::vec3(this->angel,0.0f , 0.0f));

if (angel < -90.0f ) {angel=-90.0f;}
if (this->angel > 0.0f)  {angel = 0.0f ;}
head.parentMatrix=body.getTransformMatrix();
wing1.parentMatrix=body.getTransformMatrix();
wing2.parentMatrix=body.getTransformMatrix();
wing3.parentMatrix=body.getTransformMatrix();
launch_box.parentMatrix=body.getTransformMatrix();

}
void rocket::launche(float deltatime){

this->angel -= deltatime * 20.0f;
body.setRotation(glm::vec3(angel , 0.0f ,0.0f));
if (angel >= 360){angel = -360;}
float rad = glm::radians(angel);
body.position.y += cos(rad) * 70.0f *deltatime ;
body.position.z += sin(rad) * 70.0f * deltatime;
head.parentMatrix=body.getTransformMatrix();
wing1.parentMatrix=body.getTransformMatrix();
wing2.parentMatrix=body.getTransformMatrix();
wing3.parentMatrix=body.getTransformMatrix();
prevangel = angel ;
}



void rocket::reset(){

body.setPosition(prevpostion);
body.setRotation(glm::vec3( -90.0f,0.0f , 0.0f));

head.parentMatrix=body.getTransformMatrix();
wing1.parentMatrix=body.getTransformMatrix();
wing2.parentMatrix=body.getTransformMatrix();
wing3.parentMatrix=body.getTransformMatrix();
launch_box.parentMatrix=body.getTransformMatrix();


}


rocket::~rocket()
{
}
void rocket::draw(GLuint sh){
body.draw(sh);
head.draw(sh);
wing1.draw(sh);
wing2.draw(sh);
launch_box.draw(sh);
car_body.draw(sh);
car_front.draw(sh);
tyre_1.draw(sh);
tyre_2.draw(sh);
tyre_4.draw(sh);
tyre_3.draw(sh);

}