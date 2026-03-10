#include <iostream>
#include <stdio.h>
#include <cstdio>
#include <cstdlib>
/****************************************************************/
/* works on mac using freeglut and xquartz                      */
/* you can install freeglut using homebrew                      */
/* xquartz can be downloaded at http://xquartz.macosforge.org   */
/****************************************************************/
#include <GL/freeglut.h>
#include <jpeglib.h>
#include <jerror.h>
#include <cmath>
#include <vector>
#ifdef __WIN32
#pragma comment (lib, "jpeg.lib")
#endif
#define PI 3.14159265358979323846

const int sizeX = 1024;
const int sizeY = 1024;

bool ani = false;

float zoom = 3;
float smoothZoom = 3;
float ani_cycle = 0;
float ani_cos = 0;
float ani_sin = 0;

unsigned char image[sizeX*sizeY*3];
unsigned char texture[sizeX][sizeY][3];
unsigned char tex_back[sizeX/4][sizeY/4][3];
unsigned char tex_face[sizeX/4][sizeY/4][3];
unsigned char tex_face2[sizeX/4][sizeY/4][3];
unsigned char tex_foot[sizeX/4][sizeY/4][3];
unsigned char tex_ear[sizeX/4][sizeY/4][3];
unsigned char tex_tail[sizeX/4][sizeY/4][3];
unsigned char tex_blackShine[sizeX/4][sizeX/4][3];
unsigned char yellow_pixel[3] = {255,224,0};
unsigned char brown_pixel[3] = {88,39,0};

char presse;
int anglex=30,angley=20,x,y,xold,yold;

class Point{
    public :
	float x;
	float y;
	float z;
};

class Vector3{
public :
    Vector3(float xVal, float yVal, float zVal)
    : x(xVal), y(yVal), z(zVal){}

	float x;
	float y;
	float z;

    float DotProduct()
    {
        return x*x + y*y + z*z;
    }
    float DotProduct(Vector3 v)
    {
        return (x*v.x + y*v.y + z*v.z);
    }

    float EuclideanNorm()
    {
        return sqrt(DotProduct());
    }

    Vector3 operator+(const Vector3 &d)
    {
        return Vector3(x+d.x, y+d.y, z+d.z);
    }
    Vector3 operator-(const Vector3 &d)
    {
        return Vector3(x-d.x, y-d.y, z-d.z);
    }
    Vector3 operator*(const float &d)
    {
        return Vector3(d*x, d*y, d*z);
    }
};

class Mesh{
    public :
    std::vector<Point> points;
    Vector3 position = {0,0,0};
};

void idle();
void idleAnimation();
void affichage();
void clavier(unsigned char touche,int x,int y);
void arrows(int key, int x, int y);
void souris(int boutton, int etat,int x,int y);
void sourismouv(int x,int y);
void redim(int l,int h);
void loadJpegImage(char *fichier);
void Scale(Mesh &mesh, Vector3 scale);
void Center(Mesh &mesh);
void AssignTextures();
Mesh CreateCube();
void RenderCube(Mesh mesh);
Mesh CreateCylinder(float radiusBas, float radiusHaut, float hauteur, int NM, int NP);
void RenderCylinder(Mesh mesh, int NM, int NP);
Mesh CreateSphere(float radius, int NP, int NM);
void RenderSphere(Mesh mesh, int NM, int NP);
void CreateDirPushSphere(float radius, int NM, int NP, Vector3 deform, float r,float g,float b, Vector3 origin, Vector3 dir, float threshold);
void DirectionalPush(Mesh &mesh, Vector3 origin, Vector3 dir, float threshold);
void RadialPush(Mesh &mesh, Vector3 origin, float Xscalar, float Yscalar, float threshold);
void Flatten(Mesh &mesh, float height, bool topOrBottom);
float Clamp(float x, float lowerlimit, float upperlimit);
float Smoothstep (float edge0, float edge1, float x);
void SetImage();

int main(int argc,char **argv)

{
  /* Chargement de la texture */
  loadJpegImage("./pikachu.jpg");

  AssignTextures();

  /* Creation de la fenetre OpenGL */
  glutInit(&argc,argv);
  glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE | GLUT_DEPTH);
  glutInitWindowSize(1500,1500);
  glutCreateWindow("Texture JPEG");

  /* Initialisation de l'etat d'OpenGL */
  //glClearColor(1,0.6,0.5,0.0);
  glClearColor(0.2,0.4,0.2,0.0);
  glShadeModel(GL_FLAT);
  glEnable(GL_DEPTH_TEST);

  /* Mise en place de la projection perspective */
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  //gluPerspective(45.0,1,1.0,9.0);
  glMatrixMode(GL_MODELVIEW);

  /* Parametrage du placage de textures */
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,sizeX,sizeY,0,
	       GL_RGB,GL_UNSIGNED_BYTE,texture);
  glEnable(GL_TEXTURE_2D);

  /* Mise en place des fonctions de rappel */
  glutDisplayFunc(affichage);
  glutKeyboardFunc(clavier);
  glutSpecialFunc(arrows);
  glutMouseFunc(souris);
  glutMotionFunc(sourismouv);
  glutReshapeFunc(redim);
  glutIdleFunc(idle);
  /* Entree dans la boucle principale glut */
  glutMainLoop();
  return 0;
}

void idle()
{
    smoothZoom = smoothZoom + (zoom - smoothZoom) * 0.2;
    idleAnimation();
    glutPostRedisplay();
}

void idleAnimation()
{
    if (!ani)
    {
        ani_cycle += 0.05;
        ani_cycle = fmod(ani_cycle, 2*PI);
        ani_cos = cos(ani_cycle);
        ani_sin = sin(ani_cycle);
    }
    else
    {
        ani_cycle += 0.1;
        ani_cycle = fmod(ani_cycle, 2*PI);
        ani_cos = cos(ani_cycle);
        ani_sin = sin(ani_cycle);
    }
}

