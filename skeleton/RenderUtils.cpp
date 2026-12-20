#include <vector>
#include <string>

#include "PxPhysicsAPI.h"

#include "core.hpp"
#include "RenderUtils.hpp"


using namespace physx;

extern void initPhysics(bool interactive);
extern void stepPhysics(bool interactive, double t);	
extern void cleanupPhysics(bool interactive);
extern void keyPress(unsigned char key, const PxTransform& camera);
extern void keyRelease(unsigned char key);
extern void mouseClick(int button, int state, int x, int y);

extern PxPhysics* gPhysics;
extern PxMaterial* gMaterial;
extern std::string display_text;
extern bool gMenuActivo;
extern bool gGameOverActivo;
extern int gPuntuacionFinal;

std::vector<const RenderItem*> gRenderItems;

double PCFreq = 0.0;
__int64 CounterStart = 0;
__int64 CounterLast = 0;

void StartCounter()
{
	LARGE_INTEGER li;
	if (!QueryPerformanceFrequency(&li))
		return;

	PCFreq = double(li.QuadPart) /*/ 1000.0*/;

	QueryPerformanceCounter(&li);
	CounterStart = li.QuadPart;
	CounterLast = CounterStart;
}

double GetCounter()
{
	LARGE_INTEGER li;
	QueryPerformanceCounter(&li);
	double t = double(li.QuadPart - CounterLast) / PCFreq;
	CounterLast = li.QuadPart;
	return t;
}

