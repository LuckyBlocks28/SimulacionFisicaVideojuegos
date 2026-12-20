#if defined(_DEBUG) && defined(NDEBUG)
#pragma message("⚠️ ¡ALERTA! Ambas macros (_DEBUG y NDEBUG) están definidas a la vez.")
#elif defined(_DEBUG)
#pragma message("ℹ️ Solo _DEBUG está definida.")
#elif defined(NDEBUG)
#pragma message("ℹ️ Solo NDEBUG está definida.")
#else
#pragma message("⚠️ ¡ALERTA! Ninguna macro está definida.")
#endif


#include <ctype.h>

#include <PxPhysicsAPI.h>
#include <vector>

#include "core.hpp"
#include "RenderUtils.hpp"
#include "callbacks.hpp"

#include <iostream>
// Para las escenas del curso, se incluyen los headers de las prácticas y la escena vacía
#include "SceneManager.h"
#include "EmptyScene.h"
#include "Scene1.h"
#include "Scene2.h"
#include "Scene3.h"
#include "Scene4.h"
#include "Scene5.h"
#include "Scene6.h"
#include "EmptyScene.h"
#include "Practica5/EscenaSolidosRigidos.h"
#include "Practica5/EjerciciosCuaterniones.h"
#include "Practica5/EscenaJoints.h"
#include "PinballScene.h"
#include "MenuScene.h"
#include "FondoSynthwave.h"


#include <foundation/PxSimpleTypes.h>
#include <PxPhysicsVersion.h> // <- Macros for PhysX version checking

#define PVD_HOST "127.0.0.1" // IP localhost for PVD connection


std::string display_text = "This is a test";


using namespace physx;

PxDefaultAllocator		gAllocator;
PxDefaultErrorCallback	gErrorCallback;

PxFoundation*			gFoundation = NULL;
PxPhysics*				gPhysics	= NULL;


PxMaterial*				gMaterial	= NULL;

PxPvd*                  gPvd        = NULL;

PxDefaultCpuDispatcher*	gDispatcher = NULL;
PxScene*				gScene      = NULL;
ContactReportCallback gContactReportCallback;

EscenaSolidosRigidos gEscenaP5;
EjerciciosCuaterniones gEjerciciosP5;
EscenaJoints gEscenaJoints;

PinballScene gPinballScene;
MenuScene gMenuScene;
bool gMenuActivo = false;
bool gGameOverActivo = false;
int gPuntuacionFinal = 0;
float gTimerGameOver = 0.0f;
const float gDuracionGameOver = 4.0f;
FondoSynthwave* gFondoGameOver = nullptr;

// Global variables for physics timing. We use a fixed timestep for physics simulation, and accumulate time to determine when to step the physics simulation.
double gPhysicsTimeAccumulator = 0.0;
const double gFixedTimestep = 1.0 / 60.0;


void initPhysics(bool interactive)
{
	PX_UNUSED(interactive);

	gFoundation = PxCreateFoundation(PX_PHYSICS_VERSION, gAllocator, gErrorCallback);

	if (!gFoundation)
	{
		std::cerr << "PxCreateFoundation failed!" << std::endl;
		exit(1);
	}

	gPvd = PxCreatePvd(*gFoundation);
	PxPvdTransport* transport = PxDefaultPvdSocketTransportCreate(PVD_HOST, 5425, 10);
	
	if(transport){
		gPvd->connect(*transport, PxPvdInstrumentationFlag::eALL);
	}
	

	gPhysics = PxCreatePhysics(PX_PHYSICS_VERSION, *gFoundation, PxTolerancesScale(),true,gPvd);

	if (!gPhysics)
	{
		std::cerr << "PxCreatePhysics failed!" << std::endl;
		exit(1);
	}

	PxInitExtensions(*gPhysics, gPvd);

	gMaterial = gPhysics->createMaterial(0.5f, 0.5f, 0.6f);

	PxSceneDesc sceneDesc(gPhysics->getTolerancesScale());
	sceneDesc.gravity = PxVec3(0.0f, -9.8f, 0.0f);

	gDispatcher = PxDefaultCpuDispatcherCreate(2);
	sceneDesc.cpuDispatcher = gDispatcher;
	
	
	sceneDesc.filterShader = contactReportFilterShader;
	sceneDesc.simulationEventCallback = &gContactReportCallback;
	sceneDesc.flags |= PxSceneFlag::eENABLE_CCD;
	gScene = gPhysics->createScene(sceneDesc);

	gEscenaP5.init(gPhysics, gScene);
	gEjerciciosP5.init(gPhysics, gScene);
	gEscenaJoints.init(gPhysics, gScene);

	gPinballScene.init(gPhysics, gScene);
	gMenuScene.init(gPhysics, gScene);

	// Registrar las prácticas/escenas del curso;
	SceneManager::instance().registerScene<EmptyScene>("EscenaVacia");
	SceneManager::instance().registerScene<Scene1>("Escena0");
	SceneManager::instance().registerScene<Scene2>("Escena1");
	SceneManager::instance().registerScene<Scene3>("Escena2");
	SceneManager::instance().registerScene<Scene4>("Escena3");
	SceneManager::instance().registerScene<Scene5>("Escena4");
	SceneManager::instance().registerScene<Scene6>("Escena5");

	
	// Cargar la escena inicial
	SceneManager::instance().changeScene("EscenaVacia");
	
}