void affichage()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glShadeModel(GL_SMOOTH);

    gluPerspective(90.0,1,0.1,smoothZoom+5);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glEnable(GL_LIGHTING);

    GLfloat pos_source1[] = {-2, 1, -5.0, 1.0};
    GLfloat dif_1[] = {1.0, 0.5, 1.0, 1.0};

    glLightfv(GL_LIGHT1, GL_POSITION,pos_source1);
    glLightfv(GL_LIGHT1, GL_DIFFUSE,dif_1);
    glEnable(GL_LIGHT1);

    gluLookAt(0.0,0.0,smoothZoom,0.0,0.0,0.0,0.0,1.0,0.0);
    glRotatef(angley,1.0,0.0,0.0);
    glRotatef(anglex,0.0,1.0,0.0);

    glColor3f(1,1,1);


    glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE, GL_MODULATE);

    float ambientCol[] = {2,2,2,1};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambientCol);


    float solX = 1;
    float solY = 1;
    float solZ = 0;

    GLfloat dif_0[] = {1, 1, 1, 1.0};
    GLfloat spec_0[] = {0, 0, 0, 1.0};
    GLfloat position_sol[] = {solX, solY, solZ, 0};
    glLightfv(GL_LIGHT0, GL_DIFFUSE,dif_0);
    glLightfv(GL_LIGHT0, GL_SPECULAR,spec_0);
    glLightfv(GL_LIGHT0, GL_POSITION, position_sol);
    glEnable(GL_LIGHT0);



    glEnable(GL_NORMALIZE);
    glEnable(GL_AUTO_NORMAL);


    ///START

    glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,1,1,0,GL_RGB,GL_UNSIGNED_BYTE,yellow_pixel);

    //////////////////////////////////////////////////////////////////////HIPS
    glPushMatrix();
        Mesh Hips = CreateSphere(0.62, 64, 32);
        Scale(Hips, Vector3(1,0.5,0.7));
        DirectionalPush(Hips, Vector3(0,-0.5,0), Vector3(0,0.2,0), 0.9);
        glTranslatef(0,-0.52,0);
        Scale(Hips, Vector3(0.94,1,0.92));
        RenderSphere(Hips, 64, 32);
    glPopMatrix();

    glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,sizeX/4,sizeY/4,0,GL_RGB,GL_UNSIGNED_BYTE,tex_foot);

    //////////////////////////////////////////////////////////////////////FEET
    Mesh Foot = CreateSphere(0.5, 32, 16);
    Flatten(Foot, -0.05, 0);
    Foot.position = Vector3(0,0.2,-0.2);
    Center(Foot);
    Scale(Foot, Vector3(0.3,0.25,0.8));
    ///RIGHT FOOT
    glPushMatrix();
        glTranslatef(-0.35,-0.7,-0.05);
        glRotatef(-15,0,1,0);
        RenderSphere(Foot, 32, 16);
    glPopMatrix();
    ///LEFT FOOT
    glPushMatrix();
        glScalef(-1,1,1);
        glTranslatef(-0.35,-0.7,-0.05);
        glRotatef(-15,0,1,0);
        RenderSphere(Foot, 32, 16);
    glPopMatrix();

    glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,sizeX/4,sizeY/4,0,GL_RGB,GL_UNSIGNED_BYTE,tex_back);

    //////////////////////////////////////////////////////////////////////TORSO
    glPushMatrix();
        Mesh Torso = CreateCylinder(0.58, 0.34, 1, 64, 32);
        RadialPush(Torso, Vector3(0,-0.5,0), -0.05, -0.05, 0.05);
        RadialPush(Torso, Vector3(0,0.333,0), 0.12, 0.1, 0.5);
        RadialPush(Torso, Vector3(0,0.5,0), -0.05, -0.05, 0.05);
        Torso.position = Vector3(0, -0.5, 0);
        Center(Torso);
        Scale(Torso, Vector3(1,1,0.7));
        glTranslatef(0, -0.5 - ani_sin * 0.01, 0);
        glRotatef(ani_cos+1,1,0,0);
        glRotatef(-5*ani,0,0,1);
        RenderCylinder(Torso, 64, 32);
        glTranslatef(0, 0.5, 0);

        glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,1,1,0,GL_RGB,GL_UNSIGNED_BYTE,yellow_pixel);

        //////////////////////////////////////////////////////////////////////TAIL
        glPushMatrix();
            Mesh Tail = CreateCube();
            Scale(Tail, Vector3(0.5,1,2));
            DirectionalPush(Tail, Vector3(0,0.5,-1), Vector3(0,0.2,0), 1);
            DirectionalPush(Tail, Vector3(0,-0.5,-1), Vector3(0,-0.1,0), 1);
            Tail.position = {0,-0.5,1};
            Center(Tail);
            Scale(Tail, Vector3(0.1,0.1,0.1));
            glTranslatef(0,-0.4,-0.35);
            glRotatef(-70,0,1,0);
            glPushMatrix();
                glScalef(1.01,1.5,1.5);
                glTranslatef(0,0.07,-0.07);
                glRotatef(5, 1,0,0);
                glPushMatrix();
                    glScalef(1.01,1.5,1.5);
                    glTranslatef(0,0.07,-0.07);
                    glRotatef(5, 1,0,0);
                    glPushMatrix();
                        glScalef(1.01,1.5,1.5);
                        glTranslatef(0,0.07,-0.07);
                        glRotatef(5, 1,0,0);
                        RenderCube(Tail);
                    glPopMatrix();
                    RenderCube(Tail);
                glPopMatrix();
                glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,sizeX/4,sizeY/4,0,GL_RGB,GL_UNSIGNED_BYTE,tex_tail);
                RenderCube(Tail);
            glPopMatrix();
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,1,1,0,GL_RGB,GL_UNSIGNED_BYTE,brown_pixel);
            RenderCube(Tail);
        glPopMatrix();

        if(!ani)
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,sizeX/4,sizeY/4,0,GL_RGB,GL_UNSIGNED_BYTE,tex_face);
        else
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,sizeX/4,sizeY/4,0,GL_RGB,GL_UNSIGNED_BYTE,tex_face2);

        //////////////////////////////////////////////////////////////////////HEAD
        glPushMatrix();
            Mesh Head = CreateSphere(1, 64, 32);
            RadialPush(Head, Vector3(0,0.2,0), -0.16, -0.16, 0.7);
            Scale(Head, Vector3(0.5,0.5,0.5));
            glTranslatef(0,0.8,0.05);
            glRotatef(-5*ani,0,0,1);
            RenderSphere(Head, 64, 32);

            glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,sizeX/4,sizeY/4,0,GL_RGB,GL_UNSIGNED_BYTE,tex_blackShine);

            /////////////////////////////////////////////////////////////////NOSE
            Mesh Nose = CreateSphere(1, 32, 16);
            Scale(Nose, Vector3(1,0.5,0.5));
            DirectionalPush(Nose, Vector3(0,-0.8,0), Vector3(0,-0.7,0), 2);
            Scale(Nose, Vector3(0.02,0.02,0.02));
            glPushMatrix();
                glTranslatef(0,-0.05,0.46);
                RenderSphere(Nose, 32, 16);
            glPopMatrix();

            /////////////////////////////////////////////////////////////////EYES
            Mesh Eye = CreateSphere(1,16,8);
            Scale(Eye, Vector3(0.09,0.09,0.04));
            ///RIGHT EYE
            glPushMatrix();
                glTranslatef(-0.22,0.05,0.36);
                glRotatef(-20,0,1,0);
                glRotatef(-10,1,0,0);
                RenderSphere(Eye, 16, 8);
            glPopMatrix();
            ///LEFT EYE
            glPushMatrix();
                glScalef(-1,1,1);
                glTranslatef(-0.22,0.05,0.36);
                glRotatef(-20,0,1,0);
                glRotatef(-10,1,0,0);
                RenderSphere(Eye, 16, 8);
            glPopMatrix();

            glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,sizeX/4,sizeY/4,0,
            GL_RGB,GL_UNSIGNED_BYTE,tex_ear);

            //////////////////////////////////////////////////////////////////////EARS
            Mesh Ear = CreateSphere(1, 64, 32);
            Scale(Ear, Vector3(0.25,1,0.25));
            Ear.position = Vector3(0,-0.6,0);
            Center(Ear);
            Scale(Ear, Vector3(0.3,0.45,0.5));
            ///RIGHT EAR
            glPushMatrix();
                glTranslatef(-0.28,0.4,0);
                glRotatef(-120 + 40*ani,0,1,0);
                glRotatef(20 -40*ani,1,0,0);
                RenderSphere(Ear, 64, 32);
            glPopMatrix();
            ///LEFT EAR
            glPushMatrix();
                glScalef(-1,1,1);
                glTranslatef(-0.28,0.4,0);
                glRotatef(-120 + 40*ani,0,1,0);
                glRotatef(20 +90*ani,1,0,0);
                RenderSphere(Ear, 64, 32);
            glPopMatrix();
        glPopMatrix();

        //////////////////////////////////////////////////////////////////////ARMS & FINGERS
        Mesh Arm = CreateSphere(0.5, 32, 16);
        Scale(Arm, Vector3(0.4,1,0.4));
        DirectionalPush(Arm, Vector3(0,0.5,0), Vector3(0,-0.15,0), 0.45);
        DirectionalPush(Arm, Vector3(0,-0.5,0), Vector3(0,0.05,0), 0.45);
        Arm.position = Vector3(0,0.2,0);
        Center(Arm);

        glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,1,1,0,GL_RGB,GL_UNSIGNED_BYTE,yellow_pixel);

        Mesh Finger = CreateCylinder(0, 1, 1.5, 16, 8);
        Finger.position = Vector3(0,0.6,0);
        Center(Finger);
        Scale(Finger,Vector3(0.05,0.05,0.05));

        ///RIGHT ARM
        glPushMatrix();
            glTranslatef(-0.35,0.4,0.02);

            glRotatef(-30 + 50*ani,1,0,0);
            glRotatef(5 - 150*ani + ani_sin*ani*5,0,0,1);
            glRotatef(60 - 160*ani,0,1,0);

            RenderSphere(Arm, 32, 16);

        ///RIGHT FINGERS
            glPushMatrix();
                glTranslatef(0.07,-0.54,0.08);
                glRotatef(-40,1,0,0);
                glRotatef(20,0,0,1);

                RenderCylinder(Finger,16,8);
            glPopMatrix();

            glTranslatef(0.00,-0.59,-0.0666);
            glPushMatrix();
                glRotatef(20,1,0,0);
                RenderCylinder(Finger,16,8);
            glPopMatrix();
            glTranslatef(-0.02,-0.015,0.0444);
            glPushMatrix();
                glRotatef(6.666,1,0,0);
                RenderCylinder(Finger,16,8);
            glPopMatrix();
            glTranslatef(0,0,0.0444);
            glPushMatrix();
                glRotatef(-6.666,1,0,0);
                RenderCylinder(Finger,16,8);
            glPopMatrix();
            glTranslatef(0.02,0.015,0.0444);
            glPushMatrix();
                glRotatef(-20,1,0,0);
                RenderCylinder(Finger,16,8);
            glPopMatrix();
        glPopMatrix();

        ///LEFT ARM
        glPushMatrix();
            glScalef(-1,1,1);
            glTranslatef(-0.35,0.4,0.02);

            glRotatef(-30,1,0,0);
            glRotatef(5 - 80*ani + ani_cos*ani*3,0,0,1);
            glRotatef(60 - 100*ani,0,1,0);

            RenderSphere(Arm, 32, 16);

            ///LEFT FINGERS
            glPushMatrix();
                glTranslatef(0.07,-0.54,0.08);
                glRotatef(-40,1,0,0);
                glRotatef(20,0,0,1);
                RenderCylinder(Finger,16,8);
            glPopMatrix();

            glTranslatef(0.00,-0.59,-0.0666);
            glPushMatrix();
                glRotatef(20,1,0,0);
                RenderCylinder(Finger,16,8);
            glPopMatrix();
            glTranslatef(-0.02,-0.015,0.0444);
            glPushMatrix();
                glRotatef(6.666,1,0,0);
                RenderCylinder(Finger,16,8);
            glPopMatrix();
            glTranslatef(0,0,0.0444);
            glPushMatrix();
                glRotatef(-6.666,1,0,0);
                RenderCylinder(Finger,16,8);
            glPopMatrix();
            glTranslatef(0.02,0.015,0.0444);
            glPushMatrix();
                glRotatef(-20,1,0,0);
                RenderCylinder(Finger,16,8);
            glPopMatrix();
        glPopMatrix();
    glPopMatrix();

    glDisable(GL_LIGHTING);

    ///END

    //Repère
    //axe x en rouge
    glBegin(GL_LINES);
        glColor3f(1.0,0.0,0.0);
    	glVertex3f(0.0,0.0,0.0);
    	glVertex3f(1.0,0.0,0.0);
    glEnd();
    //axe des y en vert
    glBegin(GL_LINES);
    	glColor3f(0.0,1.0,0.0);
    	glVertex3f(0.0,0.0,0.0);
    	glVertex3f(0.0,1.0,0.0);
    glEnd();
    //axe des z en bleu
    glBegin(GL_LINES);
    	glColor3f(0.0,0.0,1.0);
    	glVertex3f(0.0,0.0,0.0);
    	glVertex3f(0.0,0.0,1.0);
    glEnd();

    glColor3f(1.0,1.0,1.0);

    glFlush();

    glutSwapBuffers();
}