namespace
{
	Camera*	sCamera;
	bool sCameraLocked = false;
	PxVec3 sPrevEye;
	PxVec3 sPrevDir;

void motionCallback(int x, int y)
{
	if (!sCameraLocked)
		sCamera->handleMotion(x, y);
}

void keyboardCallback(unsigned char key, int x, int y)
{
	if (key == 27)
		exit(0);

	if (sCameraLocked || !sCamera->handleKey(key, x, y))
		keyPress(key, sCamera->getTransform());
}
void keyboardUpCallback(unsigned char key, int x, int y)
{
	PX_UNUSED(x);
	PX_UNUSED(y);
	keyRelease(key);
}
void specialCallback(int key, int x, int y)
{
	if (key == GLUT_KEY_LEFT)  keyPress(1, sCamera->getTransform());
	if (key == GLUT_KEY_RIGHT) keyPress(2, sCamera->getTransform());
}

void specialUpCallback(int key, int x, int y)
{
	PX_UNUSED(x);
	PX_UNUSED(y);
	if (key == GLUT_KEY_LEFT)  keyRelease(1);
	if (key == GLUT_KEY_RIGHT) keyRelease(2);
}
void mouseCallback(int button, int state, int x, int y)
{
	mouseClick(button, state, x, y);
	if (!sCameraLocked)
		sCamera->handleMouse(button, state, x, y);
}

void idleCallback()
{
	glutPostRedisplay();
}

float stepTime = 0.0f;
//#define FIXED_STEP

void renderCallback()
{
	double t = GetCounter();
#ifdef FIXED_STEP
	if (t < (1.0f / 30.0f))
	{
		fprintf(stderr, "Time: %f\n", stepTime);
		stepTime += t;
	}
	else
		stepTime = 1.0f / 30.0f;

	if (stepTime >= (1.0f / 30.0f))
	{
		stepPhysics(true, stepTime);
		stepTime = 0.0f;
	}
#else
	stepPhysics(true, t);
#endif

	startRender(sCamera->getEye(), sCamera->getDir());

	//fprintf(stderr, "Num Render Items: %d\n", static_cast<int>(gRenderItems.size()));
	for (auto it = gRenderItems.begin(); it != gRenderItems.end(); ++it)
	{
		const RenderItem* obj = (*it);
		auto objTransform = obj->transform;
		if (!objTransform)
		{
			auto actor = obj->actor;
			if (actor)
			{
				renderShape(*obj->shape, actor->getGlobalPose(), obj->color);
				continue;
			}
		}
		renderShape(*obj->shape, objTransform ? *objTransform : physx::PxTransform(PxIdentity), obj->color);
	}

	//PxScene* scene;
	//PxGetPhysics().getScenes(&scene, 1);
	//PxU32 nbActors = scene->getNbActors(PxActorTypeFlag::eRIGID_DYNAMIC | PxActorTypeFlag::eRIGID_STATIC);
	//if (nbActors)
	//{
	//	std::vector<PxRigidActor*> actors(nbActors);
	//	scene->getActors(PxActorTypeFlag::eRIGID_DYNAMIC | PxActorTypeFlag::eRIGID_STATIC, reinterpret_cast<PxActor**>(&actors[0]), nbActors);
	//	renderActors(&actors[0], static_cast<PxU32>(actors.size()), true, Vector4(1.0f, 0.0f, 0.0f, 1.0f));
	//}

	if (gMenuActivo)
	{
		glMatrixMode(GL_PROJECTION);
		glPushMatrix();
		glLoadIdentity();
		int w = glutGet(GLUT_WINDOW_WIDTH);
		int h = glutGet(GLUT_WINDOW_HEIGHT);
		gluOrtho2D(0, w, 0, h);

		glMatrixMode(GL_MODELVIEW);
		glPushMatrix();
		glLoadIdentity();

		glDisable(GL_LIGHTING);
		glDisable(GL_DEPTH_TEST);

		// --- TÍTULO "NEON PINBALL" (centrado exacto) ---
		const char* titulo = "NEON PINBALL";
		float scaleTitulo = 0.45f;
		float anchoTitulo = glutStrokeLength(GLUT_STROKE_ROMAN, reinterpret_cast<const unsigned char*>(titulo)) * scaleTitulo;

		glPushMatrix();
		glTranslatef((w - anchoTitulo) * 0.5f, h * 0.5f + 120.0f, 0.0f);
		glScalef(scaleTitulo, scaleTitulo, 1.0f);
		glLineWidth(4.0f);
		glColor3f(1.0f, 0.9f, 0.1f); // Amarillo neón
		for (const char* c = titulo; *c != '\0'; ++c) {
			glutStrokeCharacter(GLUT_STROKE_ROMAN, *c);
		}
		glPopMatrix();

		// --- TEXTO "PLAY" ENCIMA DEL CUBO (centrado exacto) ---
		const char* playTxt = "PLAY";
		float scalePlay = 0.25f;
		float anchoPlay = glutStrokeLength(GLUT_STROKE_MONO_ROMAN, reinterpret_cast<const unsigned char*>(playTxt)) * scalePlay;

		glPushMatrix();
		glTranslatef((w - anchoPlay) * 0.5f, h * 0.5f + 42.0f, 0.0f);
		glScalef(scalePlay, scalePlay, 1.0f);
		glLineWidth(3.0f);
		glColor3f(.0f, .0f, .0f); // Blanco puro
		for (const char* c = playTxt; *c != '\0'; ++c) {
			glutStrokeCharacter(GLUT_STROKE_MONO_ROMAN, *c);
		}
		glPopMatrix();

		glLineWidth(1.0f);

		glEnable(GL_DEPTH_TEST);
		glEnable(GL_LIGHTING);

		glPopMatrix();
		glMatrixMode(GL_PROJECTION);
		glPopMatrix();
		glMatrixMode(GL_MODELVIEW);
	}

	if (gGameOverActivo)
	{
		glMatrixMode(GL_PROJECTION);
		glPushMatrix();
		glLoadIdentity();
		int w = glutGet(GLUT_WINDOW_WIDTH);
		int h = glutGet(GLUT_WINDOW_HEIGHT);
		gluOrtho2D(0, w, 0, h);

		glMatrixMode(GL_MODELVIEW);
		glPushMatrix();
		glLoadIdentity();

		glDisable(GL_LIGHTING);
		glDisable(GL_DEPTH_TEST);

		// --- TÍTULO "GAME OVER" ---
		const char* goTxt = "GAME OVER";
		float scaleGO = 0.50f;
		float anchoGO = glutStrokeLength(GLUT_STROKE_ROMAN, reinterpret_cast<const unsigned char*>(goTxt)) * scaleGO;

		glPushMatrix();
		glTranslatef((w - anchoGO) * 0.5f, h * 0.5f + 60.0f, 0.0f);
		glScalef(scaleGO, scaleGO, 1.0f);
		glLineWidth(4.0f);
		glColor3f(1.0f, 0.1f, 0.65f); // Rosa/magenta neón
		for (const char* c = goTxt; *c != '\0'; ++c) {
			glutStrokeCharacter(GLUT_STROKE_ROMAN, *c);
		}
		glPopMatrix();

		// --- PUNTUACIÓN FINAL ---
		std::string scoreStr = "PUNTOS: " + std::to_string(gPuntuacionFinal);
		float scaleScore = 0.30f;
		float anchoScore = glutStrokeLength(GLUT_STROKE_MONO_ROMAN, reinterpret_cast<const unsigned char*>(scoreStr.c_str())) * scaleScore;

		glPushMatrix();
		glTranslatef((w - anchoScore) * 0.5f, h * 0.5f - 20.0f, 0.0f);
		glScalef(scaleScore, scaleScore, 1.0f);
		glLineWidth(3.0f);
		glColor3f(.0f, .0f, .0f); // Amarillo neón
		for (char c : scoreStr) {
			glutStrokeCharacter(GLUT_STROKE_MONO_ROMAN, c);
		}
		glPopMatrix();

		glLineWidth(1.0f);

		glEnable(GL_DEPTH_TEST);
		glEnable(GL_LIGHTING);

		glPopMatrix();
		glMatrixMode(GL_PROJECTION);
		glPopMatrix();
		glMatrixMode(GL_MODELVIEW);
	}
	if (!display_text.empty())
	{
		glMatrixMode(GL_PROJECTION);
		glPushMatrix();
		glLoadIdentity();
		int w = glutGet(GLUT_WINDOW_WIDTH);
		int h = glutGet(GLUT_WINDOW_HEIGHT);
		gluOrtho2D(0, w, 0, h);

		glMatrixMode(GL_MODELVIEW);
		glPushMatrix();
		glLoadIdentity();

		glDisable(GL_LIGHTING);
		glDisable(GL_DEPTH_TEST);

		// Marcador en la esquina superior izquierda (con la misma fuente vectorial del menú/Game Over)
		float scaleHUD = 0.22f;
		glPushMatrix();
		glTranslatef(20.0f, h - 45.0f, 0.0f);
		glScalef(scaleHUD, scaleHUD, 1.0f);
		glLineWidth(2.5f);
		glColor3f(.0f, .0f, .0f); // Amarillo neón
		for (char c : display_text) {
			glutStrokeCharacter(GLUT_STROKE_MONO_ROMAN, c);
		}
		glPopMatrix();

		glLineWidth(1.0f);

		glEnable(GL_DEPTH_TEST);
		glEnable(GL_LIGHTING);

		glPopMatrix();
		glMatrixMode(GL_PROJECTION);
		glPopMatrix();
		glMatrixMode(GL_MODELVIEW);
	}

	finishRender();
}

void exitCallback(void)
{
	delete sCamera;
	sCamera = nullptr;
	cleanupPhysics(true);
}
}