// Function to configure what happens in each step of physics
// interactive: true if the game is rendering, false if it offline
void stepPhysics(bool interactive, double t)
{
	PX_UNUSED(interactive);
	
	if (!gScene) return;

	// Accumulate time and step the physics simulation in fixed timesteps
	gPhysicsTimeAccumulator += t;

	// Step the physics simulation in fixed timesteps
	// This loop allows for multiple physics steps if the accumulated time exceeds the fixed timestep
	while (gPhysicsTimeAccumulator >= gFixedTimestep)
	{
		if(gEscenaP5.isActive()) 
			gEscenaP5.update(static_cast<float>(gFixedTimestep));
		if (gEscenaJoints.isActive()) gEscenaJoints.update(static_cast<float>(gFixedTimestep));

		gMenuScene.update(static_cast<float>(gFixedTimestep));
		if (gMenuScene.debeIniciarPinball()) {
			gMenuScene.resetTrigger();
			gMenuScene.desactivar();
			gMenuActivo = false;
			SetCameraLocked(false);

			// Simulamos la pulsación de 'Z' para activar PinballScene
			gPinballScene.keyPress('Z');
		}

		gPinballScene.update(static_cast<float>(gFixedTimestep));
		if (gPinballScene.isActive()) {
			display_text = "PUNTOS: " + std::to_string(gPinballScene.getPuntuacion());

			// ¿Se ha quedado sin vidas?
			if (gPinballScene.isGameOver()) {
				gPuntuacionFinal = gPinballScene.getPuntuacion();
				gPinballScene.resetGameOver();
				gPinballScene.desactivar(); // Limpia el tablero

				gGameOverActivo = true;
				gTimerGameOver = 0.0f;
				display_text = "";
			}
		}
		else {
			display_text = "";
		}
		if (gGameOverActivo) {
			if (gFondoGameOver) gFondoGameOver->update(static_cast<float>(gFixedTimestep)); // Animamos las ondas

			gTimerGameOver += static_cast<float>(gFixedTimestep);
			if (gTimerGameOver >= gDuracionGameOver) {
				delete gFondoGameOver;
				gFondoGameOver = nullptr;

				gGameOverActivo = false;
				gMenuActivo = true;
				SetCameraLocked(false); // Liberamos antes de que MenuScene bloquee la suya
				gMenuScene.activar();
			}
		}
		// simulate() arranca la simulación de forma asíncrona en el hilo de físicas
		gScene->simulate(static_cast<PxReal>(gFixedTimestep));

		// fetchResults(true) bloquea el hilo de renderizado hasta que la física termine.
		// En prácticas avanzadas es vital para que el renderizado no lea datos corruptos.
		gScene->fetchResults(true);

		gPhysicsTimeAccumulator -= gFixedTimestep;
	}
	SceneManager::instance().update(t);
}