void Scale(Mesh &mesh, Vector3 scale)
{
    for(Point &p : mesh.points)
    {
        p.x *= scale.x;
        p.y *= scale.y;
        p.z *= scale.z;
    }
}

void Center(Mesh &mesh)
{
    for(Point &p : mesh.points)
    {
        p.x -= mesh.position.x;
        p.y -= mesh.position.y;
        p.z -= mesh.position.z;
    }
    mesh.position = {0,0,0};
}

Mesh CreateCube()
{
    Mesh mesh;
    Point points[8] = {
    -0.5,0.5,0.5,
    0.5,0.5,0.5,
    0.5,-0.5,0.5,
    -0.5,-0.5,0.5,
    -0.5,0.5,-0.5,
    0.5,0.5,-0.5,
    0.5,-0.5,-0.5,
    -0.5,-0.5,-0.5
    };
    for (Point p : points)
        mesh.points.push_back(p);
    return mesh;
}

void RenderCube(Mesh mesh)
{
glEnable(GL_TEXTURE_2D);

    glBegin(GL_POLYGON);
    glNormal3f(0,0,1);
    glTexCoord2f(0,0.9);   glVertex3f(mesh.points[3].x,mesh.points[3].y,mesh.points[3].z);
    glTexCoord2f(0,1);   glVertex3f(mesh.points[0].x,mesh.points[0].y,mesh.points[0].z);
    glTexCoord2f(1,1);   glVertex3f(mesh.points[1].x,mesh.points[1].y,mesh.points[1].z);
    glTexCoord2f(1,0.9);   glVertex3f(mesh.points[2].x,mesh.points[2].y,mesh.points[2].z);
    glEnd();

    glBegin(GL_POLYGON);
    glNormal3f(0,1,0);
    glTexCoord2f(0.333,1);   glVertex3f(mesh.points[0].x,mesh.points[0].y,mesh.points[0].z);
    glTexCoord2f(0.333,0);   glVertex3f(mesh.points[4].x,mesh.points[4].y,mesh.points[4].z);
    glTexCoord2f(0.666,0);   glVertex3f(mesh.points[5].x,mesh.points[5].y,mesh.points[5].z);
    glTexCoord2f(0.666,1);   glVertex3f(mesh.points[1].x,mesh.points[1].y,mesh.points[1].z);
    glEnd();

    glBegin(GL_POLYGON);
    glNormal3f(1,0,0);
    glTexCoord2f(0,1);   glVertex3f(mesh.points[1].x,mesh.points[1].y,mesh.points[1].z);
    glTexCoord2f(0,0);   glVertex3f(mesh.points[5].x,mesh.points[5].y,mesh.points[5].z);
    glTexCoord2f(1,0);   glVertex3f(mesh.points[6].x,mesh.points[6].y,mesh.points[6].z);
    glTexCoord2f(1,1);   glVertex3f(mesh.points[2].x,mesh.points[2].y,mesh.points[2].z);
    glEnd();

    glBegin(GL_POLYGON);
    glNormal3f(0,-1,0);
    glTexCoord2f(0.333,1);   glVertex3f(mesh.points[2].x,mesh.points[2].y,mesh.points[2].z);
    glTexCoord2f(0.333,0);   glVertex3f(mesh.points[6].x,mesh.points[6].y,mesh.points[6].z);
    glTexCoord2f(0.666,0);   glVertex3f(mesh.points[7].x,mesh.points[7].y,mesh.points[7].z);
    glTexCoord2f(0.666,1);   glVertex3f(mesh.points[3].x,mesh.points[3].y,mesh.points[3].z);
    glEnd();

    glBegin(GL_POLYGON);
    glNormal3f(-1,0,0);
    glTexCoord2f(0,1);   glVertex3f(mesh.points[3].x,mesh.points[3].y,mesh.points[3].z);
    glTexCoord2f(0,0);   glVertex3f(mesh.points[7].x,mesh.points[7].y,mesh.points[7].z);
    glTexCoord2f(1,0);   glVertex3f(mesh.points[4].x,mesh.points[4].y,mesh.points[4].z);
    glTexCoord2f(1,1);   glVertex3f(mesh.points[0].x,mesh.points[0].y,mesh.points[0].z);
    glEnd();

    glBegin(GL_POLYGON);
    glNormal3f(0,0,-1);
    glTexCoord2f(0,0);   glVertex3f(mesh.points[4].x,mesh.points[4].y,mesh.points[4].z);
    glTexCoord2f(0,0);   glVertex3f(mesh.points[7].x,mesh.points[7].y,mesh.points[7].z);
    glTexCoord2f(0,0);   glVertex3f(mesh.points[6].x,mesh.points[6].y,mesh.points[6].z);
    glTexCoord2f(0,0);   glVertex3f(mesh.points[5].x,mesh.points[5].y,mesh.points[5].z);
    glEnd();
/*
    glBegin(GL_POLYGON);
    glNormal3f(-1,-1,1);
    glTexCoord2f(0,0.9);   glVertex3f(mesh.points[3].x,mesh.points[3].y,mesh.points[3].z);
    glNormal3f(-1,1,1);
    glTexCoord2f(0,1);   glVertex3f(mesh.points[0].x,mesh.points[0].y,mesh.points[0].z);
    glNormal3f(1,1,1);
    glTexCoord2f(1,1);   glVertex3f(mesh.points[1].x,mesh.points[1].y,mesh.points[1].z);
    glNormal3f(1,-1,1);
    glTexCoord2f(1,0.9);   glVertex3f(mesh.points[2].x,mesh.points[2].y,mesh.points[2].z);
    glEnd();

    glBegin(GL_POLYGON);
    glNormal3f(-1,1,1);
    glTexCoord2f(0.333,1);   glVertex3f(mesh.points[0].x,mesh.points[0].y,mesh.points[0].z);
    glNormal3f(-1,1,-1);
    glTexCoord2f(0.333,0);   glVertex3f(mesh.points[4].x,mesh.points[4].y,mesh.points[4].z);
    glNormal3f(1,1,-1);
    glTexCoord2f(0.666,0);   glVertex3f(mesh.points[5].x,mesh.points[5].y,mesh.points[5].z);
    glNormal3f(1,1,1);
    glTexCoord2f(0.666,1);   glVertex3f(mesh.points[1].x,mesh.points[1].y,mesh.points[1].z);
    glEnd();

    glBegin(GL_POLYGON);
    glNormal3f(1,1,1);
    glTexCoord2f(0,1);   glVertex3f(mesh.points[1].x,mesh.points[1].y,mesh.points[1].z);
    glNormal3f(1,1,-1);
    glTexCoord2f(0,0);   glVertex3f(mesh.points[5].x,mesh.points[5].y,mesh.points[5].z);
    glNormal3f(1,-1,-1);
    glTexCoord2f(1,0);   glVertex3f(mesh.points[6].x,mesh.points[6].y,mesh.points[6].z);
    glNormal3f(1,-1,1);
    glTexCoord2f(1,1);   glVertex3f(mesh.points[2].x,mesh.points[2].y,mesh.points[2].z);
    glEnd();

    glBegin(GL_POLYGON);
    glNormal3f(1,-1,1);
    glTexCoord2f(0.333,1);   glVertex3f(mesh.points[2].x,mesh.points[2].y,mesh.points[2].z);
    glNormal3f(1,-1,-1);
    glTexCoord2f(0.333,0);   glVertex3f(mesh.points[6].x,mesh.points[6].y,mesh.points[6].z);
    glNormal3f(-1,-1,-1);
    glTexCoord2f(0.666,0);   glVertex3f(mesh.points[7].x,mesh.points[7].y,mesh.points[7].z);
    glNormal3f(-1,-1,1);
    glTexCoord2f(0.666,1);   glVertex3f(mesh.points[3].x,mesh.points[3].y,mesh.points[3].z);
    glEnd();

    glBegin(GL_POLYGON);
    glNormal3f(-1,-1,1);
    glTexCoord2f(0,1);   glVertex3f(mesh.points[3].x,mesh.points[3].y,mesh.points[3].z);
    glNormal3f(-1,-1,-1);
    glTexCoord2f(0,0);   glVertex3f(mesh.points[7].x,mesh.points[7].y,mesh.points[7].z);
    glNormal3f(-1,1,-1);
    glTexCoord2f(1,0);   glVertex3f(mesh.points[4].x,mesh.points[4].y,mesh.points[4].z);
    glNormal3f(-1,1,1);
    glTexCoord2f(1,1);   glVertex3f(mesh.points[0].x,mesh.points[0].y,mesh.points[0].z);
    glEnd();

    glBegin(GL_POLYGON);
    glNormal3f(-1,1,-1);
    glTexCoord2f(0,0);   glVertex3f(mesh.points[4].x,mesh.points[4].y,mesh.points[4].z);
    glNormal3f(-1,-1,-1);
    glTexCoord2f(0,0);   glVertex3f(mesh.points[7].x,mesh.points[7].y,mesh.points[7].z);
    glNormal3f(1,-1,-1);
    glTexCoord2f(0,0);   glVertex3f(mesh.points[6].x,mesh.points[6].y,mesh.points[6].z);
    glNormal3f(1,1,-1);
    glTexCoord2f(0,0);   glVertex3f(mesh.points[5].x,mesh.points[5].y,mesh.points[5].z);
    glEnd();
*/
    glDisable(GL_TEXTURE_2D);
}

