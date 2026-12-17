#pragma once
#include <vector>
#include "ObjetoPinball.h"
#include "PelotaPinball.h"
#include "MuellePinball.h"
#include "ObstaculoCajaPinball.h"
#include "FlippersPinball.h"
#include "BumperPinball.h"
#include "TunelVientoPinball.h"

class GestorPinball
{
public:
	GestorPinball(PxPhysics* physics, PxScene* scene);

	~GestorPinball();

	void limpiar();

	void agregar(ObjetoPinball* obj);

	void solicitarRespawnPelota();
	void update(float t);
	void keyPress(unsigned char key);
	void keyRelease(unsigned char key);

	// Despachador único de colisiones para cualquier par de ObjetoPinball
	void onCollision(PxActor* actor1, PxActor* actor2);

private:
	PxPhysics* _physics;
	PxScene* _scene;
	std::vector<ObjetoPinball*> _objetos;
	PxTransform _posSpawnPelota;
	bool _respawnearPelota;
};