void renderLoop()
{
	StartCounter();
	sCamera = new Camera(PxVec3(50.0f, 50.0f, 50.0f), PxVec3(-0.6f,-0.2f,-0.7f));

	setupDefaultWindow("Simulacion Fisica Videojuegos");
	setupDefaultRenderState();

	glutIdleFunc(idleCallback);
	glutDisplayFunc(renderCallback);
	glutKeyboardFunc(keyboardCallback);
	glutKeyboardUpFunc(keyboardUpCallback);
	glutSpecialFunc(specialCallback);
	glutSpecialUpFunc(specialUpCallback); 
	glutMouseFunc(mouseCallback);
	glutMotionFunc(motionCallback);
	motionCallback(0,0);

	atexit(exitCallback);

	initPhysics(true);
	glutMainLoop();
}

void RegisterRenderItem(const RenderItem* _item)
{
	gRenderItems.push_back(_item);
}

void DeregisterRenderItem(const RenderItem* _item)
{
	auto it = find(gRenderItems.begin(), gRenderItems.end(), _item);
	gRenderItems.erase(it);
}

double GetLastTime()
{
	double t = double(CounterLast - CounterStart) / PCFreq;
	return t;
}

Camera* GetCamera()
{
	return sCamera;
}

PxShape* CreateShape(const PxGeometry& geo, const PxMaterial* mat)
{
	if (mat == nullptr)
		mat = gMaterial; // Default material

	PxShape* shape = gPhysics->createShape(geo, *mat);
	return shape;
}
void SetCameraLocked(bool locked, const PxVec3& eye, const PxVec3& dir)
{
	if (!sCamera) return;

	if (locked && !sCameraLocked)
	{
		// Guardamos dónde estaba la cámara antes de entrar al pinball
		sPrevEye = sCamera->getEye();
		sPrevDir = sCamera->getDir();

		delete sCamera;
		sCamera = new Camera(eye, dir);
		sCameraLocked = true;
	}
	else if (!locked && sCameraLocked)
	{
		// Restauramos la cámara donde estaba y devolvemos el control
		delete sCamera;
		sCamera = new Camera(sPrevEye, sPrevDir);
		sCameraLocked = false;
	}
}