Mesh CreateCylinder(float radiusBas, float radiusHaut, float hauteur, int NM, int NP)
{
    Mesh mesh;
    NP>0 ? NP++ : NP=2;
    int nbPoints = NP*NM;
    Point pCyl[nbPoints];

    float angle = 2*PI/NM;
    Point p = {0,0,0};

    float radius;
    for(int i=0; i < NP; i++)
    {
        radius = radiusBas - (radiusBas-radiusHaut)*i/(NP-1);
        for(int j=0; j < NM; j++)
        {
            p.x = sin(angle * (j)) * radius;
            p.y = i * hauteur / (NP-1) - hauteur / 2;
            p.z = cos(angle * (j)) * radius;
            pCyl[i*NM+j] = p;
        }
    }
    for (Point p : pCyl)
        mesh.points.push_back(p);
    return mesh;
}

void RenderCylinder(Mesh mesh, int NM, int NP)
{
    NP>0 ? NP++ : NP=2;
    int nbFaces = (NP-1)*NM;
    int fCylTour[nbFaces][4];

    for (int j=0; j < NP-1; j++)
    {
         for(int i=0; i < NM; i++)
        {
            fCylTour[j*NM+i][0] = i + j * NM + NM;
            fCylTour[j*NM+i][1] = (i+1)%NM + j * NM + NM;
            fCylTour[j*NM+i][2] = (i+1)%NM + j * NM;
            fCylTour[j*NM+i][3] = i + j * NM;
        }
    }

    float xFraction = 1.0 / NM;
    float yFraction = 1.0 / (NP-1);

    glEnable(GL_TEXTURE_2D);
        for (int j=0; j < NP-1; j++)
        {
            for(int i=0; i < NM; i++)
            {
                glBegin(GL_POLYGON);
                glNormal3f(mesh.points[fCylTour[j*NM+i][0]].x,0,mesh.points[fCylTour[j*NM+i][0]].z);
                glTexCoord2f(xFraction*(i),-yFraction*(j+1));   glVertex3f(mesh.points[fCylTour[j*NM+i][0]].x, mesh.points[fCylTour[j*NM+i][0]].y, mesh.points[fCylTour[j*NM+i][0]].z);

                glNormal3f(mesh.points[fCylTour[j*NM+i][1]].x,0,mesh.points[fCylTour[j*NM+i][1]].z);
                glTexCoord2f(xFraction*(i+1),-yFraction*(j+1));   glVertex3f(mesh.points[fCylTour[j*NM+i][1]].x, mesh.points[fCylTour[j*NM+i][1]].y, mesh.points[fCylTour[j*NM+i][1]].z);

                glNormal3f(mesh.points[fCylTour[j*NM+i][2]].x,0,mesh.points[fCylTour[j*NM+i][2]].z);
                glTexCoord2f(xFraction*(i+1),-yFraction*(j));   glVertex3f(mesh.points[fCylTour[j*NM+i][2]].x, mesh.points[fCylTour[j*NM+i][2]].y, mesh.points[fCylTour[j*NM+i][2]].z);

                glNormal3f(mesh.points[fCylTour[j*NM+i][3]].x,0,mesh.points[fCylTour[j*NM+i][3]].z);
                glTexCoord2f(xFraction*(i),-yFraction*(j));   glVertex3f(mesh.points[fCylTour[j*NM+i][3]].x, mesh.points[fCylTour[j*NM+i][3]].y, mesh.points[fCylTour[j*NM+i][3]].z);
                glEnd();
            }
        }
    glDisable(GL_TEXTURE_2D);

    glColor3f(1,1,0);
    for (int i=0; i < 2; i++)
    {
        glBegin(GL_POLYGON);
        if(i == 1)
            for (int j=NM-1; j > -1; j--)
            {
                glVertex3f(mesh.points[j+NM*i*(NP-1)].x, mesh.points[j+NM*i*(NP-1)].y, mesh.points[j+NM*i*(NP-1)].z);
            }
        else
            for (int j=0; j < NM; j++)
            {
                glVertex3f(mesh.points[j+NM*i*(NP-1)].x, mesh.points[j+NM*i*(NP-1)].y, mesh.points[j+NM*i*(NP-1)].z);
            }
        glEnd();
        glColor3f(1,1,1);
    }
}