// Add custom code to the begining of the function
void cleanupPhysics(bool interactive)
{
	PX_UNUSED(interactive);
	 
	// Clean scene and dispatcher first to avoid memory leaks
	if (gScene) {
		gEscenaP5.cleanup();
		gEscenaJoints.cleanup();
		gEjerciciosP5.cleanup();

		delete gFondoGameOver;
		gFondoGameOver = nullptr;

		gMenuScene.cleanup();
		gPinballScene.cleanup();

		gScene->release();
		gScene = nullptr;
	}
	if (gDispatcher) {
		gDispatcher->release();
		gDispatcher = nullptr;
	}
	
	//Clean extensions before releasing physics
	PxCloseExtensions();
	
	// Clean material and physics
	if (gMaterial) {
		gMaterial->release();
		gMaterial = nullptr;
	}
	if (gPhysics) {
		gPhysics->release();
		gPhysics = nullptr;
	}

	// Clean PVD and transport
	if (gPvd) {
		PxPvdTransport* transport = gPvd->getTransport();
		gPvd->release();
		gPvd = nullptr;
		if (transport) {
			transport->release();
		}
	}

	// Clean foundation
	if (gFoundation) {
		gFoundation->release();
		gFoundation = nullptr;
	}
}
void limpiarEscenasEspeciales()
{
	// Limpiar menú si está activo
	if (gMenuScene.isActive()) {
		gMenuScene.desactivar();
	}
	gMenuActivo = false;

	// Limpiar Game Over si está activo
	if (gGameOverActivo) {
		delete gFondoGameOver;
		gFondoGameOver = nullptr;
		gGameOverActivo = false;
	}

	// Limpiar Pinball si está activo
	if (gPinballScene.isActive()) {
		gPinballScene.desactivar();
	}

	// Desbloquear cámara y limpiar texto
	SetCameraLocked(false);
	display_text = "";
}

// Function called when a key is pressed
void keyPress(unsigned char key, const PxTransform& camera)
{
	PX_UNUSED(camera);

	unsigned char k = static_cast<unsigned char>(toupper(key));

	// Si hay una escena de Práctica 5 activa, ella "secuestra" los números 0..9
	bool p5Activa = gEscenaP5.isActive() || gEjerciciosP5.isActive() || gEscenaJoints.isActive();

	if (p5Activa) {
		// Permitir desactivarla con su propia tecla
		if (k == 'Y' && gEscenaP5.isActive()) {
			gEscenaP5.keyPress(key);
			if (!gEscenaP5.isActive()) gEscenaP5.cleanup();
			return;
		}
		if (k == 'C' && gEjerciciosP5.isActive()) {
			gEjerciciosP5.keyPress(key);
			if (!gEjerciciosP5.isActive()) gEjerciciosP5.cleanup();
			return;
		}
		if (k == 'U' && gEscenaJoints.isActive()) {
			gEscenaJoints.keyPress(key);
			if (!gEscenaJoints.isActive()) gEscenaJoints.cleanup();
			return;
		}

		// Cualquier número (0..9) o tecla interna (Q, E, etc.) va SOLO a la escena activa
		if (gEscenaP5.isActive())     gEscenaP5.keyPress(key);
		if (gEjerciciosP5.isActive()) gEjerciciosP5.keyPress(key);
		if (gEscenaJoints.isActive()) gEscenaJoints.keyPress(key);
		return; // <-- Evita que salte al SceneManager
	}

	// Si NO hay escena P5 activa, las teclas numéricas y 'V' cambian de práctica normalmente
	if ((k >= '0' && k <= '5') || k == 'V') {
		limpiarEscenasEspeciales();
		SceneManager::instance().keyPress(key, camera);
		return;
	}

	// Pinball / Menú inicial ('Z')
	if (k == 'Z') {
		limpiarEscenasEspeciales();
		SceneManager::instance().changeScene("EscenaVacia");

		gMenuActivo = true;
		gMenuScene.activar();
		return;
	}

	//  Activar escenas especiales de Práctica 5 ('Y', 'U', 'C')
	if (k == 'Y' || k == 'U' || k == 'C') {
		limpiarEscenasEspeciales();
		SceneManager::instance().changeScene("EscenaVacia");

		gEscenaP5.keyPress(key);
		gEjerciciosP5.keyPress(key);
		gEscenaJoints.keyPress(key);
		return;
	}

	// Resto de teclas (controles del Pinball o de la escena del curso actual)
	if (gPinballScene.isActive()) {
		gPinballScene.keyPress(key);
	}
	else {
		SceneManager::instance().keyPress(key, camera);
	}
}
void keyRelease(unsigned char key)
{
	gPinballScene.keyRelease(key);
}
void onCollision(physx::PxActor* actor1, physx::PxActor* actor2)
{

	gPinballScene.onCollision(actor1, actor2);


	PX_UNUSED(actor1);
	PX_UNUSED(actor2);
}
void mouseClick(int button, int state, int x, int y)
{
	gMenuScene.mouseClick(button, state, x, y);
}


int main(int, const char*const*)
{
#ifndef OFFLINE_EXECUTION 
	extern void renderLoop();
	renderLoop();
#else
	static const PxU32 frameCount = 100;
	initPhysics(false);
	for(PxU32 i=0; i<frameCount; i++)
		stepPhysics(false);
	cleanupPhysics(false);
#endif

	return 0;
}