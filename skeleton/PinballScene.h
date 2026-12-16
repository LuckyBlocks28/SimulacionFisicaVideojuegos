#pragma once
#include <PxPhysicsAPI.h>
#include "GestorPinball.h"

using namespace physx;

class PinballScene
{
public:
	PinballScene();
	~PinballScene();

	void init(PxPhysics* physics, PxScene* scene);
	void update(float t);
	void cleanup();
	void keyPress(unsigned char key);
	void keyRelease(unsigned char key);

	// Recibe las colisiones desde main.cpp
	void onCollision(PxActor* actor1, PxActor* actor2);

protected:
	void construirTablero();

	bool _activa;
	PxPhysics* _physics;
	PxScene* _scene;

	GestorPinball* _gestor;
};