Mesh CreateSphere(float radius, int NM, int NP)
{
    Mesh mesh;

    NP++;
    int nbPoints = NP*NM;
    Point pSph[nbPoints];

    float angleTheta = 2*PI/NM;
    float anglePhi = PI/(NP-1);

    Point p = {0,0,0};
    for(int i=0; i < NM; i++)
    {
        for(int j=0; j < NP; j++)
        {
            p.x = radius*sin(i*angleTheta) * cos(PI/2+j*anglePhi);
            p.y = radius*sin(-PI/2+j*anglePhi);
            p.z = radius*cos(i*angleTheta) * cos(PI/2+j*anglePhi);
            pSph[j*NM+i] = p;
        }
    }

    for (Point p : pSph){
        mesh.points.push_back(p);
    }
    return mesh;
}

void RenderSphere(Mesh mesh, int NM, int NP)
{
    NP++;
    int nbFaces = (NP-1)*NM;
    int fSph[nbFaces][4];

    for (int j=0; j < NP-1; j++)
    {
         for(int i=0; i < NM; i++)
        {
            fSph[j*NM+i][0] = i + j * NM + NM;
            fSph[j*NM+i][1] = (i+1)%NM + j * NM + NM;
            fSph[j*NM+i][2] = (i+1)%NM + j * NM;
            fSph[j*NM+i][3] = i + j * NM;
        }
    }

    float xFraction = 1.0 / NM;
    float yFraction = 1.0 / NP;

    glEnable(GL_TEXTURE_2D);
        for (int j=0; j < NP-1; j++)
        {
            for(int i=0; i < NM; i++)
            {
                float nx = (mesh.points[fSph[j*NM+i][0]].x + mesh.points[fSph[j*NM+i][1]].x + mesh.points[fSph[j*NM+i][2]].x + mesh.points[fSph[j*NM+i][3]].x) / 4;
                float ny = (mesh.points[fSph[j*NM+i][0]].y + mesh.points[fSph[j*NM+i][1]].y + mesh.points[fSph[j*NM+i][2]].y + mesh.points[fSph[j*NM+i][3]].y) / 4;
                float nz = (mesh.points[fSph[j*NM+i][0]].z + mesh.points[fSph[j*NM+i][1]].z + mesh.points[fSph[j*NM+i][2]].z + mesh.points[fSph[j*NM+i][3]].z) / 4;

                glBegin(GL_POLYGON);

                glNormal3f(mesh.points[fSph[j*NM+i][0]].x,mesh.points[fSph[j*NM+i][0]].y,mesh.points[fSph[j*NM+i][0]].z);
                glTexCoord2f(xFraction*(i),-yFraction*(j+1));   glVertex3f(mesh.points[fSph[j*NM+i][0]].x, mesh.points[fSph[j*NM+i][0]].y, mesh.points[fSph[j*NM+i][0]].z);

                glNormal3f(mesh.points[fSph[j*NM+i][1]].x,mesh.points[fSph[j*NM+i][1]].y,mesh.points[fSph[j*NM+i][1]].z);
                glTexCoord2f(xFraction*(i+1),-yFraction*(j+1));   glVertex3f(mesh.points[fSph[j*NM+i][1]].x, mesh.points[fSph[j*NM+i][1]].y, mesh.points[fSph[j*NM+i][1]].z);

                glNormal3f(mesh.points[fSph[j*NM+i][2]].x,mesh.points[fSph[j*NM+i][2]].y,mesh.points[fSph[j*NM+i][2]].z);
                glTexCoord2f(xFraction*(i+1),-yFraction*(j));   glVertex3f(mesh.points[fSph[j*NM+i][2]].x, mesh.points[fSph[j*NM+i][2]].y, mesh.points[fSph[j*NM+i][2]].z);

                glNormal3f(mesh.points[fSph[j*NM+i][3]].x,mesh.points[fSph[j*NM+i][3]].y,mesh.points[fSph[j*NM+i][3]].z);
                glTexCoord2f(xFraction*(i),-yFraction*(j));   glVertex3f(mesh.points[fSph[j*NM+i][3]].x, mesh.points[fSph[j*NM+i][3]].y, mesh.points[fSph[j*NM+i][3]].z);

                glEnd();
            }
        }
    glDisable(GL_TEXTURE_2D);
}

void AssignTextures()
{
///ASSIGN TEXTURE FROM IMAGE

    for (int i=0 ; i<sizeX ; i++)
    {
        for (int j=0 ; j<sizeY ; j++)
        {
            texture[j][i][0] = image[j*sizeX*3+i*3];
            texture[j][i][1] = image[j*sizeX*3+i*3+1];
            texture[j][i][2] = image[j*sizeX*3+i*3+2];
        }
    }

///ASSIGN TEXs FROM TEXTURE

//TEX_BACK
    for (int i=0 ; i<sizeX/4 ; i++)
    {
        for (int j=0 ; j<sizeY/4 ; j++)
        {
            tex_back[j][i][0] = texture[j][i][0];
            tex_back[j][i][1] = texture[j][i][1];
            tex_back[j][i][2] = texture[j][i][2];
        }
    }

//TEX_FACE
    for (int i=0 ; i<sizeX/4 ; i++)
    {
        for (int j=0 ; j<sizeY/4 ; j++)
        {
            tex_face[j][i][0] = texture[j][i+sizeX/4][0];
            tex_face[j][i][1] = texture[j][i+sizeX/4][1];
            tex_face[j][i][2] = texture[j][i+sizeX/4][2];
        }
    }

//TEX_FACE2
    for (int i=0 ; i<sizeX/4 ; i++)
    {
        for (int j=0 ; j<sizeY/4 ; j++)
        {
            tex_face2[j][i][0] = texture[j+sizeY/4][i+sizeX/4][0];
            tex_face2[j][i][1] = texture[j+sizeY/4][i+sizeX/4][1];
            tex_face2[j][i][2] = texture[j+sizeY/4][i+sizeX/4][2];
        }
    }

//TEX_FOOT
    for (int i=0 ; i<sizeX/4 ; i++)
    {
        for (int j=0 ; j<sizeY/4 ; j++)
        {
            tex_foot[j][i][0] = texture[j][i+3*sizeX/4][0];
            tex_foot[j][i][1] = texture[j][i+3*sizeX/4][1];
            tex_foot[j][i][2] = texture[j][i+3*sizeX/4][2];
        }
    }

//TEX_EAR
    for (int i=0 ; i<sizeX/4 ; i++)
    {
        for (int j=0 ; j<sizeY/4 ; j++)
        {
            tex_ear[j][i][0] = texture[j+sizeY/4][i][0];
            tex_ear[j][i][1] = texture[j+sizeY/4][i][1];
            tex_ear[j][i][2] = texture[j+sizeY/4][i][2];
        }
    }

//TEX_TAIL
    for (int i=0 ; i<sizeX/4 ; i++)
    {
        for (int j=0 ; j<sizeY/4 ; j++)
        {
            tex_tail[j][i][0] = texture[j][i+2*sizeX/4][0];
            tex_tail[j][i][1] = texture[j][i+2*sizeX/4][1];
            tex_tail[j][i][2] = texture[j][i+2*sizeX/4][2];
        }
    }

//TEX_BLACKSHINE
    for (int i=0 ; i<sizeX/4 ; i++)
    {
        for (int j=0 ; j<sizeY/4 ; j++)
        {
            tex_blackShine[j][i][0] = texture[j+sizeY/4][i+2*sizeX/4][0];
            tex_blackShine[j][i][1] = texture[j+sizeY/4][i+2*sizeX/4][1];
            tex_blackShine[j][i][2] = texture[j+sizeY/4][i+2*sizeX/4][2];
        }
    }
}

void DirectionalPush(Mesh &mesh, Vector3 origin, Vector3 dir, float threshold)
{
    for (Point &point : mesh.points)
    {
        Vector3 vec = Vector3(origin.x - point.x, origin.y - point.y, origin.z - point.z);
        float dist = vec.EuclideanNorm();
        float factor = (threshold - dist);
        factor = Smoothstep(0, threshold, factor);
        if(factor > 0)
        {
            point.x += dir.x * factor;
            point.y += dir.y * factor;
            point.z += dir.z * factor;
        }
    }
}

void RadialPush(Mesh &mesh, Vector3 origin, float Xscalar, float Zscalar, float threshold)
{
    for (Point &point : mesh.points)
    {
        Vector3 vec = Vector3(origin.x - point.x, 0, origin.z - point.z);
        Vector3 distVec = Vector3(0, origin.y - point.y, 0);
        float dist = distVec.EuclideanNorm();
        float factor = (threshold - dist);
        factor = Smoothstep(0, threshold, factor);
        if(factor > 0)
        {
            point.x -= vec.x * factor * Xscalar;
            point.z -= vec.z * factor * Zscalar;
        }
    }
}

void Flatten(Mesh &mesh, float height, bool topOrBottom)
{
    for (Point &point : mesh.points)
    {
        float factor = height - point.y;
        if(topOrBottom)
        {
            if(factor < 0) point.y += factor;
        }
        else
        {
            if(factor > 0) point.y += factor;
        }
    }
}

float Clamp(float x, float lowerlimit = 0.0f, float upperlimit = 1.0f)
{
    if (x < lowerlimit) return lowerlimit;
    if (x > upperlimit) return upperlimit;
    return x;
}

float Smoothstep (float edge0, float edge1, float x)
{
   // Scale, and clamp x to 0..1 range
   x = Clamp((x - edge0) / (edge1 - edge0));
   return x * x * (3.0f - 2.0f * x);
}

void clavier(unsigned char touche,int x,int y)
{
  switch(touche) {
  case 'l':
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glutPostRedisplay();
    break;
  case 'n':
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glutPostRedisplay();
  break;

  case 27: /* touche ESC */
    exit(0);
  default:
	  break;
  }
  switch (touche)
    {
    case 'p': /* affichage du carre plein */
      glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
      glutPostRedisplay();
      break;
    case 'f': /* affichage en mode fil de fer */
      glPolygonMode(GL_FRONT_AND_BACK,GL_LINE);
      glutPostRedisplay();
      break;
    case 's' : /* Affichage en mode sommets seuls */
      glPolygonMode(GL_FRONT_AND_BACK,GL_POINT);
      glutPostRedisplay();
      break;
    case 'd':
      glEnable(GL_DEPTH_TEST);
      glutPostRedisplay();
      break;
    case 'D':
      glDisable(GL_DEPTH_TEST);
      glutPostRedisplay();
      break;
    case 'a'://Les faces à l'envers s'affichent en fil de fer
      glPolygonMode(GL_FRONT,GL_FILL);
      glPolygonMode(GL_FRONT,GL_LINE);
      glutPostRedisplay();
    break;
    case 'Z'://Zoom
      zoom -= 0.25;
    break;
    case 'z'://Dézoom
      zoom += 0.25;
    break;
    case 'e'://Joue une animation
      ani = !ani;
    break;
    case 'q' : /*la touche 'q' permet de quitter le programme */
      exit(0);
    }
}
void arrows(int key, int x, int y)
{
    switch (key)
    {
        case GLUT_KEY_UP:
            angley -= 5;
            glutPostRedisplay();
        break;
        case GLUT_KEY_DOWN:
            angley += 5;
            glutPostRedisplay();
        break;
        case GLUT_KEY_LEFT:
            anglex -= 5;
            glutPostRedisplay();
        break;
        case GLUT_KEY_RIGHT:
            anglex += 5;
            glutPostRedisplay();
        break;
    }
}

void souris(int bouton, int etat,int x,int y)
{
  if (bouton == GLUT_LEFT_BUTTON && etat == GLUT_DOWN)
  {
    presse = 1;
    xold = x;
    yold=y;
  }
  if (bouton == GLUT_LEFT_BUTTON && etat == GLUT_UP)
    presse=0;
}

void sourismouv(int x,int y)
  {
    if (presse)
    {
      anglex=anglex+(x-xold);
      angley=angley+(y-yold);
      glutPostRedisplay();
    }
    xold=x;
    yold=y;
  }

void redim(int l,int h)
{
  if (l<h)
    glViewport(0,(h-l)/2,l,l);
  else
    glViewport((l-h)/2,0,h,h);
}

void loadJpegImage(char *fichier)
{
  struct jpeg_decompress_struct cinfo;
  struct jpeg_error_mgr jerr;
  FILE *file;
  unsigned char *ligne;

  cinfo.err = jpeg_std_error(&jerr);
  jpeg_create_decompress(&cinfo);
#ifdef __WIN32
  if (fopen_s(&file,fichier,"rb") != 0)
    {
      fprintf(stderr,"Erreur : impossible d'ouvrir le fichier texture.jpg\n");
      exit(1);
    }
#elif __GNUC__
  if ((file = fopen(fichier,"rb")) == 0)
    {
      fprintf(stderr,"Erreur : impossible d'ouvrir le fichier texture.jpg\n");
      exit(1);
    }
#endif
  jpeg_stdio_src(&cinfo, file);
  jpeg_read_header(&cinfo, TRUE);

  /*if ((cinfo.image_width!=sizeX)||(cinfo.image_height!=sizeY)) {
    fprintf(stdout,"Erreur : l'image doit etre de taille %d x %d\n", sizeX, sizeY);
    exit(1);
  }*/
  if (cinfo.jpeg_color_space==JCS_GRAYSCALE) {
    fprintf(stdout,"Erreur : l'image doit etre de type RGB\n");
    exit(1);
  }

  jpeg_start_decompress(&cinfo);
  ligne=image;

  while (cinfo.output_scanline<cinfo.output_height)
    {
      ligne=image+3*sizeX*cinfo.output_scanline;
      jpeg_read_scanlines(&cinfo,&ligne,1);
    }
  jpeg_finish_decompress(&cinfo);
  jpeg_destroy_decompress(&cinfo);
}
